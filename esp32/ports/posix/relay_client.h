/// @file
/// @brief The board's connection to the cloud relay (docs/21): one WebSocket,
/// made when the cloud asks for it, carrying the browser's requests.
#ifndef ESP32_PORTS_POSIX_RELAY_CLIENT_H_
#define ESP32_PORTS_POSIX_RELAY_CLIENT_H_

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

#include "relay.h"
#include "relay_bridge.h"
#include "stream.h"

namespace iot::posix_port {

/// @brief Owns the connection. Run() is the body of its thread.
class RelayClient {
 public:
  /// Connects to the host's HTTPS port and verifies its certificate; null if
  /// it cannot. Read() of the stream must not block.
  using Dialer = std::function<std::unique_ptr<Stream>(const std::string&)>;

  /// @brief Time limits.
  struct Limits {
    std::chrono::milliseconds handshake{10000};  ///< For the upgrade's answer.
    /// Without a byte from the cloud, which pings every 30 s.
    std::chrono::milliseconds silence{90000};
  };

  /// @brief Binds the parts.
  /// @param relay Says whether connecting is allowed, and is told how it goes.
  /// @param bridge Requests go there and responses come from it.
  /// @param dialer Makes the TLS connection.
  /// @param limits Time limits.
  RelayClient(Relay* relay, RelayBridge* bridge, Dialer dialer, Limits limits);
  /// @brief The same with the usual limits.
  /// @param relay As above.
  /// @param bridge As above.
  /// @param dialer As above.
  RelayClient(Relay* relay, RelayBridge* bridge, Dialer dialer)
      : RelayClient(relay, bridge, std::move(dialer), Limits()) {}

  /// @brief The relay's connector: replaces any connection with a new one.
  /// Does not block.
  /// @param target Where and with which token.
  void Connect(const RelayTarget& target);

  /// @brief Serves one connection after another until Stop().
  void Run();

  /// @brief Makes Run() return.
  void Stop();

 private:
  bool Superseded();
  void Session(const RelayTarget& target);
  Relay::Link Serve(Stream* stream, const RelayTarget& target);

  Relay* relay_;
  RelayBridge* bridge_;
  Dialer dialer_;
  Limits limits_;
  std::mutex mutex_;
  std::condition_variable wake_;
  std::optional<RelayTarget> next_;
  std::atomic<bool> stop_{false};
};

}  // namespace iot::posix_port

#endif  // ESP32_PORTS_POSIX_RELAY_CLIENT_H_
