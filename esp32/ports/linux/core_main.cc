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
#include "identity.h"
#include "line_pipe.h"
#include "log.h"
#include "mbedtls_channel.h"
#include "server.h"
#include "udp_socket.h"

namespace {

volatile std::sig_atomic_t g_stop = 0;

void OnSignal(int /*signal*/) { g_stop = 1; }

struct Options {
  std::string schema = "config/schema.lua";
  std::string data = ".";
  std::string web = "esp32-web";
  std::string www = "www";
  std::string port = "8080";
};

struct Child {
  pid_t pid{-1};
  int to{-1};
  int from{-1};
};

Child StartWeb(const Options& options) {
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
            "--port", options.port.c_str(), static_cast<char*>(nullptr));
    ::_exit(127);
  }
  ::close(down[0]);
  ::close(up[1]);
  return {pid, down[1], up[0]};
}

iot::RunnerConfig FromConfig(const iot::ConfigService& config,
                             const std::string& version) {
  const auto text = [&config](const char* key) {
    return config.Value(key).get<std::string>();
  };
  iot::RunnerConfig out;
  out.device.serial = text("iot.serial");
  out.device.bs_uri = text("iot.bs.uri");
  out.device.bs_psk = iot::HexToBytes(text("iot.bs.psk.key")).value_or("");
  if (config.Value("iot.bs.psk.override") == true) {
    out.device.bs_identity = text("iot.bs.psk.identity");
  }
  out.device.version = version;
  if (const auto uri = iot::ParseCoapsUri(out.device.bs_uri)) {
    out.device.lan_ip =
        iot::linux_port::UdpSocket::LocalAddressTowards(uri->host, uri->port);
  }
  return out;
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
  iot::FirewallService firewall(
      &config, &store,
      {{iot::Proto::kTcp, static_cast<std::uint16_t>(std::stoi(options.port))},
       {iot::Proto::kUdp, 5683},
       {iot::Proto::kUdp, 5684}});
  if (!config.Load(options.schema)) {
    iot::Log("core: cannot read schema " + options.schema);
    return 1;
  }
  store.Set("iot.version", version);

  iot::DeviceRunner runner(&store, [] {
    return std::make_unique<iot::MbedtlsChannel>(
        std::make_unique<iot::linux_port::UdpSocket>());
  });
  Child web;
  iot::ProtocolServer server(
      &config, &store,
      [&web](const std::string& text) {
        iot::linux_port::WriteLine(web.to, text);
      },
      [&config, &runner](const std::string& action) {
        if (action == "factory-reset") config.FactoryReset();
        runner.Restart();
      });

  while (g_stop == 0) {
    web = StartWeb(options);
    server.Reset();
    iot::linux_port::LineReader reader(web.from);
    while (g_stop == 0 && !reader.closed()) {
      const auto wanted = FromConfig(config, version);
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
