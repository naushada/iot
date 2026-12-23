#include "router.h"

#include <esp_err.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_netif_net_stack.h>
#include <lwip/ip4_addr.h>
#include <lwip/lwip_napt.h>
#include <lwip/prot/ip.h>

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "lwip_hook.h"
#include "netif_uplink.h"
#include "wifi.h"

namespace iot::esp32_port {
namespace {

constexpr const char* kTag = "router";

struct Map {
  std::uint8_t proto{0};
  std::uint16_t port{0};
  std::uint32_t station{0};
  std::uint32_t target{0};
  std::uint16_t target_port{0};

  bool operator==(const Map& other) const {
    return proto == other.proto && port == other.port &&
           station == other.station && target == other.target &&
           target_port == other.target_port;
  }
};

bool g_ap_up = false;  // The access point has been configured.
bool g_on = false;     // NAPT is enabled on it.
std::chrono::steady_clock::time_point g_retry_at;
std::vector<Map> g_maps;
AccessPointConfig g_ap;  // What the access point was started with.
std::string g_refused;   // The last address refused, so it is logged once.

// Private ranges only: 10/8, 172.16/12, 192.168/16.
bool Private(std::uint32_t host_order) {
  return (host_order >> 24) == 10 || (host_order >> 20) == 0xAC1 ||
         (host_order >> 16) == 0xC0A8;
}

// Returns "" when the address can be used, else the reason.
std::string Refuse(const std::string& text) {
  ip4_addr_t ap = {};
  if (!ip4addr_aton(text.c_str(), &ap)) return "not an IPv4 address";
  const std::uint32_t host = lwip_ntohl(ap.addr);
  if (!Private(host)) return "not a private address";
  if ((host & 0xFF) == 0 || (host & 0xFF) == 255) return "network or broadcast";
  const UplinkInfo active = ReadUplink();
  ip4_addr_t address = {};
  ip4_addr_t mask = {};
  if (active.up() && ip4addr_aton(active.address.c_str(), &address) &&
      ip4addr_aton(active.netmask.c_str(), &mask) &&
      ((address.addr ^ ap.addr) & mask.addr & 0x00FFFFFF) == 0) {
    return "overlaps the uplink network";
  }
  return "";
}

// The uplink's address, which forwarded ports listen on; 0 while there is none.
std::uint32_t UplinkAddress() {
  const UplinkInfo active = ReadUplink();
  ip4_addr_t address = {};
  if (!active.up() || !ip4addr_aton(active.address.c_str(), &address)) return 0;
  return address.addr;
}

void Remove(const std::vector<Map>& maps) {
  for (const auto& map : maps) ip_portmap_remove(map.proto, map.port);
}

}  // namespace

bool RouterRunning() { return g_on; }

void ApplyRouter(bool enabled, const AccessPointConfig& ap_config,
                 const std::vector<Rule>& forwards) {
  esp_netif_t* ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  if (!enabled && (g_on || g_ap_up)) {
    Remove(g_maps);
    g_maps.clear();
    if (g_on && ap != nullptr) esp_netif_napt_disable(ap);
    TrackFlowsOn(nullptr);
    SetAccessPoint(false, g_ap);
    g_on = false;
    g_ap_up = false;
    ESP_LOGI(kTag, "NAT off");
  }
  if (enabled && g_ap_up && !(ap_config == g_ap)) {
    // New name, key or address: restart the access point and NAPT on it.
    Remove(g_maps);
    g_maps.clear();
    if (g_on && ap != nullptr) esp_netif_napt_disable(ap);
    g_on = false;
    g_ap_up = false;
  }
  if (enabled && !g_ap_up) {
    const std::string why = Refuse(ap_config.ip);
    if (!why.empty()) {
      if (g_refused != ap_config.ip) {  // Once per bad value.
        ESP_LOGE(kTag, "access point address %s refused: %s",
                 ap_config.ip.c_str(), why.c_str());
        g_refused = ap_config.ip;
      }
      return;
    }
    g_refused.clear();
    g_ap = ap_config;
    SetAccessPoint(true, g_ap);  // Once: it restarts the DHCP server.
    g_ap_up = true;
    g_retry_at = std::chrono::steady_clock::now() + std::chrono::seconds(1);
  }
  if (enabled && !g_on) {
    // The access point's interface comes up a moment after the mode change, so
    // enabling NAPT is retried until it takes.
    if (std::chrono::steady_clock::now() < g_retry_at) return;
    ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    const esp_err_t result =
        ap == nullptr ? ESP_ERR_INVALID_STATE : esp_netif_napt_enable(ap);
    if (result != ESP_OK) {
      ESP_LOGE(kTag, "cannot enable NAPT: %s; retrying",
               esp_err_to_name(result));
      g_retry_at = std::chrono::steady_clock::now() + std::chrono::seconds(5);
      return;
    }
    g_on = true;
    TrackFlowsOn(esp_netif_get_netif_impl(ap));
    ESP_LOGI(kTag, "NAT on");
  }
  if (!g_on) return;
  OfferUplinkDns();  // The station may join, or move, after the access point.

  std::vector<Map> wanted;
  const std::uint32_t station = UplinkAddress();
  for (const auto& rule : forwards) {
    ip4_addr_t target = {};
    if (station == 0 || !ip4addr_aton(rule.to_ip.c_str(), &target) ||
        !rule.dport) {
      continue;
    }
    Map map;
    map.proto = rule.proto == Proto::kTcp ? IP_PROTO_TCP : IP_PROTO_UDP;
    map.port = *rule.dport;
    map.station = station;
    map.target = target.addr;
    map.target_port = rule.to_port != 0 ? rule.to_port : *rule.dport;
    wanted.push_back(map);
  }
  if (wanted == g_maps) return;
  Remove(g_maps);
  g_maps.clear();
  for (const auto& map : wanted) {
    if (ip_portmap_add(map.proto, map.station, map.port, map.target,
                       map.target_port)) {
      g_maps.push_back(map);
    } else {
      ESP_LOGE(kTag, "port map %u failed", static_cast<unsigned>(map.port));
    }
  }
  ESP_LOGI(kTag, "%u port maps", static_cast<unsigned>(g_maps.size()));
}

}  // namespace iot::esp32_port
