/// @file
/// @brief Reads the active uplink from esp_netif.
#ifndef ESP32_PORTS_ESP32_MAIN_NETIF_UPLINK_H_
#define ESP32_PORTS_ESP32_MAIN_NETIF_UPLINK_H_

#include <esp_netif.h>

#include <string>
#include <vector>

#include "routing_view.h"

namespace iot::esp32_port {

/// The interface traffic to the cloud leaves through.
struct UplinkInfo {
  std::string name;             ///< Empty while there is no uplink.
  std::string address;          ///< "192.168.1.11"
  std::string netmask;          ///< "255.255.255.0"
  std::string gateway;          ///< Default gateway.
  std::string dns;              ///< Main name server.
  esp_netif_t* netif{nullptr};  ///< Null while there is no uplink.

  /// @brief Whether any bearer is up.
  /// @return True when an uplink has an address.
  bool up() const { return !name.empty(); }
};

/// @brief Reads every network interface, the access point included.
/// @return The interfaces, uplinks and LAN ones.
std::vector<Netif> ReadNetifs();

/// @brief Reads every interface except the device's own access point and picks
/// the active one (PickUplink), by the route priority esp_netif gives it.
/// @return The active uplink; up() is false when there is none.
UplinkInfo ReadUplink();

}  // namespace iot::esp32_port

#endif  // ESP32_PORTS_ESP32_MAIN_NETIF_UPLINK_H_
