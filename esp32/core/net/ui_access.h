/// @file
/// @brief Who may reach the web UI: the http.access key.
#ifndef ESP32_CORE_NET_UI_ACCESS_H_
#define ESP32_CORE_NET_UI_ACCESS_H_

#include <cstdint>
#include <string>

namespace iot {

/// @brief Says whether the UI is limited to the access point's clients. Only
/// router mode has a WAN side; without it the station may be the only way in.
/// @param access The http.access value; anything but "all" means "lan".
/// @param router_on True while the router runs.
/// @return True to serve the access point's clients only.
inline bool UiLanOnly(const std::string& access, bool router_on) {
  return router_on && access != "all";
}

/// @brief Checks a value before it is saved as http.access.
/// @param access The new value.
/// @return An error text, or empty for "lan" or "all".
inline std::string UiAccessError(const std::string& access) {
  if (access == "lan" || access == "all") return {};
  return "http.access must be \"lan\" or \"all\"";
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
