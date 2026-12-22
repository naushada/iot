#include "routing_view.h"

#include <string>

namespace iot {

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
