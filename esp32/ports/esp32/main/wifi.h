/// @file
/// @brief Brings up Wi-Fi: joins a network, or starts an access point when none
/// is configured (docs/05-hardware.md, "Reaching the device UI").
#ifndef ESP32_PORTS_ESP32_MAIN_WIFI_H_
#define ESP32_PORTS_ESP32_MAIN_WIFI_H_

#include <string>

namespace iot::esp32_port {

/// @brief Starts Wi-Fi and returns at once; the connection is made in the
/// background and retried if it drops. Call after nvs_flash_init(),
/// esp_netif_init() and esp_event_loop_create_default().
/// @param ssid Network to join; empty to start the access point instead.
/// @param password Network password.
void StartWifi(const std::string& ssid, const std::string& password);

/// @brief Scans for networks; blocks for about two seconds.
/// @param max_results Most networks to report, strongest first.
/// @return A JSON array of {"ssid","bssid","signal","flags"}, or "[]" when the
/// scan fails.
std::string ScanWifi(int max_results);

}  // namespace iot::esp32_port

#endif  // ESP32_PORTS_ESP32_MAIN_WIFI_H_
