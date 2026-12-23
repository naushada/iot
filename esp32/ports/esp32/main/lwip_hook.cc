#include "lwip_hook.h"

#include <lwip/netif.h>
#include <lwip/pbuf.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

#include "firewall.h"
#include "lwip_hooks.h"

namespace iot::esp32_port {
namespace {

std::atomic<const FirewallService*> g_firewall{nullptr};

constexpr std::size_t kMinIpHeader = 20;
constexpr std::uint8_t kTcp = 6;
constexpr std::uint8_t kUdp = 17;

std::uint16_t Be16(const std::uint8_t* bytes) {
  return static_cast<std::uint16_t>((bytes[0] << 8) | bytes[1]);
}

// What the hook knows about a client's connection. Written on the lwIP thread,
// read by the core task, so under a mutex (held for a few instructions).
struct Flow {
  std::uint8_t proto{0};
  std::uint32_t src{0};  // Network order, as in the packet.
  std::uint32_t dst{0};
  std::uint16_t sport{0};
  std::uint16_t dport{0};
  std::uint32_t packets{0};
  std::uint32_t bytes{0};
  std::chrono::steady_clock::time_point last;
  bool used{false};
};
constexpr std::size_t kMaxFlows = 64;
// The list is rebuilt every second and copied on its way to the UI, so only the
// newest flows are reported: all 64 ran the ESP32 out of memory.
constexpr std::size_t kReportedFlows = 16;
constexpr std::size_t kRowSize = 160;  // Longer than any row.
constexpr auto kTcpKeep = std::chrono::minutes(30);
constexpr auto kOtherKeep = std::chrono::seconds(30);

std::atomic<const void*> g_tracked{nullptr};
std::mutex g_flow_mutex;
std::array<Flow, kMaxFlows> g_flows;

std::uint32_t Be32(const std::uint8_t* bytes) {
  return static_cast<std::uint32_t>(bytes[0]) |
         (static_cast<std::uint32_t>(bytes[1]) << 8) |
         (static_cast<std::uint32_t>(bytes[2]) << 16) |
         (static_cast<std::uint32_t>(bytes[3]) << 24);
}

void Record(std::uint8_t proto, const std::uint8_t* ip, std::uint16_t sport,
            std::uint16_t dport, std::uint16_t length) {
  const std::uint32_t src = Be32(ip + 12);
  const std::uint32_t dst = Be32(ip + 16);
  const auto now = std::chrono::steady_clock::now();
  const std::lock_guard<std::mutex> lock(g_flow_mutex);
  Flow* spare = &g_flows[0];
  for (auto& flow : g_flows) {
    if (flow.used && flow.proto == proto && flow.src == src &&
        flow.dst == dst && flow.sport == sport && flow.dport == dport) {
      ++flow.packets;
      flow.bytes += length;
      flow.last = now;
      return;
    }
    if (!flow.used || flow.last < spare->last) spare = &flow;
  }
  // A new flow takes a free slot, or the one idle longest.
  *spare = {proto, src, dst, sport, dport, 1, length, now, true};
}

std::string Dotted(std::uint32_t address) {
  return std::to_string(address & 0xFF) + "." +
         std::to_string((address >> 8) & 0xFF) + "." +
         std::to_string((address >> 16) & 0xFF) + "." +
         std::to_string(address >> 24);
}

}  // namespace

void TrackFlowsOn(const void* netif) {
  g_tracked.store(netif);
  if (netif == nullptr) {
    const std::lock_guard<std::mutex> lock(g_flow_mutex);
    for (auto& flow : g_flows) flow.used = false;
  }
}

std::string ClientFlowsJson() {
  const auto now = std::chrono::steady_clock::now();
  std::vector<Flow> live;
  live.reserve(kMaxFlows);
  {
    const std::lock_guard<std::mutex> lock(g_flow_mutex);
    for (auto& flow : g_flows) {
      if (!flow.used) continue;
      const auto keep = flow.proto == kTcp ? kTcpKeep : kOtherKeep;
      if (now - flow.last > keep) {
        flow.used = false;
        continue;
      }
      live.push_back(flow);
    }
  }
  std::sort(live.begin(), live.end(),
            [](const Flow& a, const Flow& b) { return a.last > b.last; });
  live.resize(std::min(live.size(), kReportedFlows));
  // Written as text: a JSON tree costs many times the size of its result.
  std::string list = "[";
  list.reserve(live.size() * kRowSize + 2);
  for (const auto& flow : live) {
    const auto age =
        std::chrono::duration_cast<std::chrono::seconds>(now - flow.last);
    char row[kRowSize];
    std::snprintf(row, sizeof row,
                  "%s{\"age\":%lld,\"bytes\":%lu,\"dst\":\"%s:%u\","
                  "\"packets\":%lu,\"proto\":\"%s\",\"src\":\"%s:%u\"}",
                  list.size() > 1 ? "," : "",
                  static_cast<long long>(age.count()),
                  static_cast<unsigned long>(flow.bytes),
                  Dotted(flow.dst).c_str(), static_cast<unsigned>(flow.dport),
                  static_cast<unsigned long>(flow.packets),
                  flow.proto == kTcp ? "tcp" : "udp", Dotted(flow.src).c_str(),
                  static_cast<unsigned>(flow.sport));
    list += row;
  }
  list += "]";
  return list;
}

void InstallFirewallHook(const FirewallService* firewall) {
  g_firewall.store(firewall);
}

}  // namespace iot::esp32_port

// Runs on the lwIP thread for every received packet: no allocation, no
// blocking beyond the rule list's short lock.
extern "C" int iot_ip4_input_hook(struct pbuf* p, struct netif* inp) {
  using iot::esp32_port::g_firewall;
  const iot::FirewallService* firewall = g_firewall.load();
  if (firewall == nullptr || p == nullptr ||
      p->len < iot::esp32_port::kMinIpHeader) {
    return 0;
  }
  const auto* ip = static_cast<const std::uint8_t*>(p->payload);
  if ((ip[0] >> 4) != 4) return 0;
  const std::size_t header = static_cast<std::size_t>(ip[0] & 0x0F) * 4;
  const std::uint8_t protocol = ip[9];
  const bool later_fragment = (((ip[6] & 0x1F) << 8) | ip[7]) != 0;
  if (later_fragment || header < iot::esp32_port::kMinIpHeader ||
      p->len < header + 4) {
    return 0;  // No transport header to look at.
  }
  iot::Packet packet;
  if (protocol == iot::esp32_port::kTcp) {
    packet.proto = iot::Proto::kTcp;
  } else if (protocol == iot::esp32_port::kUdp) {
    packet.proto = iot::Proto::kUdp;
  } else {
    return 0;
  }
  packet.src_port = iot::esp32_port::Be16(ip + header);
  packet.dst_port = iot::esp32_port::Be16(ip + header + 2);
  if (firewall->Filter(packet) != iot::Verdict::kDrop) {
    // Only what the router sends on: not multicast or broadcast (mDNS, DHCP),
    // and not traffic inside the access point's own network.
    const std::uint32_t destination = iot::esp32_port::Be32(ip + 16);
    const bool local =
        (destination & 0xFF) >= 224 || destination == 0xFFFFFFFFu ||
        (inp != nullptr &&
         (destination & ip4_addr_get_u32(netif_ip4_netmask(inp))) ==
             (ip4_addr_get_u32(netif_ip4_addr(inp)) &
              ip4_addr_get_u32(netif_ip4_netmask(inp))));
    if (!local && inp != nullptr && inp == iot::esp32_port::g_tracked.load()) {
      iot::esp32_port::Record(protocol, ip, packet.src_port, packet.dst_port,
                              static_cast<std::uint16_t>(p->tot_len));
    }
    return 0;
  }
  pbuf_free(p);
  return 1;
}
