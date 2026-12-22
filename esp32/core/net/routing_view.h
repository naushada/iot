/// @file
/// @brief The interfaces and routes the Routes page lists (net.ifaces,
/// net.routes), with their JSON form, the same as net-router's on Linux.
#ifndef ESP32_CORE_NET_ROUTING_VIEW_H_
#define ESP32_CORE_NET_ROUTING_VIEW_H_

#include <string>

#include "nlohmann/json.hpp"

namespace iot {

/// One row of net.ifaces.
struct IfaceEntry {
  std::string name;  ///< "wlan0" or "ap0".
  bool up{false};    ///< Published as "state": "UP" or "DOWN".
  std::string ip;    ///< Address with prefix length; empty if none.
  std::string mac;   ///< Colon-separated; empty if unknown.
};

/// One row of net.routes. Empty gateway, scope and prefsrc are not published.
struct RouteEntry {
  std::string dst;      ///< "default" or a network with prefix length.
  std::string gateway;  ///< Next hop.
  std::string dev;      ///< Interface name.
  std::string proto;    ///< "dhcp" or "kernel".
  std::string scope;    ///< "link" for a connected network.
  std::string prefsrc;  ///< Source address for a connected network.
};

// The four names below are the ones nlohmann looks for.
// NOLINTBEGIN(readability-identifier-naming)

/// @brief Writes an interface as JSON.
/// @param json Receives the object.
/// @param entry Interface to write.
void to_json(nlohmann::json& json, const IfaceEntry& entry);

/// @brief Reads an interface from an object of string fields.
/// @param json Object to read.
/// @param entry Receives the interface; absent fields are empty or down.
void from_json(const nlohmann::json& json, IfaceEntry& entry);

/// @brief Writes a route as JSON.
/// @param json Receives the object.
/// @param entry Route to write.
void to_json(nlohmann::json& json, const RouteEntry& entry);

/// @brief Reads a route from an object of string fields.
/// @param json Object to read.
/// @param entry Receives the route; absent fields are empty.
void from_json(const nlohmann::json& json, RouteEntry& entry);

// NOLINTEND(readability-identifier-naming)

}  // namespace iot

#endif  // ESP32_CORE_NET_ROUTING_VIEW_H_
