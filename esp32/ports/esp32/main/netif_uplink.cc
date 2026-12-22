#include "netif_uplink.h"

#include <esp_netif_ip_addr.h>

#include <cstdint>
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
  if (key == "WIFI_AP_DEF") return "ap0";
  return key;
}

struct Found {
  std::vector<Link> links;
  std::vector<esp_netif_t*> netifs;  // Same order as links.
};

// An interface that hands out addresses is a LAN side, not an uplink.
bool IsLan(esp_netif_t* netif) {
  return (esp_netif_get_flags(netif) & ESP_NETIF_DHCP_SERVER) != 0;
}

Netif Describe(esp_netif_t* netif) {
  Netif out;
  out.name = NameOf(netif);
  out.lan = IsLan(netif);
  esp_netif_ip_info_t info = {};
  if (esp_netif_get_ip_info(netif, &info) != ESP_OK || info.ip.addr == 0) {
    return out;
  }
  const auto prefix = std::to_string(__builtin_popcount(info.netmask.addr));
  out.address = Dotted(info.ip);
  out.ip = out.address + "/" + prefix;
  esp_ip4_addr_t network = info.ip;
  network.addr &= info.netmask.addr;
  out.network = Dotted(network) + "/" + prefix;
  std::uint8_t mac[6] = {};
  if (esp_netif_get_mac(netif, mac) == ESP_OK) {
    char text[18];
    std::snprintf(text, sizeof text, "%02x:%02x:%02x:%02x:%02x:%02x", mac[0],
                  mac[1], mac[2], mac[3], mac[4], mac[5]);
    out.mac = text;
  }
  return out;
}

bool CollectAll(esp_netif_t* netif, void* context) {
  static_cast<std::vector<Netif>*>(context)->push_back(Describe(netif));
  return false;
}

// Collects one interface. Returns false so every interface is visited.
bool Collect(esp_netif_t* netif, void* context) {
  auto* found = static_cast<Found*>(context);
  if (IsLan(netif)) return false;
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

std::vector<Netif> ReadNetifs() {
  std::vector<Netif> netifs;
  esp_netif_find_if(&CollectAll, &netifs);
  return netifs;
}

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
