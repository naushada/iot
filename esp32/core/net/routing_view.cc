#include "routing_view.h"

#include <string>
#include <vector>

namespace iot {

std::vector<IfaceEntry> IfaceRows(const std::vector<Netif>& netifs) {
  std::vector<IfaceEntry> rows;
  for (const bool lan : {false, true}) {
    for (const auto& netif : netifs) {
      if (netif.lan != lan) continue;
      const bool up = !netif.address.empty();
      rows.push_back({netif.name, up, netif.ip, up ? netif.mac : ""});
    }
  }
  return rows;
}

std::vector<RouteEntry> RouteRows(const std::vector<Netif>& netifs,
                                  const std::string& active,
                                  const std::string& gateway) {
  std::vector<RouteEntry> routes;
  for (const auto& netif : netifs) {
    if (netif.lan || netif.address.empty() || netif.name != active) continue;
    const char* const proto = active == "wwan0" ? "static" : "dhcp";
    routes.push_back({"default", gateway, active, proto, "", ""});
    routes.push_back(
        {netif.network, "", active, "kernel", "link", netif.address});
  }
  for (const auto& netif : netifs) {
    if (!netif.lan || netif.address.empty()) continue;
    routes.push_back(
        {netif.network, "", netif.name, "kernel", "link", netif.address});
  }
  return routes;
}

void to_json(nlohmann::json& json, const IfaceEntry& entry) {
  json = {{"name", entry.name},
          {"state", entry.up ? "UP" : "DOWN"},
          {"ip", entry.ip},
          {"mac", entry.mac}};
}

void from_json(const nlohmann::json& json, IfaceEntry& entry) {
  entry.name = json.value("name", std::string());
  entry.up = json.value("state", std::string()) == "UP";
  entry.ip = json.value("ip", std::string());
  entry.mac = json.value("mac", std::string());
}

void to_json(nlohmann::json& json, const RouteEntry& entry) {
  json = {{"dst", entry.dst}, {"dev", entry.dev}, {"proto", entry.proto}};
  if (!entry.gateway.empty()) json["gateway"] = entry.gateway;
  if (!entry.scope.empty()) json["scope"] = entry.scope;
  if (!entry.prefsrc.empty()) json["prefsrc"] = entry.prefsrc;
}

void from_json(const nlohmann::json& json, RouteEntry& entry) {
  entry.dst = json.value("dst", std::string());
  entry.gateway = json.value("gateway", std::string());
  entry.dev = json.value("dev", std::string());
  entry.proto = json.value("proto", std::string());
  entry.scope = json.value("scope", std::string());
  entry.prefsrc = json.value("prefsrc", std::string());
}

}  // namespace iot
