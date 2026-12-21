/// @file
/// @brief Network address translation and port maps on lwIP (docs/11): shares
/// the Wi-Fi uplink with clients of the device's own access point.
#ifndef ESP32_PORTS_ESP32_MAIN_ROUTER_H_
#define ESP32_PORTS_ESP32_MAIN_ROUTER_H_

#include <vector>

#include "firewall.h"
#include "wifi.h"

namespace iot::esp32_port {

/// @brief Tells whether NAT is running.
/// @return True once NAPT is enabled on the access point.
bool RouterRunning();

/// @brief Brings the router to the wanted state; cheap when nothing changed, so
/// call it from the core loop. Not thread safe: one caller only.
/// @param enabled Share the uplink (access point plus NAPT) when true.
/// @param ap Name, key and address of the access point. A change is applied at
/// once: the access point restarts and its clients rejoin. An address that is
/// not private, or that overlaps the uplink's network, is refused (logged) and
/// the router stays off.
/// @param forwards The forward rules to turn into port maps; used only while
/// enabled. A rule maps the station address and its dport to to_ip:to_port.
void ApplyRouter(bool enabled, const AccessPointConfig& ap,
                 const std::vector<Rule>& forwards);

}  // namespace iot::esp32_port

#endif  // ESP32_PORTS_ESP32_MAIN_ROUTER_H_
