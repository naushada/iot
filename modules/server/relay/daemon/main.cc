/// @file
/// @brief iot-relayd: relays a device's web UI over a connection the device
/// opens (esp32/docs/21-remote-ui-relay-spec.md).
///
/// Arguments: ds-socket=PATH board-port=N proxy-port=N

#include <ace/Log_Msg.h>
#include <ace/OS_NS_signal.h>
#include <ace/Reactor.h>
#include <ace/Time_Value.h>

#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "data_store/client.hpp"
#include "data_store/value.hpp"
#include "server.h"

namespace {

constexpr const char* kAnswerKey = "cloud.relay.answer.sec";
constexpr const char* kAnswerMaxKey = "cloud.relay.answer.max.sec";
constexpr const char* kWantedKey = "cloud.relay.wanted";
constexpr const char* kStateKey = "services.cloud.iot.relayd.state";

volatile std::sig_atomic_t stop_requested = 0;

extern "C" void RequestStop(int) { stop_requested = 1; }

std::string Argument(int argc, char** argv, const std::string& name,
                     const std::string& fallback) {
  const std::string prefix = name + "=";
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg.rfind(prefix, 0) == 0) return arg.substr(prefix.size());
  }
  return fallback;
}

std::uint16_t Port(const std::string& text) {
  const auto value = std::strtol(text.c_str(), nullptr, 10);
  return value > 0 && value <= 65535 ? static_cast<std::uint16_t>(value) : 0;
}

// An integer key, or the default when it is unset.
std::chrono::seconds Seconds(data_store::Client* store, const char* key,
                             std::chrono::seconds fallback) {
  std::vector<data_store::Client::GetResult> got;
  if (store->get({key}, got).ok && !got.empty() && got[0].has_value) {
    const auto value = data_store::to_int32(got[0].value);
    if (value && *value > 0) return std::chrono::seconds(*value);
  }
  return fallback;
}

}  // namespace

int main(int argc, char** argv) {
  data_store::Client store;
  const auto connected = store.connect(Argument(argc, argv, "ds-socket", ""));
  if (!connected.ok) {
    ACE_ERROR((LM_ERROR, ACE_TEXT("%D relayd: no data store: %C\n"),
               connected.err.c_str()));
    return 1;
  }
  const auto write = [&store](const char* key, const std::string& value) {
    const auto result = store.set(key, data_store::Value{value});
    if (!result.ok) {
      ACE_ERROR((LM_ERROR, ACE_TEXT("%D relayd: cannot write %C: %C\n"), key,
                 result.err.c_str()));
    }
  };

  iot::relay::ServerConfig config;
  config.board_port = Port(Argument(argc, argv, "board-port", "8081"));
  config.proxy_port = Port(Argument(argc, argv, "proxy-port", "8082"));

  ACE_Reactor* reactor = ACE_Reactor::instance();
  iot::relay::Server server(reactor, [&write](const std::string& wanted) {
    write(kWantedKey, wanted);
  });
  if (config.board_port == 0 || config.proxy_port == 0 ||
      !server.Listen(config)) {
    ACE_ERROR((LM_ERROR, ACE_TEXT("%D relayd: cannot listen\n")));
    return 1;
  }

  std::vector<data_store::Client::GetResult> stored;
  if (store.get({kWantedKey}, stored).ok && !stored.empty() &&
      stored[0].has_value) {
    server.Load(data_store::to_string(stored[0].value).value_or("[]"));
  }

  ACE_OS::signal(SIGINT, RequestStop);
  ACE_OS::signal(SIGTERM, RequestStop);
  ACE_OS::signal(SIGPIPE, SIG_IGN);
  write(kStateKey, "running");
  ACE_DEBUG((LM_INFO,
             ACE_TEXT("%D relayd: boards on %d, proxy on 127.0.0.1:%d\n"),
             config.board_port, config.proxy_port));

  // The waits are read again now and then, so a change needs no restart.
  constexpr std::chrono::seconds kReread{10};
  auto read_at = std::chrono::steady_clock::time_point{};
  while (stop_requested == 0) {
    const auto now = std::chrono::steady_clock::now();
    if (now - read_at >= kReread) {
      read_at = now;
      server.SetLimits(Seconds(&store, kAnswerKey, iot::relay::kAnswerLimit),
                       Seconds(&store, kAnswerMaxKey, iot::relay::kAnswerCap));
    }
    ACE_Time_Value wait(1);
    reactor->handle_events(wait);
    server.Tick();
  }
  write(kStateKey, "exited");
  return 0;
}
