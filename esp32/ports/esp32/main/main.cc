// Device firmware entry point: starts Wi-Fi, mounts the storage, then runs the
// core (config, firewall, LwM2M client, line protocol) and the web side (device
// UI) as two tasks joined by line queues (docs/01, docs/12).
#include <esp_event.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_netif_ip_addr.h>
#include <esp_pthread.h>
#include <esp_random.h>
#include <esp_spiffs.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <nvs_flash.h>
#include <sdkconfig.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>

#include "api.h"
#include "config_service.h"
#include "core_link.h"
#include "data_store.h"
#include "device_runner.h"
#include "firewall_service.h"
#include "http_server.h"
#include "line_queue.h"
#include "log.h"
#include "lwip_hook.h"
#include "mbedtls_channel.h"
#include "netif_uplink.h"
#include "router.h"
#include "runner_config.h"
#include "server.h"
#include "stats.h"
#include "udp_socket.h"
#include "wifi.h"

namespace {

constexpr const char* kTag = "iot";
// Networks listed by one scan; each takes about 100 bytes of the reply.
constexpr int kMaxScanResults = 20;
constexpr const char* kVersion = "0.2.0";

// Everything the two tasks share. Lives for the life of the firmware.
struct Device {
  iot::esp32_port::LineQueue to_core;
  iot::esp32_port::LineQueue to_web;
  iot::DataStore store;
  iot::ConfigService config{&store, "/data/config.lua"};
  iot::FirewallService firewall{
      &config,
      &store,
      {{iot::Proto::kTcp, static_cast<std::uint16_t>(CONFIG_IOT_HTTP_PORT)},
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

std::string RandomToken() {
  std::uint8_t bytes[16];
  esp_fill_random(bytes, sizeof bytes);
  char text[33];
  for (std::size_t i = 0; i < sizeof bytes; ++i) {
    std::snprintf(text + 2 * i, 3, "%02x", bytes[i]);
  }
  return text;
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

// One interface's address, as the Routes page lists it.
struct IfaceView {
  bool up{false};
  std::string ip;       // "192.168.1.11/24"
  std::string network;  // "192.168.1.0/24"
  std::string address;  // "192.168.1.11"
  std::string mac;
};

std::string Dotted(std::uint32_t lwip_address) {
  esp_ip4_addr_t value;
  value.addr = lwip_address;
  char text[16];
  std::snprintf(text, sizeof text, IPSTR, IP2STR(&value));
  return text;
}

IfaceView ReadIface(const char* key) {
  IfaceView view;
  esp_netif_t* netif = esp_netif_get_handle_from_ifkey(key);
  esp_netif_ip_info_t info = {};
  if (netif == nullptr || esp_netif_get_ip_info(netif, &info) != ESP_OK ||
      info.ip.addr == 0) {
    return view;
  }
  view.up = true;
  const auto prefix = std::to_string(__builtin_popcount(info.netmask.addr));
  view.address = Dotted(info.ip.addr);
  view.ip = view.address + "/" + prefix;
  view.network = Dotted(info.ip.addr & info.netmask.addr) + "/" + prefix;
  std::uint8_t mac[6] = {};
  if (esp_netif_get_mac(netif, mac) == ESP_OK) {
    char text[18];
    std::snprintf(text, sizeof text, "%02x:%02x:%02x:%02x:%02x:%02x", mac[0],
                  mac[1], mac[2], mac[3], mac[4], mac[5]);
    view.mac = text;
  }
  return view;
}

// The Routes page: interfaces, routes and resolvers, the way net-router
// publishes them on Linux (net.ifaces, net.routes, net.dns).
void PublishRouting(Device* device, const iot::esp32_port::UplinkInfo& uplink) {
  const IfaceView sta = ReadIface("WIFI_STA_DEF");
  const bool router = iot::esp32_port::RouterRunning();
  const IfaceView ap = router ? ReadIface("WIFI_AP_DEF") : IfaceView{};
  auto iface = [](const char* name, const IfaceView& v) {
    return std::string("{\"name\":\"") + name + "\",\"state\":\"" +
           (v.up ? "UP" : "DOWN") + "\",\"ip\":\"" + v.ip + "\",\"mac\":\"" +
           v.mac + "\"}";
  };
  std::string ifaces = "[" + iface("wlan0", sta);
  if (router) ifaces += "," + iface("ap0", ap);
  ifaces += "]";
  std::string routes = "[";
  if (uplink.up()) {
    const IfaceView active = ReadIface(esp_netif_get_ifkey(uplink.netif));
    routes += "{\"dst\":\"default\",\"gateway\":\"" + uplink.gateway +
              "\",\"dev\":\"" + uplink.name + "\",\"proto\":\"dhcp\"},";
    routes += "{\"dst\":\"" + active.network + "\",\"dev\":\"" + uplink.name +
              "\",\"proto\":\"kernel\",\"scope\":\"link\",\"prefsrc\":\"" +
              active.address + "\"}";
  }
  if (ap.up) {
    routes += std::string(uplink.up() ? "," : "") + "{\"dst\":\"" + ap.network +
              "\",\"dev\":\"ap0\",\"proto\":\"kernel\","
              "\"scope\":\"link\",\"prefsrc\":\"" +
              ap.address + "\"}";
  }
  routes += "]";
  device->store.Set("net.ifaces", ifaces);
  device->store.Set("net.routes", routes);
  device->store.Set("net.dns", uplink.dns);
}

// Puts the Wi-Fi station state where the UI reads it (same keys as Linux).
void PublishWifi(Device* device, const iot::esp32_port::UplinkInfo& uplink) {
  const auto info = iot::esp32_port::ReadWifi();
  auto& store = device->store;
  store.Set("net.iface.active", uplink.name);
  store.Set("net.iface.active.ip", uplink.address);
  store.Set("wifi.assoc.state", info.connected ? "connected" : "disconnected");
  store.Set("wifi.assoc.ssid", info.ssid);
  store.Set("wifi.signal.rssi", info.rssi);
  store.Set("wifi.dhcp.state", info.connected ? "bound" : "none");
  store.Set("wifi.dhcp.ip", info.ip);
  store.Set("wifi.dhcp.mask", info.mask);
  store.Set("wifi.dhcp.gateway", info.gateway);
  store.Set("wifi.dhcp.dns", info.dns);
  PublishRouting(device, uplink);
  // The tasks that exist are the services; the Services page lists them.
  store.Set("services.ds.state", "running");
  store.Set("services.httpd.state", "running");
  store.Set("services.net.router.state",
            iot::esp32_port::RouterRunning() ? "running" : "stopped");
  store.Set("services.lwm2m.client.state", "running");
  store.Set("services.wifi.client.state",
            info.connected ? "running" : "stopped");
}

void RunCore(Device* device) {
  const auto boot_at = std::chrono::steady_clock::now();
  iot::DeviceRunner runner(&device->store, [] {
    return std::make_unique<iot::MbedtlsChannel>(
        std::make_unique<iot::posix_port::UdpSocket>());
  });
  runner.SetNote([] {
    return "heap free " + std::to_string(esp_get_free_heap_size()) + ", min " +
           std::to_string(esp_get_minimum_free_heap_size());
  });
  iot::ProtocolServer server(
      &device->config, &device->store,
      [device](const std::string& line) { device->to_web.Push(line); },
      [device, &runner](const std::string& action) {
        if (action == "wifi-scan") {
          const std::string found = iot::esp32_port::ScanWifi(kMaxScanResults);
          ESP_LOGI(kTag, "wifi scan: %u bytes",
                   static_cast<unsigned>(found.size()));
          device->store.Set("wifi.scan.results", found);
          return;
        }
        if (action == "factory-reset") device->config.FactoryReset();
        if (action == "reboot" || action == "factory-reset") {
          std::this_thread::sleep_for(std::chrono::milliseconds(500));
          esp_restart();
        }
        runner.Restart();
      });
  while (true) {
    auto wanted =
        iot::RunnerConfigFrom(device->config, kVersion,
                              iot::posix_port::UdpSocket::LocalAddressTowards);
    // Nothing reaches the bootstrap server until some uplink is up, whatever
    // the bearer, so keep the client idle until then. A change of uplink
    // starts a new session.
    const auto uplink = iot::esp32_port::ReadUplink();
    if (uplink.up()) {
      wanted.uplink = uplink.name + " " + uplink.address;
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
    iot::esp32_port::ApplyRouter(
        device->config.Value("services.net.router.enable") == true,
        access_point, device->firewall.Forwards());
    PublishWifi(device, uplink);
    // The flow list and the counters are built once a second.
    static auto flows_at = std::chrono::steady_clock::time_point{};
    const auto now = std::chrono::steady_clock::now();
    if (now - flows_at >= std::chrono::seconds(1)) {
      flows_at = now;
      iot::StatSet(
          "uptime.sec",
          std::chrono::duration_cast<std::chrono::seconds>(now - boot_at)
              .count());
      iot::StatSet("heap.free",
                   static_cast<std::int64_t>(esp_get_free_heap_size()));
      iot::StatSet("heap.min",
                   static_cast<std::int64_t>(esp_get_minimum_free_heap_size()));
      device->store.Set("iot.stats", iot::StatsJson());
      device->store.Set("net.nat.flows",
                        iot::esp32_port::RouterRunning()
                            ? iot::esp32_port::ClientFlowsJson()
                            : std::string("[]"));
      device->store.Set("wifi.ap.clients",
                        iot::esp32_port::RouterRunning()
                            ? iot::esp32_port::AccessPointClientsJson()
                            : std::string("[]"));
    }
    device->store.Set("iot.heap.free",
                      static_cast<int>(esp_get_free_heap_size()));
    device->store.Set("iot.heap.min",
                      static_cast<int>(esp_get_minimum_free_heap_size()));
    if (const auto line = device->to_core.Pop(std::chrono::milliseconds(100))) {
      server.Handle(*line);
    }
    server.Flush();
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
  if (!server.Listen(static_cast<std::uint16_t>(CONFIG_IOT_HTTP_PORT))) {
    ESP_LOGE(kTag, "cannot listen on port %d", CONFIG_IOT_HTTP_PORT);
    return;
  }
  server.Run(-1, [device, &link] {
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
  if (!Mount("config", "/data") || !Mount("www", "/www")) {
    ESP_LOGE(kTag, "cannot mount flash storage");
  }
  ESP_LOGI(kTag, "free heap at start: %u bytes",
           static_cast<unsigned>(esp_get_free_heap_size()));

  // Why the device started: the first thing to know about a crash or a
  // brownout. Kept as a note for the Diagnostics page and logged once.
  iot::Log(std::string("boot: reset reason ") + ResetReasonText());
  iot::StatNote("boot.reset_reason", ResetReasonText());

  static Device device;
  if (!device.config.Load("/www/schema.lua")) {
    ESP_LOGE(kTag, "cannot read the schema");
  }
  device.store.Set("iot.version", kVersion);
  iot::esp32_port::StartWifi(CONFIG_IOT_WIFI_SSID, CONFIG_IOT_WIFI_PASSWORD);

  iot::esp32_port::InstallFirewallHook(&device.firewall);
  auto core = Spawn("core", 16384, [] { RunCore(&device); });
  auto web = Spawn("web", 16384, [] { RunWeb(&device); });
  core.detach();
  web.detach();
}
