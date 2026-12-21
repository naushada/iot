/// @file
/// @brief Plugs the firewall into lwIP's IPv4 input. ESP-IDF includes this file
/// into the lwIP sources (ESP_IDF_LWIP_HOOK_FILENAME, see CMakeLists.txt), so
/// it must stay plain C.
#ifndef ESP32_PORTS_ESP32_MAIN_LWIP_HOOKS_H_
#define ESP32_PORTS_ESP32_MAIN_LWIP_HOOKS_H_

struct pbuf;
struct netif;

#ifdef __cplusplus
extern "C" {
#endif

/// @brief Called by lwIP for every received IPv4 packet, before anything else.
/// @param p The packet; the payload starts at the IP header.
/// @param inp Interface it arrived on.
/// @return 1 if the packet was dropped (the hook has freed it), 0 to go on.
int iot_ip4_input_hook(struct pbuf* p, struct netif* inp);

#ifdef __cplusplus
}
#endif

#define LWIP_HOOK_IP4_INPUT(pbuf, input_netif) \
  iot_ip4_input_hook((pbuf), (input_netif))

#endif  // ESP32_PORTS_ESP32_MAIN_LWIP_HOOKS_H_
