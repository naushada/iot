/// @file
/// @brief Connects the lwIP input hook to the firewall that decides.
#ifndef ESP32_PORTS_ESP32_MAIN_LWIP_HOOK_H_
#define ESP32_PORTS_ESP32_MAIN_LWIP_HOOK_H_

#include "firewall_service.h"

namespace iot::esp32_port {

/// @brief Starts filtering received packets with a firewall.
/// @param firewall Decides each packet; must outlive the program.
void InstallFirewallHook(const FirewallService* firewall);

}  // namespace iot::esp32_port

#endif  // ESP32_PORTS_ESP32_MAIN_LWIP_HOOK_H_
