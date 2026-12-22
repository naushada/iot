#include "netif_uplink.h"

#include <esp_netif_ip_addr.h>

#include <cstdio>
#include <string>
#include <vector>

#include "uplink.h"

namespace iot::esp32_port {
namespace {

std::string Dotted(const esp_ip4_addr_t& address) {
  char text[16];
  std::snprintf(text, sizeof text, IPSTR, IP2STR(&address));
  return text;
}

// The names the UI and the Linux build use.
std::string NameOf(esp_netif_t* netif) {
  const std::string key = esp_netif_get_ifkey(netif);
  if (key == "WIFI_STA_DEF") return "wlan0";
  if (key == "ETH_DEF") return "eth0";
  if (key == "PPP_DEF") return "wwan0";
  return key;
}

struct Found {
  std::vector<Link> links;
  std::vector<esp_netif_t*> netifs;  // Same order as links.
};

// Collects one interface. Returns false so every interface is visited.
bool Collect(esp_netif_t* netif, void* context) {
  auto* found = static_cast<Found*>(context);
  // An interface that hands out addresses is a LAN side, not an uplink.
  if ((esp_netif_get_flags(netif) & ESP_NETIF_DHCP_SERVER) != 0) return false;
  esp_netif_ip_info_t ip = {};
  const bool addressed =
      esp_netif_get_ip_info(netif, &ip) == ESP_OK && ip.ip.addr != 0;
  found->links.push_back({NameOf(netif), esp_netif_is_netif_up(netif),
                          addressed ? Dotted(ip.ip) : std::string(),
                          esp_netif_get_route_prio(netif)});
  found->netifs.push_back(netif);
  return false;
}

}  // namespace

UplinkInfo ReadUplink() {
  Found found;
  esp_netif_find_if(&Collect, &found);
  const Link active = PickUplink(found.links);
  UplinkInfo info;
  for (std::size_t i = 0; i < found.links.size(); ++i) {
    if (active.name.empty() || found.links[i].name != active.name) continue;
    esp_netif_ip_info_t ip = {};
    if (esp_netif_get_ip_info(found.netifs[i], &ip) != ESP_OK) break;
    info.name = active.name;
    info.address = active.address;
    info.netmask = Dotted(ip.netmask);
    info.gateway = Dotted(ip.gw);
    info.netif = found.netifs[i];
    esp_netif_dns_info_t dns = {};
    if (esp_netif_get_dns_info(info.netif, ESP_NETIF_DNS_MAIN, &dns) ==
        ESP_OK) {
      info.dns = Dotted(dns.ip.u_addr.ip4);
    }
  }
  return info;
}

}  // namespace iot::esp32_port
