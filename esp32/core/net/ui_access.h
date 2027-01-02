/// @file
/// @brief Who may reach the web UI: the http.access key.
#ifndef ESP32_CORE_NET_UI_ACCESS_H_
#define ESP32_CORE_NET_UI_ACCESS_H_

#include <cstdint>
#include <string>

namespace iot {

/// @brief Whose connections the web UI takes.
enum class UiReach { kEveryone, kAccessPoint, kWan };

/// @brief Works out who may reach the UI. Only router mode has two sides;
/// without it the station may be the only way in.
/// @param access The http.access value: "lan", "wan" or "all"; anything else
/// means "lan".
/// @param router_on True while the router runs.
/// @param uplink_up True while the station has an address.
/// @return The side to serve. With no uplink "wan" serves everyone, so that a
/// wrong uplink setting cannot shut the owner out.
inline UiReach UiReachFor(const std::string& access, bool router_on,
                          bool uplink_up) {
  if (!router_on || access == "all") return UiReach::kEveryone;
  if (access == "wan") {
    return uplink_up ? UiReach::kWan : UiReach::kEveryone;
  }
  return UiReach::kAccessPoint;
}

/// @brief Says whether a client may reach the UI.
/// @param reach The side served.
/// @param on_access_point True for a client of the access point.
/// @return True to serve it.
inline bool UiAllows(UiReach reach, bool on_access_point) {
  if (reach == UiReach::kEveryone) return true;
  return on_access_point == (reach == UiReach::kAccessPoint);
}

/// @brief Checks a value before it is saved as http.access.
/// @param access The new value.
/// @return An error text, or empty for "lan", "wan" or "all".
inline std::string UiAccessError(const std::string& access) {
  if (access == "lan" || access == "wan" || access == "all") return {};
  return "http.access must be \"lan\", \"wan\" or \"all\"";
}

/// @brief Tests whether two IPv4 addresses share a network. The three
/// arguments use the same byte order.
/// @param peer The client's address.
/// @param address An address of the network.
/// @param mask Its netmask.
/// @return True if peer is on that network; false for an empty mask.
inline bool SameNetwork(std::uint32_t peer, std::uint32_t address,
                        std::uint32_t mask) {
  return mask != 0 && (peer & mask) == (address & mask);
}

}  // namespace iot

#endif  // ESP32_CORE_NET_UI_ACCESS_H_
