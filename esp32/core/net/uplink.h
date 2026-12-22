/// @file
/// @brief Chooses the active uplink among the device's interfaces, whatever the
/// bearer (Wi-Fi, cellular, Ethernet), like pick_active in net-router on Linux.
#ifndef ESP32_CORE_NET_UPLINK_H_
#define ESP32_CORE_NET_UPLINK_H_

#include <string>
#include <vector>

namespace iot {

/// One interface that could carry traffic to the cloud.
struct Link {
  std::string name;     ///< "wlan0", "eth0" or "wwan0".
  bool up{false};       ///< The link is up.
  std::string address;  ///< Its IPv4 address; empty while it has none.
  int priority{0};      ///< Higher wins.
};

/// @brief Picks the usable link (up and holding an address) of the highest
/// priority.
/// @param links Uplink candidates; the device's own access point is not one.
/// @return The chosen link, or a Link with an empty name when none is usable.
Link PickUplink(const std::vector<Link>& links);

}  // namespace iot

#endif  // ESP32_CORE_NET_UPLINK_H_
