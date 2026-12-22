/// @file
/// @brief The interfaces and routes the Routes page lists (net.ifaces,
/// net.routes), with their JSON form, the same as net-router's on Linux.
#ifndef ESP32_CORE_NET_ROUTING_VIEW_H_
#define ESP32_CORE_NET_ROUTING_VIEW_H_

#include <string>
#include <vector>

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

/// One network interface as the device reports it, whatever the bearer.
struct Netif {
  std::string name;     ///< "wlan0", "eth0", "wwan0" or "ap0".
  bool lan{false};      ///< Hands out addresses, so it is never an uplink.
  std::string address;  ///< "192.168.1.11"; empty while it has none.
  std::string ip;       ///< Address with prefix length; empty if none.
  std::string network;  ///< Network with prefix length; empty if none.
  std::string mac;      ///< Colon-separated; empty if unknown.
};

/// @brief Builds net.ifaces: uplink interfaces first, then LAN ones. An
/// interface without an address is DOWN and shows no MAC.
/// @param netifs Every interface to list.
/// @return One row per interface.
std::vector<IfaceEntry> IfaceRows(const std::vector<Netif>& netifs);

/// @brief Builds net.routes: the default route and connected network of the
/// active uplink, then each addressed LAN network.
/// @param netifs Every interface.
/// @param active Name of the active uplink; empty if there is none.
/// @param gateway Its default gateway.
/// @return The routes. The default route's proto is "static" for cellular
/// (PPP) and "dhcp" otherwise.
std::vector<RouteEntry> RouteRows(const std::vector<Netif>& netifs,
                                  const std::string& active,
                                  const std::string& gateway);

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
