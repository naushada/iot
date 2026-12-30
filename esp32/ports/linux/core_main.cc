// Core of the emulated device. Starts the web side and restarts it if it dies.
//   esp32-core --schema <file> --data <dir> --web <esp32-web> --www <dir>
//              [--port <n>]
#include <sys/wait.h>
#include <unistd.h>

#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>

#include "config_service.h"
#include "data_store.h"
#include "device_runner.h"
#include "firewall_service.h"
#include "http_settings.h"
#include "identity.h"
#include "line_pipe.h"
#include "log.h"
#include "mbedtls_channel.h"
#include "radio_settings.h"
#include "responder.h"
#include "runner_config.h"
#include "server.h"
#include "tls_server.h"
#include "udp_socket.h"

namespace {

volatile std::sig_atomic_t g_stop = 0;

void OnSignal(int /*signal*/) { g_stop = 1; }

struct Options {
  std::string schema = "config/schema.lua";
  std::string data = ".";
  std::string web = "esp32-web";
  std::string www = "www";
  std::string port;  // Empty: http.port from the configuration.
};

struct Child {
  pid_t pid{-1};
  int to{-1};
  int from{-1};
};

Child StartWeb(const Options& options, const iot::HttpSettings& http,
               const std::string& host_label) {
  const std::string port =
      options.port.empty() ? std::to_string(http.port) : options.port;
  const std::string https_port =
      http.secure ? std::to_string(http.https_port) : "0";
  int down[2];
  int up[2];
  if (::pipe(down) != 0) return {};
  if (::pipe(up) != 0) {
    ::close(down[0]);
    ::close(down[1]);
    return {};
  }
  const pid_t pid = ::fork();
  if (pid == 0) {
    ::dup2(down[0], STDIN_FILENO);
    ::dup2(up[1], STDOUT_FILENO);
    for (const int fd : {down[0], down[1], up[0], up[1]}) ::close(fd);
    ::execl(options.web.c_str(), "esp32-web", "--www", options.www.c_str(),
            "--port", port.c_str(), "--https-port", https_port.c_str(),
            "--data", options.data.c_str(), "--mdns-name", host_label.c_str(),
            static_cast<char*>(nullptr));
    ::_exit(127);
  }
  ::close(down[0]);
  ::close(up[1]);
  return {pid, down[1], up[0]};
}

}  // namespace

// Running out of memory should end the process; nothing catches it.
// NOLINTNEXTLINE(bugprone-exception-escape)
int main(int argc, char** argv) {
  Options options;
  for (int i = 1; i + 1 < argc; i += 2) {
    const std::string option = argv[i];
    if (option == "--schema") options.schema = argv[i + 1];
    if (option == "--data") options.data = argv[i + 1];
    if (option == "--web") options.web = argv[i + 1];
    if (option == "--www") options.www = argv[i + 1];
    if (option == "--port") options.port = argv[i + 1];
  }
  static_cast<void>(std::signal(SIGINT, OnSignal));
  static_cast<void>(std::signal(SIGTERM, OnSignal));
  static_cast<void>(std::signal(SIGPIPE, SIG_IGN));

  const std::string version = "0.2.0";
  iot::DataStore store;
  iot::ConfigService config(&store, options.data + "/config.lua");
  // The web port and the LwM2M ports can never be cut by a rule (docs/11).
  iot::FirewallService firewall(&config, &store,
                                {{iot::Proto::kUdp, 5353},  // mDNS
                                 {iot::Proto::kUdp, 5683},
                                 {iot::Proto::kUdp, 5684}});
  iot::SetHttpValidators(&config, true);
  iot::SetRadioValidators(&config);
  iot::SetRunnerValidators(&config);
  config.SetValidator("iot.hostname", [](const nlohmann::json& value) {
    return iot::mdns::HostNameError(value.get<std::string>());
  });
  config.SetValidator("iot.hostname", [](const nlohmann::json& value) {
    return iot::mdns::HostNameError(value.get<std::string>());
  });
  if (!config.Load(options.schema)) {
    iot::Log("core: cannot read schema " + options.schema);
    return 1;
  }
  store.Set("iot.version", version);
  // Read once: a change takes effect at the next start, as on the board.
  const iot::HttpSettings http = iot::ReadHttpSettings(config);
  firewall.Protect({iot::Proto::kTcp,
                    options.port.empty()
                        ? http.port
                        : static_cast<std::uint16_t>(std::stoi(options.port))});
  if (http.secure) firewall.Protect({iot::Proto::kTcp, http.https_port});

  iot::DeviceRunner runner(&store, [] {
    return std::make_unique<iot::MbedtlsChannel>(
        std::make_unique<iot::posix_port::UdpSocket>());
  });
  Child web;
  iot::ProtocolServer server(
      &config, &store,
      [&web](const std::string& text) {
        iot::linux_port::WriteLine(web.to, text);
      },
      [&config, &runner, &options](const std::string& action) {
        if (action == "wifi-scan") return;  // No radio here.
        if (action == "factory-reset") {
          config.FactoryReset();
          iot::posix_port::RemoveCertificate(options.data);
        }
        runner.Restart();
      });

  while (g_stop == 0) {
    web = StartWeb(
        options, http,
        iot::mdns::HostLabel(config.Value("iot.hostname").get<std::string>(),
                             config.Value("iot.serial").get<std::string>(),
                             "emulation"));
    server.Reset();
    iot::linux_port::LineReader reader(web.from);
    while (g_stop == 0 && !reader.closed()) {
      const auto wanted = iot::RunnerConfigFrom(
          config, version, iot::posix_port::UdpSocket::LocalAddressTowards);
      runner.Configure(wanted);
      firewall.Refresh(std::chrono::system_clock::now());
      store.Set("net.iface.active.ip", wanted.device.lan_ip);
      if (const auto text = reader.Next(std::chrono::milliseconds(100))) {
        server.Handle(*text);
      }
      server.Flush();
    }
    ::close(web.to);
    ::close(web.from);
    if (web.pid > 0) {
      ::kill(web.pid, SIGTERM);
      ::waitpid(web.pid, nullptr, 0);
    }
    if (g_stop == 0) {
      iot::Log("core: web side stopped; restarting");
      ::sleep(1);
    }
  }
  return 0;
}
