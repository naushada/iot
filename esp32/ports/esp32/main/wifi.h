/// @file
/// @brief Brings up Wi-Fi: joins networks, and starts a setup access point on
/// an image with no network built in (docs/05-hardware.md, "Reaching the device
/// UI").
#ifndef ESP32_PORTS_ESP32_MAIN_WIFI_H_
#define ESP32_PORTS_ESP32_MAIN_WIFI_H_

#include <string>
#include <vector>

namespace iot::esp32_port {

/// @brief Starts Wi-Fi and returns at once; the connection is made in the
/// background and retried if it drops. Call after nvs_flash_init(),
/// esp_netif_init() and esp_event_loop_create_default().
/// @param ssid Network to join; empty to run the setup access point next to the
/// station, which then has only the saved networks.
/// @param password Network password.
void StartWifi(const std::string& ssid, const std::string& password);

/// What the station interface has now; empty strings when not connected.
struct WifiInfo {
  bool connected{false};  ///< Associated and holding an address.
  std::string ssid;       ///< Network joined.
  int rssi{0};            ///< Signal in dBm.
  std::string ip;         ///< Address of the interface.
  std::string mask;       ///< Netmask.
  std::string gateway;    ///< Default gateway.
  std::string dns;        ///< Main name server.
};

/// @brief Starts a join again if one has neither succeeded nor failed in 20 s:
/// switching the access point on can drop an attempt with no event. Call
/// periodically.
void RetryStalledJoin();

/// @brief Reads the station state from the Wi-Fi stack.
/// @return The current state.
WifiInfo ReadWifi();

/// One uplink the station may join.
struct StationNetwork {
  std::string ssid;  ///< Network name.
  std::string psk;   ///< Passphrase; empty for an open network.
  int priority{0};   ///< Higher is tried first.

  bool operator==(const StationNetwork& other) const {
    return ssid == other.ssid && psk == other.psk && priority == other.priority;
  }
};

/// @brief Sets the uplinks to join. The station tries them by priority, three
/// attempts each, then the next, and starts over after the last. The network
/// the image was built with stays last as a way back, so a wrong saved
/// passphrase cannot leave the device unreachable. Nothing is dropped while the
/// station is connected to a network that is still in the list.
/// @param networks The saved networks; empty to use only the built-in one.
void SetStationNetworks(const std::vector<StationNetwork>& networks);

/// The device's own access point.
struct AccessPointConfig {
  std::string ip{"10.20.0.1"};  ///< Device address; the network is its /24.
  std::string ssid;             ///< Empty: "iot-<last 3 MAC bytes>".
  std::string psk;  ///< Empty or under 8 characters: the device key.

  bool operator==(const AccessPointConfig& other) const {
    return ip == other.ip && ssid == other.ssid && psk == other.psk;
  }
};

/// @brief Adds or removes the device's own access point next to the station,
/// for sharing the uplink. The access point is "iot-<mac>" with a password made
/// on first boot, kept in NVS and printed on the console (never in the UI log).
/// @param on True for station plus access point. False for the station alone,
/// or with the setup access point on an image with no network built in.
/// @param config Name, key and address of the access point; used when on.
void SetAccessPoint(bool on, const AccessPointConfig& config);

/// @brief Sets the country, the transmit power and the access point's channel.
/// Call after
/// StartWifi() and again periodically; only a change is applied. A new channel
/// restarts a running access point, and counts once the station is not joined.
/// @param country Driver country code; a joined network's own takes precedence.
/// @param tx_power_dbm Highest power, 2 to 20, for both interfaces.
/// @param ap_channel 1 to 11, or 0 to leave it to the stack.
void SetRadio(const std::string& country, int tx_power_dbm, int ap_channel);

/// @brief For an image with a built-in network: starts the setup access point
/// after 60 s without any network, and stops it once connected and unused.
/// Call periodically; does nothing in router mode.
void OfferSetupWhenOffline();

/// @brief Gives the setup access point the operator's password (wifi.ap.psk).
/// Empty, or not 8 to 63 characters, means the generated one. Call before
/// StartWifi() and again periodically; a change restarts a running setup
/// access point.
/// @param psk The configured password.
void SetSetupPassword(const std::string& psk);

/// @brief Passes the station's name server to the access point's clients. Does
/// nothing until the station has one, or when it is already passed on; call
/// periodically while the access point shares the uplink.
void OfferUplinkDns();

/// @brief Lists the clients joined to the access point.
/// @return A JSON array of {"mac","ip"} ("ip" empty until the DHCP lease), or
/// "[]" when the access point is off.
std::string AccessPointClientsJson();

/// @brief Scans for networks; blocks for about two seconds.
/// @param max_results Most networks to report, strongest first.
/// @return A JSON array of {"ssid","bssid","signal","flags"}, or "[]" when the
/// scan fails.
std::string ScanWifi(int max_results);

}  // namespace iot::esp32_port

#endif  // ESP32_PORTS_ESP32_MAIN_WIFI_H_
