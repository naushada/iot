#include "wifi.h"

#include <esp_event.h>
#include <esp_log.h>
#include <esp_mac.h>
#include <esp_netif.h>
#include <esp_netif_sntp.h>
#include <esp_random.h>
#include <esp_wifi.h>
#include <nvs.h>

#include <cstdio>
#include <cstring>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace iot::esp32_port {
namespace {

constexpr const char* kTag = "wifi";

void OnEvent(void* /*arg*/, esp_event_base_t base, int32_t id, void* /*data*/) {
  if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
    esp_wifi_connect();
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    ESP_LOGW(kTag, "disconnected; retrying");
    esp_wifi_connect();
  } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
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

}  // namespace

void StartWifi(const std::string& ssid, const std::string& password) {
  const bool station = !ssid.empty();
  if (station) {
    esp_netif_create_default_wifi_sta();
  } else {
    esp_netif_create_default_wifi_ap();
  }
  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  esp_wifi_init(&init);
  esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &OnEvent, nullptr);
  esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &OnEvent, nullptr);

  wifi_config_t config = {};
  if (station) {
    CopyText(ssid, config.sta.ssid, sizeof config.sta.ssid);
    CopyText(password, config.sta.password, sizeof config.sta.password);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &config);
    // The clock matters for logs and registration times; DTLS-PSK needs none.
    esp_sntp_config_t sntp = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    esp_netif_sntp_init(&sntp);
  } else {
    std::uint8_t mac[6] = {};
    esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
    char name[24];
    std::snprintf(name, sizeof name, "iot-%02x%02x%02x", mac[3], mac[4],
                  mac[5]);
    const std::string key = AccessPointPassword();
    CopyText(name, config.ap.ssid, sizeof config.ap.ssid);
    config.ap.ssid_len = static_cast<std::uint8_t>(std::strlen(name));
    CopyText(key, config.ap.password, sizeof config.ap.password);
    config.ap.max_connection = 4;
    config.ap.authmode = WIFI_AUTH_WPA2_PSK;
    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &config);
    ESP_LOGW(kTag,
             "no Wi-Fi configured: access point \"%s\", password \"%s\","
             " UI at http://192.168.4.1/",
             name, key.c_str());
  }
  esp_wifi_start();
}

namespace {

std::string Dotted(const esp_ip4_addr_t& address) {
  char text[16];
  std::snprintf(text, sizeof text, IPSTR, IP2STR(&address));
  return text;
}

}  // namespace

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
