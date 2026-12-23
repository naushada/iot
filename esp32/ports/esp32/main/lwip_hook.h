/// @file
/// @brief Connects the lwIP input hook to the firewall that decides.
#ifndef ESP32_PORTS_ESP32_MAIN_LWIP_HOOK_H_
#define ESP32_PORTS_ESP32_MAIN_LWIP_HOOK_H_

#include <string>

#include "firewall_service.h"

namespace iot::esp32_port {

/// @brief Starts filtering received packets with a firewall.
/// @param firewall Decides each packet; must outlive the program.
void InstallFirewallHook(const FirewallService* firewall);

/// @brief Starts recording the flows of the clients on one interface (the
/// access point): lwIP keeps its NAT table private, so the hook counts what it
/// forwards for them. Pass nullptr to stop.
/// @param netif The lwIP interface the clients are on (an `struct netif*`).
void TrackFlowsOn(const void* netif);

/// @brief Lists the recent client flows.
/// @return A JSON array of {"proto","src","dst","packets","bytes","age"} with
/// the 16 newest, newest first; "age" is seconds since the last packet. TCP
/// flows are kept for 30 minutes without traffic, others for 30 seconds.
std::string ClientFlowsJson();

}  // namespace iot::esp32_port

#endif  // ESP32_PORTS_ESP32_MAIN_LWIP_HOOK_H_
