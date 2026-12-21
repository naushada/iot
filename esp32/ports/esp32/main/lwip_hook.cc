#include "lwip_hook.h"

#include <lwip/pbuf.h>

#include <atomic>
#include <cstddef>
#include <cstdint>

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

}  // namespace

void InstallFirewallHook(const FirewallService* firewall) {
  g_firewall.store(firewall);
}

}  // namespace iot::esp32_port

// Runs on the lwIP thread for every received packet: no allocation, no
// blocking beyond the rule list's short lock.
extern "C" int iot_ip4_input_hook(struct pbuf* p, struct netif* /*inp*/) {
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
  if (firewall->Filter(packet) != iot::Verdict::kDrop) return 0;
  pbuf_free(p);
  return 1;
}
