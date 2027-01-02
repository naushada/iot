#include "wifi.h"

#include <esp_event.h>
#include <esp_log.h>
#include <esp_mac.h>
#include <esp_netif.h>
#include <esp_netif_sntp.h>
#include <esp_random.h>
#include <esp_wifi.h>
#include <lwip/ip4_addr.h>
#include <nvs.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

#include "radio_settings.h"
#include "stats.h"

namespace iot::esp32_port {
namespace {

constexpr const char* kTag = "wifi";
// DHCP server option "offer a name server" (ESP-IDF softap_sta example).
constexpr std::uint8_t kOfferDns = 0x02;
// The address of the setup access point, ESP-IDF's default.
constexpr const char* kSetupIp = "192.168.4.1";

// The usual reasons a station loses or fails to join an access point
// (wifi_err_reason_t), in words an operator can act on.
const char* ReasonText(int reason) {
  switch (reason) {
    case WIFI_REASON_AUTH_EXPIRE:
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
      return "wrong password or handshake failed";
    case WIFI_REASON_NO_AP_FOUND:
      return "network not found";
    case WIFI_REASON_BEACON_TIMEOUT:
    case WIFI_REASON_ASSOC_EXPIRE:
      return "signal lost";
    case WIFI_REASON_ASSOC_LEAVE:
    case WIFI_REASON_AUTH_LEAVE:
      return "left by the access point";
    case WIFI_REASON_ASSOC_TOOMANY:
      return "access point is full";
    case WIFI_REASON_ROAMING:
      return "roaming";
    default:
      return "other";
  }
}

// The uplinks and where the rotation stands. Touched by the Wi-Fi event task
// and by the core task, so under a mutex.
std::mutex g_mutex;
std::vector<StationNetwork>
    g_networks;                       // Saved ones by priority, built-in last.
StationNetwork g_builtin;             // What the image was built with.
std::vector<StationNetwork> g_saved;  // The list last given.
std::size_t g_index = 0;
int g_failures = 0;
constexpr int kAttemptsPerNetwork = 3;
// A join is under way or has succeeded: the driver takes no second one, and
// leaving it raises a disconnect event.
std::atomic<bool> g_joining{false};
// When the join under way began, and how long it may take.
std::atomic<std::chrono::steady_clock::time_point> g_join_began{};
constexpr std::chrono::seconds kJoinLimit{20};

// With a station and nothing to join, the driver warns about every 100 ms that
// it has no AP to connect to, whether or not it is asked to connect. Its
// warnings are off for that long; errors still show.
void HushDriver(bool nothing_to_join) {
  esp_log_level_set("wifi", nothing_to_join ? ESP_LOG_ERROR : ESP_LOG_INFO);
}

void Connect() {
  if (esp_wifi_connect() != ESP_OK) return;
  g_join_began = std::chrono::steady_clock::now();
  g_joining = true;
}

void UseNetwork(const StationNetwork& network) {
  wifi_config_t config = {};
  std::strncpy(reinterpret_cast<char*>(config.sta.ssid), network.ssid.c_str(),
               sizeof config.sta.ssid - 1);
  std::strncpy(reinterpret_cast<char*>(config.sta.password),
               network.psk.c_str(), sizeof config.sta.password - 1);
  const esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &config);
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "cannot use \"%s\": %s", network.ssid.c_str(),
             esp_err_to_name(err));
  }
}

void OnEvent(void* /*arg*/, esp_event_base_t base, int32_t id, void* data) {
  if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
    const std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_joining && !g_networks.empty()) Connect();
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    g_joining = false;
    {
      const std::lock_guard<std::mutex> lock(g_mutex);
      if (g_networks.size() > 1 && ++g_failures >= kAttemptsPerNetwork) {
        g_failures = 0;
        g_index = (g_index + 1) % g_networks.size();
        UseNetwork(g_networks[g_index]);
        ESP_LOGW(kTag, "trying \"%s\"", g_networks[g_index].ssid.c_str());
      }
    }
    const auto* lost = static_cast<const wifi_event_sta_disconnected_t*>(data);
    const int reason = lost != nullptr ? lost->reason : 0;
    StatAdd("wifi.disconnects");
    StatSet("wifi.last_reason_code", reason);
    StatNote("wifi.last_reason", ReasonText(reason));
    const std::lock_guard<std::mutex> lock(g_mutex);
    if (g_networks.empty()) return;  // The last saved network was removed.
    ESP_LOGW(kTag, "disconnected (%s, code %d); retrying", ReasonText(reason),
             reason);
    Connect();
  } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    const std::lock_guard<std::mutex> lock(g_mutex);
    g_failures = 0;
    ESP_LOGI(kTag, "got an address");
  }
}

const char* AuthName(wifi_auth_mode_t mode) {
  switch (mode) {
    case WIFI_AUTH_OPEN:
      return "OPEN";
    case WIFI_AUTH_WEP:
      return "WEP";
    case WIFI_AUTH_WPA_PSK:
      return "WPA-PSK";
    case WIFI_AUTH_WPA2_PSK:
      return "WPA2-PSK";
    case WIFI_AUTH_WPA_WPA2_PSK:
      return "WPA/WPA2-PSK";
    case WIFI_AUTH_WPA3_PSK:
      return "WPA3-PSK";
    case WIFI_AUTH_WPA2_WPA3_PSK:
      return "WPA2/WPA3-PSK";
    default:
      return "OTHER";
  }
}

// The access point password: 8 hex digits made on first boot, kept in NVS and
// printed on the console, so it is unique to the device.
std::string AccessPointPassword() {
  nvs_handle_t handle;
  char text[16] = {};
  std::size_t size = sizeof text;
  if (nvs_open("iot", NVS_READWRITE, &handle) != ESP_OK) return "iotsetup";
  if (nvs_get_str(handle, "ap_pass", text, &size) != ESP_OK) {
    std::snprintf(text, sizeof text, "%08x",
                  static_cast<unsigned>(esp_random()));
    nvs_set_str(handle, "ap_pass", text);
    nvs_commit(handle);
  }
  nvs_close(handle);
  return text;
}

void CopyText(const std::string& from, std::uint8_t* to, std::size_t size) {
  std::strncpy(reinterpret_cast<char*>(to), from.c_str(), size - 1);
}

bool UsableKey(const std::string& key) {
  return key.size() >= 8 && key.size() <= 63;
}

// wifi.ap.psk, and whether the setup access point is the one running. Used by
// app_main before the tasks start, then by the core task only.
std::string g_own_key;
bool g_setup_up = false;
// The router's access point is running. Core task only.
bool g_router_up = false;
// When the station was last seen to lose its network; empty while it has one.
std::optional<std::chrono::steady_clock::time_point> g_offline_since;
constexpr std::chrono::seconds kOfflineLimit{60};

// The operator's password if there is a usable one, else the generated one.
std::string SetupPassword() {
  return UsableKey(g_own_key) ? g_own_key : AccessPointPassword();
}

// The name an access point gets when none is set.
std::string DefaultName() {
  std::uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
  char name[24];
  std::snprintf(name, sizeof name, "iot-%02x%02x%02x", mac[3], mac[4], mac[5]);
  return name;
}

// wifi.ap.channel. Used by app_main before the tasks start, then by the core
// task only.
int g_channel = 0;

wifi_config_t ApConfig(const std::string& name, const std::string& key) {
  wifi_config_t config = {};
  CopyText(name, config.ap.ssid, sizeof config.ap.ssid);
  config.ap.ssid_len = static_cast<std::uint8_t>(name.size());
  CopyText(key, config.ap.password, sizeof config.ap.password);
  config.ap.max_connection = 4;
  config.ap.channel = static_cast<std::uint8_t>(g_channel);
  config.ap.authmode = WIFI_AUTH_WPA2_PSK;
  return config;
}

// Runs the access point next to the station.
void StartAccessPoint(const std::string& ip, const std::string& name,
                      const std::string& key) {
  // StartWifi creates the access point's interface only if it starts one.
  // Without it the radio beacons but nobody gets an address and NAPT has
  // nothing to attach to.
  if (esp_netif_get_handle_from_ifkey("WIFI_AP_DEF") == nullptr) {
    esp_netif_create_default_wifi_ap();
  }
  // The access point's own /24; the DHCP pool starts after the device.
  if (esp_netif_t* ap_netif = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF")) {
    esp_netif_ip_info_t address = {};
    ip4_addr_t wanted = {};
    ip4addr_aton(ip.c_str(), &wanted);
    address.ip.addr = wanted.addr;
    address.gw.addr = wanted.addr;
    esp_netif_set_ip4_addr(&address.netmask, 255, 255, 255, 0);
    esp_netif_dhcps_stop(ap_netif);
    esp_netif_set_ip_info(ap_netif, &address);
  }
  wifi_config_t config = ApConfig(name, key);
  esp_wifi_set_mode(WIFI_MODE_APSTA);
  esp_wifi_set_config(WIFI_IF_AP, &config);
  // Stopped above to change the address, and it stays stopped unless asked:
  // without it clients join and get no address.
  if (esp_netif_t* ap_netif = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF")) {
    esp_netif_dhcps_start(ap_netif);
  }
}

}  // namespace

void StartWifi(const std::string& ssid, const std::string& password) {
  const bool built_in = !ssid.empty();
  // The station interface is needed either way: without a built-in network the
  // saved ones are joined next to the setup access point.
  esp_netif_create_default_wifi_sta();
  if (!built_in) esp_netif_create_default_wifi_ap();
  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  esp_wifi_init(&init);
  // Networks come from the image and the config file, never from what an
  // earlier image left in NVS.
  esp_wifi_set_storage(WIFI_STORAGE_RAM);
  esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &OnEvent, nullptr);
  esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &OnEvent, nullptr);

  if (built_in) {
    g_builtin = {ssid, password, 0};
    g_networks = {g_builtin};
    esp_wifi_set_mode(WIFI_MODE_STA);
    UseNetwork(g_builtin);
  } else {
    const std::string name = DefaultName();
    const std::string key = SetupPassword();
    g_setup_up = true;
    wifi_config_t config = ApConfig(name, key);
    esp_wifi_set_mode(WIFI_MODE_APSTA);
    esp_wifi_set_config(WIFI_IF_AP, &config);
    ESP_LOGW(kTag,
             "no Wi-Fi built in: access point \"%s\", password \"%s\","
             " UI at http://%s/",
             name.c_str(), key.c_str(), kSetupIp);
    HushDriver(true);  // Until a saved network is given.
  }
  // The clock matters for logs and registration times; DTLS-PSK needs none.
  esp_sntp_config_t sntp = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
  esp_netif_sntp_init(&sntp);
  esp_wifi_start();
}

namespace {

std::string Dotted(const esp_ip4_addr_t& address) {
  char text[16];
  std::snprintf(text, sizeof text, IPSTR, IP2STR(&address));
  return text;
}

}  // namespace

void SetStationNetworks(const std::vector<StationNetwork>& networks) {
  const std::lock_guard<std::mutex> lock(g_mutex);
  if (networks == g_saved && !g_networks.empty()) return;
  g_saved = networks;
  std::vector<StationNetwork> list;
  for (const auto& network : networks) {
    if (!network.ssid.empty()) list.push_back(network);
  }
  std::stable_sort(list.begin(), list.end(),
                   [](const StationNetwork& a, const StationNetwork& b) {
                     return a.priority > b.priority;
                   });
  const bool known = std::any_of(
      list.begin(), list.end(),
      [](const StationNetwork& n) { return n.ssid == g_builtin.ssid; });
  if (!g_builtin.ssid.empty() && !known) list.push_back(g_builtin);
  if (list.empty()) {
    if (g_networks.empty()) return;
    g_networks.clear();  // The last saved network was removed.
    HushDriver(true);
    esp_wifi_disconnect();
    UseNetwork({});
    return;
  }
  g_networks = list;
  HushDriver(false);
  g_index = 0;
  g_failures = 0;
  // Staying put while connected to a network that is still listed.
  wifi_ap_record_t ap = {};
  if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
    const std::string joined = reinterpret_cast<const char*>(ap.ssid);
    for (std::size_t i = 0; i < g_networks.size(); ++i) {
      if (g_networks[i].ssid == joined) {
        g_index = i;
        UseNetwork(g_networks[i]);  // A changed passphrase counts at next join.
        ESP_LOGI(kTag, "%u saved networks; staying on \"%s\"",
                 static_cast<unsigned>(g_networks.size()), joined.c_str());
        return;
      }
    }
  }
  ESP_LOGI(kTag, "%u saved networks; joining \"%s\"",
           static_cast<unsigned>(g_networks.size()),
           g_networks[0].ssid.c_str());
  // The driver refuses a new network while it is joining another, so leave
  // first: the disconnect event then connects, once this function has let go
  // of the mutex. A station that was not joining raises no event.
  const bool joining = g_joining;
  if (joining) esp_wifi_disconnect();
  UseNetwork(g_networks[0]);
  if (!joining) Connect();
}

void RetryStalledJoin() {
  wifi_ap_record_t ap = {};
  if (!g_joining || esp_wifi_sta_get_ap_info(&ap) == ESP_OK ||
      std::chrono::steady_clock::now() - g_join_began.load() < kJoinLimit) {
    return;
  }
  ESP_LOGW(kTag, "join did not finish; retrying");
  g_joining = false;
  esp_wifi_disconnect();
  Connect();
}

WifiInfo ReadWifi() {
  WifiInfo info;
  wifi_ap_record_t ap = {};
  esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  esp_netif_ip_info_t ip = {};
  if (netif == nullptr || esp_wifi_sta_get_ap_info(&ap) != ESP_OK ||
      esp_netif_get_ip_info(netif, &ip) != ESP_OK || ip.ip.addr == 0) {
    return info;
  }
  info.connected = true;
  info.ssid = reinterpret_cast<const char*>(ap.ssid);
  info.rssi = ap.rssi;
  info.ip = Dotted(ip.ip);
  info.mask = Dotted(ip.netmask);
  info.gateway = Dotted(ip.gw);
  esp_netif_dns_info_t dns = {};
  if (esp_netif_get_dns_info(netif, ESP_NETIF_DNS_MAIN, &dns) == ESP_OK) {
    info.dns = Dotted(dns.ip.u_addr.ip4);
  }
  return info;
}

void SetSetupPassword(const std::string& psk) {
  if (psk == g_own_key) return;
  g_own_key = psk;
  if (g_setup_up) {  // Its clients have to join again.
    StartAccessPoint(kSetupIp, DefaultName(), SetupPassword());
    ESP_LOGW(kTag, "setup access point password changed");
  }
}

void SetRadio(const std::string& country, int tx_power_dbm, int ap_channel) {
  static int power = 0;  // What the driver was last given.
  static std::string country_given;
  // With 802.11d on, the joined network's country counts while it is joined.
  if (country != country_given &&
      esp_wifi_set_country_code(country.c_str(), true) == ESP_OK) {
    country_given = country;
    power = 0;  // The country's radio data replaces the cap: set it again.
    wifi_country_t now = {};
    if (esp_wifi_get_country(&now) == ESP_OK && now.nchan > 0) {
      ESP_LOGI(kTag, "country %s: channels %d to %d", country.c_str(),
               now.schan, now.schan + now.nchan - 1);
    }
  }
  // A saved channel may be beyond a country chosen later.
  if (ap_channel > MaxApChannel(country)) ap_channel = 0;
  // The driver counts in quarters of a dBm.
  if (tx_power_dbm != power &&
      esp_wifi_set_max_tx_power(static_cast<std::int8_t>(tx_power_dbm * 4)) ==
          ESP_OK) {
    power = tx_power_dbm;
    ESP_LOGI(kTag, "transmit power at most %d dBm", power);
  }
  if (ap_channel == g_channel) return;
  g_channel = ap_channel;
  wifi_config_t config = {};
  wifi_mode_t mode = WIFI_MODE_NULL;
  if (esp_wifi_get_mode(&mode) == ESP_OK && mode == WIFI_MODE_APSTA &&
      esp_wifi_get_config(WIFI_IF_AP, &config) == ESP_OK) {
    config.ap.channel = static_cast<std::uint8_t>(g_channel);
    esp_wifi_set_config(WIFI_IF_AP, &config);
  }
}

void OfferSetupWhenOffline() {
  // Without a built-in network the setup access point is always up, and in
  // router mode the router's own is there to sign in on.
  if (g_builtin.ssid.empty() || g_router_up) {
    g_offline_since.reset();
    return;
  }
  wifi_ap_record_t uplink = {};
  if (esp_wifi_sta_get_ap_info(&uplink) == ESP_OK) {
    g_offline_since.reset();
    wifi_sta_list_t clients = {};
    // Whoever is on it, typically the one who just saved a network, keeps it.
    if (g_setup_up && esp_wifi_ap_get_sta_list(&clients) == ESP_OK &&
        clients.num == 0) {
      g_setup_up = false;
      esp_wifi_set_mode(WIFI_MODE_STA);
      ESP_LOGI(kTag, "connected: setup access point stopped");
    }
    return;
  }
  const auto now = std::chrono::steady_clock::now();
  if (!g_offline_since) g_offline_since = now;
  if (g_setup_up || now - *g_offline_since < kOfflineLimit) return;
  g_setup_up = true;
  const std::string name = DefaultName();
  const std::string key = SetupPassword();
  StartAccessPoint(kSetupIp, name, key);
  ESP_LOGW(kTag,
           "no network: access point \"%s\", password \"%s\", UI at "
           "http://%s/",
           name.c_str(), key.c_str(), kSetupIp);
}

void SetAccessPoint(bool on, const AccessPointConfig& setup) {
  g_router_up = on;
  if (!on) {
    g_setup_up = false;
    esp_wifi_set_mode(WIFI_MODE_STA);
    // Without a built-in network the setup access point is the way back in.
    if (g_builtin.ssid.empty()) {
      g_setup_up = true;
      StartAccessPoint(kSetupIp, DefaultName(), SetupPassword());
    }
    return;
  }
  g_setup_up = false;
  const std::string name =
      setup.ssid.empty() || setup.ssid.size() > 32 ? DefaultName() : setup.ssid;
  StartAccessPoint(setup.ip, name,
                   UsableKey(setup.psk) ? setup.psk : AccessPointPassword());

  OfferUplinkDns();
  ESP_LOGW(kTag, "access point \"%s\" (router on)", name.c_str());
}

void OfferUplinkDns() {
  // Clients get the station's name server, or they could not resolve names.
  esp_netif_t* ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  esp_netif_t* sta = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  esp_netif_dns_info_t dns = {};
  esp_netif_dns_info_t offered = {};
  if (ap == nullptr || sta == nullptr ||
      esp_netif_get_dns_info(sta, ESP_NETIF_DNS_MAIN, &dns) != ESP_OK ||
      dns.ip.u_addr.ip4.addr == 0) {  // Not joined yet: nothing to pass on.
    return;
  }
  if (esp_netif_get_dns_info(ap, ESP_NETIF_DNS_MAIN, &offered) == ESP_OK &&
      offered.ip.u_addr.ip4.addr == dns.ip.u_addr.ip4.addr) {
    return;
  }
  std::uint8_t offer = kOfferDns;
  esp_netif_dhcps_stop(ap);
  esp_netif_dhcps_option(ap, ESP_NETIF_OP_SET, ESP_NETIF_DOMAIN_NAME_SERVER,
                         &offer, sizeof offer);
  esp_netif_set_dns_info(ap, ESP_NETIF_DNS_MAIN, &dns);
  esp_netif_dhcps_start(ap);
  ESP_LOGI(kTag, "access point clients now get DNS %s",
           Dotted(dns.ip.u_addr.ip4).c_str());
}

std::string AccessPointClientsJson() {
  wifi_sta_list_t joined = {};
  esp_netif_t* ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  if (ap == nullptr || esp_wifi_ap_get_sta_list(&joined) != ESP_OK ||
      joined.num <= 0) {
    return "[]";
  }
  std::vector<esp_netif_pair_mac_ip_t> pairs(joined.num);
  for (int i = 0; i < joined.num; ++i) {
    std::memcpy(pairs[i].mac, joined.sta[i].mac, sizeof pairs[i].mac);
  }
  const bool leased = esp_netif_dhcps_get_clients_by_mac(
                          ap, joined.num, pairs.data()) == ESP_OK;
  nlohmann::json list = nlohmann::json::array();
  for (const auto& pair : pairs) {
    char mac[18];
    std::snprintf(mac, sizeof mac, "%02x:%02x:%02x:%02x:%02x:%02x", pair.mac[0],
                  pair.mac[1], pair.mac[2], pair.mac[3], pair.mac[4],
                  pair.mac[5]);
    list.push_back(
        {{"mac", mac},
         {"ip", leased && pair.ip.addr != 0 ? Dotted(pair.ip) : ""}});
  }
  return list.dump();
}

std::string ScanWifi(int max_results) {
  wifi_scan_config_t config = {};
  config.show_hidden = true;
  if (esp_wifi_scan_start(&config, true) != ESP_OK) return "[]";
  uint16_t count = static_cast<uint16_t>(max_results);
  std::vector<wifi_ap_record_t> found(count);
  if (esp_wifi_scan_get_ap_records(&count, found.data()) != ESP_OK) return "[]";
  nlohmann::json list = nlohmann::json::array();
  for (uint16_t i = 0; i < count; ++i) {
    const auto& ap = found[i];
    char bssid[18];
    std::snprintf(bssid, sizeof bssid, "%02x:%02x:%02x:%02x:%02x:%02x",
                  ap.bssid[0], ap.bssid[1], ap.bssid[2], ap.bssid[3],
                  ap.bssid[4], ap.bssid[5]);
    list.push_back({{"ssid", reinterpret_cast<const char*>(ap.ssid)},
                    {"bssid", bssid},
                    {"signal", ap.rssi},
                    {"flags", AuthName(ap.authmode)}});
  }
  return list.dump();
}

}  // namespace iot::esp32_port
