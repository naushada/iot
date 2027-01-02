// Device firmware entry point: starts Wi-Fi, mounts the storage, then runs the
// core (config, firewall, LwM2M client, line protocol) and the web side (device
// UI) as two tasks joined by line queues (docs/01, docs/12).
#include <esp_app_desc.h>
#include <esp_event.h>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_mac.h>
#include <esp_netif.h>
#include <esp_ota_ops.h>
#include <esp_pthread.h>
#include <esp_random.h>
#include <esp_spiffs.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <nvs_flash.h>
#include <sdkconfig.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "api.h"
#include "cloud_update.h"
#include "config_service.h"
#include "core_link.h"
#include "data_store.h"
#include "device_runner.h"
#include "firewall_service.h"
#include "http_server.h"
#include "http_settings.h"
#include "identity.h"
#include "line_queue.h"
#include "log.h"
#include "lwip_hook.h"
#include "mbedtls_channel.h"
#include "mdns_server.h"
#include "netif_uplink.h"
#include "radio_settings.h"
#include "relay_bridge.h"
#include "relay_client.h"
#include "responder.h"
#include "router.h"
#include "routing_view.h"
#include "runner_config.h"
#include "server.h"
#include "stats.h"
#include "udp_socket.h"
#if CONFIG_IDF_TARGET_ESP32S3
#include "http_source.h"
#include "ota_target.h"
#include "storage_reader.h"
#include "relay_tls.h"
#include "tls_server.h"
#endif
#include "ui_access.h"
#include "wifi.h"

namespace {

constexpr const char* kTag = "iot";
// Networks listed by one scan; each takes about 100 bytes of the reply.
constexpr int kMaxScanResults = 20;
// Below either of these the UI waits or is told to try again, and the client
// lists are left empty. The block matters: router traffic fragments the heap.
constexpr std::size_t kLowHeap = 48 * 1024;
constexpr std::size_t kLowBlock = 24 * 1024;
// Built in as PROJECT_VER (esp32/scripts/version.sh).
const char* const kVersion = esp_app_get_description()->version;
// A new image that has served nothing by then is rolled back.
constexpr std::chrono::minutes kConfirmLimit{10};

// Everything the two tasks share. Lives for the life of the firmware.
struct Device {
  // Set by the core task from http.access, read by the web task. Closed to
  // the WAN side until the core has looked.
  std::atomic<iot::UiReach> ui_reach{iot::UiReach::kAccessPoint};
  // Read once, before the tasks start.
  iot::HttpSettings http;
  std::vector<std::string> certificate_names;  // Set before the tasks.
  // The mDNS host label, set by the core task from iot.serial.
  std::mutex name_mutex;
  std::string host_label;
  iot::line::Queue to_core;
  iot::line::Queue to_web;
  // Relayed requests, between the relay task and the web task.
  iot::posix_port::RelayBridge relay;
  iot::DataStore store;
  iot::ConfigService config{&store, "/data/config.lua"};
  iot::FirewallService firewall{&config,
                                &store,
                                {{iot::Proto::kUdp, 5353},  // mDNS
                                 {iot::Proto::kUdp, 5683},
                                 {iot::Proto::kUdp, 5684}}};
};

bool Mount(const char* label, const char* path) {
  esp_vfs_spiffs_conf_t conf = {};
  conf.base_path = path;
  conf.partition_label = label;
  conf.max_files = 8;
  conf.format_if_mount_failed = true;
  return esp_vfs_spiffs_register(&conf) == ESP_OK;
}

// The UI's partition. The ESP32-S3 has one for each firmware slot, so that an
// update or a rollback changes both together.
const char* WwwPartition() {
#if CONFIG_IDF_TARGET_ESP32S3
  const esp_partition_t* running = esp_ota_get_running_partition();
  return running->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1 ? "www_1"
                                                             : "www_0";
#else
  return "www";
#endif
}

std::string RandomToken() {
  std::uint8_t bytes[16];
  esp_fill_random(bytes, sizeof bytes);
  char text[33];
  for (std::size_t i = 0; i < sizeof bytes; ++i) {
    std::snprintf(text + 2 * i, 3, "%02x", bytes[i]);
  }
  return text;
}

// The last three bytes of the station MAC address, in hex.
std::string MacSuffix() {
  std::uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  char text[8];
  std::snprintf(text, sizeof text, "%02x%02x%02x", mac[3], mac[4], mac[5]);
  return text;
}

// The serial is the factory base MAC. A value already saved is kept.
void SeedSerial(iot::ConfigService* config) {
  if (config->Value("iot.serial") != "") return;
  std::array<std::uint8_t, 6> mac{};
  if (esp_efuse_mac_get_default(mac.data()) != ESP_OK) return;
  const auto result =
      config->Set({{"iot.serial", iot::SerialFromMac(mac)}}, iot::Role::kAdmin);
  if (result.status >= 300) iot::Log("serial: " + result.error);
}

// Where mDNS answers: the interfaces from which the UI can be reached.
std::vector<iot::posix_port::Interface> MdnsInterfaces(iot::UiReach reach) {
  std::vector<iot::posix_port::Interface> out;
  for (const char* key : {"WIFI_AP_DEF", "WIFI_STA_DEF"}) {
    const bool access_point = std::string(key) == "WIFI_AP_DEF";
    if (!iot::UiAllows(reach, access_point)) continue;
    esp_netif_t* netif = esp_netif_get_handle_from_ifkey(key);
    esp_netif_ip_info_t ip = {};
    if (netif != nullptr && esp_netif_is_netif_up(netif) &&
        esp_netif_get_ip_info(netif, &ip) == ESP_OK && ip.ip.addr != 0) {
      out.push_back({ip.ip.addr, ip.netmask.addr});
    }
  }
  return out;
}

bool LowMemory() {
  return esp_get_free_heap_size() < kLowHeap ||
         heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) < kLowBlock;
}

// The cause of the last reset, in words.
const char* ResetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:
      return "power on";
    case ESP_RST_SW:
      return "software restart";
    case ESP_RST_PANIC:
      return "panic (crash)";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:
      return "watchdog";
    case ESP_RST_BROWNOUT:
      return "brownout (power dip)";
    case ESP_RST_DEEPSLEEP:
      return "deep sleep wake";
    case ESP_RST_EXT:
      return "reset pin";
    default:
      return "unknown";
  }
}

// Logs the least stack the calling task has had free, at most once a minute,
// so the stack sizes below can be set from measurements.
void LogStackMargin(const char* name) {
  static thread_local auto last = std::chrono::steady_clock::now();
  const auto now = std::chrono::steady_clock::now();
  if (now - last < std::chrono::minutes(1)) return;
  last = now;
  const auto unused = uxTaskGetStackHighWaterMark(nullptr);
  iot::StatSet(std::string("stack.") + name + ".unused",
               static_cast<std::int64_t>(unused));
  ESP_LOGI(kTag, "%s stack: %u bytes never used", name,
           static_cast<unsigned>(unused));
}

// Runs a function on its own task with a stack the DTLS handshake fits in.
template <typename Fn>
std::thread Spawn(const char* name, std::size_t stack, Fn fn) {
  esp_pthread_cfg_t cfg = esp_pthread_get_default_config();
  cfg.thread_name = name;
  cfg.stack_size = stack;
  esp_pthread_set_cfg(&cfg);
  return std::thread(std::move(fn));
}

// Puts the Wi-Fi station state where the UI reads it (same keys as Linux).
void PublishWifi(Device* device) {
  const auto info = iot::esp32_port::ReadWifi();
  device->store.Set({
      {"wifi.assoc.state", info.connected ? "connected" : "disconnected"},
      {"wifi.assoc.ssid", info.ssid},
      {"wifi.signal.rssi", info.rssi},
      {"wifi.dhcp.state", info.connected ? "bound" : "none"},
      {"wifi.dhcp.ip", info.ip},
      {"wifi.dhcp.mask", info.mask},
      {"wifi.dhcp.gateway", info.gateway},
      {"wifi.dhcp.dns", info.dns},
  });
}

// The active uplink and the Routes page (net.ifaces, net.routes, net.dns, as
// net-router publishes them on Linux), then the status of each bearer the
// device has, active or not, so a standby bearer never shows stale values.
void PublishUplink(Device* device, const iot::esp32_port::UplinkInfo& uplink) {
  auto netifs = iot::esp32_port::ReadNetifs();
  // The access point is listed only while it is in use.
  if (!iot::esp32_port::RouterRunning()) {
    netifs.erase(std::remove_if(netifs.begin(), netifs.end(),
                                [](const iot::Netif& n) { return n.lan; }),
                 netifs.end());
  }
  device->store.Set(
      {{"net.iface.active", uplink.name},
       {"net.iface.active.ip", uplink.address},
       {"net.ifaces", nlohmann::json(iot::IfaceRows(netifs)).dump()},
       {"net.routes",
        nlohmann::json(iot::RouteRows(netifs, uplink.name, uplink.gateway))
            .dump()},
       {"net.dns", uplink.dns}});
  for (const auto& netif : netifs) {
    // Cellular and Ethernet add their publishers here with their drivers.
    if (netif.name == "wlan0") PublishWifi(device);
  }
}

// The tasks that exist are the services; the Services page lists them.
void PublishServices(Device* device) {
  const auto wifi = device->store.Get("wifi.assoc.state");
  device->store.Set(
      {{"services.ds.state", "running"},
       {"services.httpd.state", "running"},
       {"services.net.router.state",
        iot::esp32_port::RouterRunning() ? "running" : "stopped"},
       {"services.lwm2m.client.state", "running"},
       {"services.wifi.client.state",
        wifi && wifi->value == "connected" ? "running" : "stopped"}});
}

void RunCore(Device* device) {
  const auto boot_at = std::chrono::steady_clock::now();
  std::size_t dropped = 0;  // Messages the web channel has dropped.
  iot::DeviceRunner runner(&device->store, [] {
    return std::make_unique<iot::MbedtlsChannel>(
        std::make_unique<iot::posix_port::UdpSocket>());
  });
  runner.SetNote([] {
    return "heap free " + std::to_string(esp_get_free_heap_size()) + ", min " +
           std::to_string(esp_get_minimum_free_heap_size());
  });
#if CONFIG_IDF_TARGET_ESP32S3
  static iot::esp32_port::OtaTarget slot;
  static iot::ota::UpdateService updates(&slot, {"esp32s3", "esp32s3-n16r8"},
                                         kVersion, iot::esp32_port::ReadSlots);
  bool pending = iot::esp32_port::ReadSlots().pending;
#endif
  iot::ProtocolServer server(
      &device->config, &device->store,
      [device](const std::string& line) { device->to_web.Push(line); },
      [&](const std::string& action) {
        if (action == "ui-served") {
#if CONFIG_IDF_TARGET_ESP32S3
          // It boots, has a network and can be reached: keep this image.
          const auto pushed = device->config.Value("update.cloud.version");
          if (pending && !(pushed.is_string() && pushed == kVersion)) {
            iot::esp32_port::ConfirmImage();
            pending = false;
          }
#endif
          return;
        }
        if (action == "wifi-scan") {
          const std::string found = iot::esp32_port::ScanWifi(kMaxScanResults);
          ESP_LOGI(kTag, "wifi scan: %u bytes",
                   static_cast<unsigned>(found.size()));
          device->store.Set("wifi.scan.results", found);
          return;
        }
        if (action == "factory-reset") {
          device->config.FactoryReset();
          // Nothing the device wrote survives: the whole data partition
          // (settings, certificate) and NVS (the generated password).
          if (esp_spiffs_format("config") != ESP_OK ||
              nvs_flash_erase() != ESP_OK) {
            ESP_LOGE(kTag, "factory reset: flash not fully erased");
          }
        }
        if (action == "reboot" || action == "factory-reset") {
          std::this_thread::sleep_for(std::chrono::milliseconds(500));
          esp_restart();
        }
        runner.Restart();
      });
#if CONFIG_IDF_TARGET_ESP32S3
  server.SetUpdater(&updates);
  static const auto spare_web = iot::esp32_port::MeasureSpareWeb();
  server.SetStorage([] {
    return iot::esp32_port::ReadStorage(slot.web_written() ? std::nullopt
                                                           : spare_web);
  });
  // The cloud's push (docs/06): Object 5 asks, this thread downloads.
  static std::atomic<bool> restart{false};
  static iot::ota::CloudUpdate cloud_update(
      &updates, iot::esp32_port::FetchHttp,
      {[device] {
         const auto value = device->config.Value("update.cloud.version");
         return value.is_string() ? value.get<std::string>() : std::string();
       },
       [device](const std::string& version) {
         device->config.Set({{"update.cloud.version", version}},
                            iot::Role::kAdmin);
       }},
      kVersion, [] { restart = true; });
  Spawn("update", 10240, [] { cloud_update.Run(); }).detach();
  runner.SetUpdate(&cloud_update);
  // The cloud relay (docs/21): the client core asks, this thread connects.
  static iot::posix_port::RelayClient relay(
      &runner.GetRelay(), &device->relay, [device](const std::string& host) {
        // Read at each connection, so a change needs no restart.
        const auto value = device->config.Value("iot.relay.stall.sec");
        const auto seconds =
            value.is_number_integer() ? value.get<long>() : 120L;
        return iot::esp32_port::DialTls(
            host, std::chrono::seconds(std::clamp(seconds, 5L, 3600L)));
      });
  Spawn("relay", 10240, [] { relay.Run(); }).detach();
  runner.GetRelay().SetConnector(
      [](const iot::RelayTarget& target) { relay.Connect(target); });
#endif
  while (true) {
#if CONFIG_IDF_TARGET_ESP32S3
    if (restart) {
      // Time for the cloud to read the state before the board goes.
      std::this_thread::sleep_for(std::chrono::seconds(3));
      esp_restart();
    }
    // A new image that registers is kept, whether or not anyone opens the UI.
    if (pending) {
      const auto state = device->store.Get("iot.conn.state");
      if (state && state->value == "registered") {
        iot::esp32_port::ConfirmImage();
        pending = false;
      }
    }
    if (pending && std::chrono::steady_clock::now() - boot_at > kConfirmLimit) {
      iot::esp32_port::RollBack();
    }
#endif
    auto wanted =
        iot::RunnerConfigFrom(device->config, kVersion,
                              iot::posix_port::UdpSocket::LocalAddressTowards);
    // Nothing reaches the bootstrap server until some uplink is up, whatever
    // the bearer, so keep the client idle until then. A change of uplink
    // starts a new session.
    const auto uplink = iot::esp32_port::ReadUplink();
    if (uplink.up()) {
      wanted.uplink = uplink.name + " " + uplink.address;
      // lwIP does not fill in a connected socket's local address, so the
      // socket lookup above gives 0.0.0.0 here.
      wanted.device.lan_ip = uplink.address;
    } else {
      wanted.device.bs_uri.clear();
    }
    runner.Configure(wanted);
    device->firewall.Refresh(std::chrono::system_clock::now());
    static std::string saved_text;
    const auto networks_text = device->config.Value("wifi.networks");
    if (networks_text.is_string() &&
        networks_text.get<std::string>() != saved_text) {
      saved_text = networks_text.get<std::string>();
      std::vector<iot::esp32_port::StationNetwork> networks;
      const auto parsed = nlohmann::json::parse(saved_text, nullptr, false);
      if (parsed.is_array()) {
        for (const auto& item : parsed) {
          if (!item.is_object()) continue;
          networks.push_back({item.value("ssid", std::string()),
                              item.value("psk", std::string()),
                              item.value("priority", 0)});
        }
      }
      iot::esp32_port::SetStationNetworks(networks);
    }
    iot::esp32_port::AccessPointConfig access_point;
    const auto text = [&](const char* key) {
      const auto value = device->config.Value(key);
      return value.is_string() ? value.get<std::string>() : std::string();
    };
    if (const auto ip = text("wifi.ap.ip"); !ip.empty()) access_point.ip = ip;
    access_point.ssid = text("wifi.ap.ssid");
    access_point.psk = text("wifi.ap.psk");
    iot::esp32_port::SetSetupPassword(access_point.psk);
    const auto radio = iot::ReadRadioSettings(device->config);
    iot::esp32_port::SetRadio(radio.country, radio.tx_power_dbm,
                              radio.ap_channel);
    iot::esp32_port::ApplyRouter(
        device->config.Value("services.net.router.enable") == true,
        access_point, device->firewall.Forwards());
    device->ui_reach = iot::UiReachFor(text("http.access"),
                                       iot::esp32_port::RouterRunning(),
                                       iot::esp32_port::ReadWifi().connected);
    {
      auto label = iot::mdns::HostLabel(text("iot.hostname"),
                                        text("iot.serial"), MacSuffix());
      const std::lock_guard<std::mutex> lock(device->name_mutex);
      device->host_label = std::move(label);
    }
    iot::esp32_port::RetryStalledJoin();
    iot::esp32_port::OfferSetupWhenOffline();
    PublishUplink(device, uplink);
    PublishServices(device);
    std::map<std::string, iot::Value> readings{
        {"iot.heap.free", static_cast<std::int64_t>(esp_get_free_heap_size())},
        {"iot.heap.min",
         static_cast<std::int64_t>(esp_get_minimum_free_heap_size())}};
    // The flow list and the counters are built once a second.
    static auto flows_at = std::chrono::steady_clock::time_point{};
    const auto now = std::chrono::steady_clock::now();
    if (now - flows_at >= std::chrono::seconds(1)) {
      flows_at = now;
      const bool roomy = !LowMemory();
      iot::StatSet(
          "uptime.sec",
          std::chrono::duration_cast<std::chrono::seconds>(now - boot_at)
              .count());
      iot::StatSet("heap.free",
                   static_cast<std::int64_t>(esp_get_free_heap_size()));
      iot::StatSet("heap.min",
                   static_cast<std::int64_t>(esp_get_minimum_free_heap_size()));
      readings.insert(
          {{"iot.stats", iot::StatsJson()},
           {"net.nat.flows", roomy && iot::esp32_port::RouterRunning()
                                 ? iot::esp32_port::ClientFlowsJson()
                                 : std::string("[]")},
           {"wifi.ap.clients", roomy && iot::esp32_port::RouterRunning()
                                   ? iot::esp32_port::AccessPointClientsJson()
                                   : std::string("[]")}});
    }
    device->store.Set(readings);
    if (const auto line = device->to_core.Pop(std::chrono::milliseconds(100))) {
      server.Handle(*line);
    }
    server.Flush();
    const std::size_t lost =
        device->to_core.Dropped() + device->to_web.Dropped();
    if (lost != dropped) {
      dropped = lost;
      iot::Log("web: requests or replies dropped so far: " +
               std::to_string(lost));
    }
    LogStackMargin("core");
  }
}

void RunWeb(Device* device) {
  iot::web::CoreLink link(
      [device](const std::string& line) { device->to_core.Push(line); },
      [device](std::chrono::milliseconds timeout) {
        return device->to_web.Pop(timeout);
      });
  iot::web::Api api(&link, RandomToken);
  iot::posix_port::HttpServer server(&api, "/www");
  server.SetBusyCheck([] {
    const bool low = LowMemory();
    if (low) {
      ESP_LOGW(kTag,
               "low memory: UI request held or refused (free %u, block %u)",
               static_cast<unsigned>(esp_get_free_heap_size()),
               static_cast<unsigned>(
                   heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
    }
    return low;
  });
  server.SetPeerFilter([device](std::uint32_t peer) {
    const iot::UiReach reach = device->ui_reach;
    if (reach == iot::UiReach::kEveryone) return true;
    esp_netif_t* ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    esp_netif_ip_info_t lan = {};
    const bool on_access_point =
        ap != nullptr && esp_netif_get_ip_info(ap, &lan) == ESP_OK &&
        iot::SameNetwork(peer, lan.ip.addr, lan.netmask.addr);
    return iot::UiAllows(reach, on_access_point);
  });
#if CONFIG_IDF_TARGET_ESP32S3
  static iot::posix_port::TlsServer tls;  // Outlives every session.
  if (device->http.secure) {
    // No fallback to plain HTTP: that would hand passwords to the network
    // the owner asked to keep them from (docs/16).
    if (!tls.Init("/data", device->certificate_names) ||
        !server.ListenSecure(device->http.https_port,
                             [](int fd) { return tls.Accept(fd); })) {
      iot::Log("web: HTTPS cannot start");
      return;
    }
  }
#endif
  if (!server.Listen(device->http.port)) {
    ESP_LOGE(kTag, "cannot listen on port %u",
             static_cast<unsigned>(device->http.port));
    return;
  }
  iot::posix_port::MdnsServer names;
  std::chrono::steady_clock::time_point names_at{};
  bool told = false;
  server.Run(-1, [&] {
    const auto now = std::chrono::steady_clock::now();
    while (auto request = device->relay.Next()) {
      server.Inject(std::move(request));
    }
    // Relayed requests arrive in memory, so poll() cannot wake for them.
    server.SetInterval(
        std::chrono::milliseconds(device->relay.IsOpen() ? 20 : 200));
    // The core keeps a new image once the UI has been served.
    if (!told && server.Served()) {
      told = link.Call("POST", "/v1/actions/ui-served", "viewer").status == 202;
    }
    if (now >= names_at) {
      names_at = now + std::chrono::seconds(1);
      iot::mdns::Identity identity;
      {
        const std::lock_guard<std::mutex> lock(device->name_mutex);
        identity.host = device->host_label;
      }
      identity.services.push_back({"_http._tcp", device->http.port});
      if (device->http.secure) {
        identity.services.push_back({"_https._tcp", device->http.https_port});
      }
      names.Update(MdnsInterfaces(device->ui_reach), identity, now);
    }
    names.Poll(now);
    while (const auto line = device->to_web.Pop(std::chrono::milliseconds(0))) {
      link.Receive(*line);
    }
    LogStackMargin("web");
    return true;
  });
}

}  // namespace

extern "C" void app_main() {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
      err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    nvs_flash_erase();
    nvs_flash_init();
  }
  esp_netif_init();
  esp_event_loop_create_default();
  if (!Mount("config", "/data") || !Mount(WwwPartition(), "/www")) {
    ESP_LOGE(kTag, "cannot mount flash storage");
  }
  ESP_LOGI(kTag, "free heap at start: %u bytes",
           static_cast<unsigned>(esp_get_free_heap_size()));

  // Why the device started: the first thing to know about a crash or a
  // brownout. Kept as a note for the Diagnostics page and logged once.
  iot::Log(std::string("boot: reset reason ") + ResetReasonText());
  iot::StatNote("boot.reset_reason", ResetReasonText());

  static Device device;
#if CONFIG_IDF_TARGET_ESP32S3
  iot::SetHttpValidators(&device.config, true);
#else
  iot::SetHttpValidators(&device.config, false);
#endif
  iot::SetRadioValidators(&device.config);
  iot::SetRunnerValidators(&device.config);
  device.config.SetValidator("iot.hostname", [](const nlohmann::json& value) {
    return iot::mdns::HostNameError(value.get<std::string>());
  });
  if (!device.config.Load("/www/schema.lua")) {
    ESP_LOGE(kTag, "cannot read the schema");
  }
  device.store.Set("iot.version", kVersion);
  SeedSerial(&device.config);
  device.http = iot::ReadHttpSettings(device.config);
  {
    const auto text = [](const char* key) {
      const auto value = device.config.Value(key);
      return value.is_string() ? value.get<std::string>() : std::string();
    };
    // Read once, as the certificate is: a rename counts after a reboot.
    device.certificate_names = iot::mdns::CertificateNames(
        text("iot.hostname"), text("iot.serial"), MacSuffix());
  }
  device.firewall.Protect({iot::Proto::kTcp, device.http.port});
  if (device.http.secure) {
    device.firewall.Protect({iot::Proto::kTcp, device.http.https_port});
  }
  if (const auto psk = device.config.Value("wifi.ap.psk"); psk.is_string()) {
    iot::esp32_port::SetSetupPassword(psk.get<std::string>());
  }
  iot::esp32_port::StartWifi(CONFIG_IOT_WIFI_SSID, CONFIG_IOT_WIFI_PASSWORD);

  iot::esp32_port::InstallFirewallHook(&device.firewall);
  auto core = Spawn("core", 16384, [] { RunCore(&device); });
  auto web = Spawn("web", 16384, [] { RunWeb(&device); });
  core.detach();
  web.detach();
}
