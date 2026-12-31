/// @file
/// @brief The sockets of iot-relayd on an ACE reactor: the listener boards
/// connect to, and the one the cloud's proxy uses.
#ifndef MODULES_SERVER_RELAY_DAEMON_SERVER_H_
#define MODULES_SERVER_RELAY_DAEMON_SERVER_H_

#include <ace/Reactor.h>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>

#include "relay/hub.h"

namespace iot::relay {

/// @brief Where the daemon listens.
struct ServerConfig {
  std::uint16_t board_port{8081};  ///< Reached through Caddy.
  /// Loopback only: anyone who can reach it can use any board's UI.
  std::uint16_t proxy_port{8082};
};

class Connection;

/// @brief Accepts connections and carries the Hub's decisions out. One thread.
class Server final : public HubIo {
 public:
  /// Called with each new value of cloud.relay.wanted.
  using Publisher = std::function<void(const std::string&)>;

  /// @brief Creates a server that does not listen yet.
  /// @param reactor Must outlive this object.
  /// @param publish Writes the waiting list to the data store.
  Server(ACE_Reactor* reactor, Publisher publish);
  ~Server() override;

  /// @brief Opens both listeners.
  /// @param config Ports.
  /// @return False if either cannot be opened.
  bool Listen(const ServerConfig& config);

  /// @brief Changes how long a board's reply is waited for (Hub::SetLimits).
  /// @param answer Without any of the reply arriving.
  /// @param cap In all.
  void SetLimits(std::chrono::seconds answer, std::chrono::seconds cap) {
    hub_.SetLimits(answer, cap);
  }

  /// @brief Takes over the stored waiting list.
  /// @param wanted_json The value of cloud.relay.wanted.
  void Load(const std::string& wanted_json);

  /// @brief Timers, pings and the removal of dead connections. Call after
  /// every turn of the reactor, and at least once a second.
  void Tick();

  void Answer(std::uint64_t browser, const std::string& response) override;
  void ToBoard(const std::string& endpoint,
               const std::string& message) override;
  void CloseBoard(const std::string& endpoint) override;
  void Store(const std::string& wanted_json) override;

 private:
  friend class Connection;
  class Listener;

  static Now Time();
  void Add(int handle, bool board);
  // Marks a connection for removal; Reap() frees it and tells the hub.
  void Retire(std::uint64_t id);
  void Reap();

  ACE_Reactor* reactor_;
  Publisher publish_;
  Hub hub_;
  std::unique_ptr<Listener> board_listener_;
  std::unique_ptr<Listener> proxy_listener_;
  std::map<std::uint64_t, std::unique_ptr<Connection>> connections_;
  std::map<std::string, std::uint64_t> boards_;  // Endpoint to connection.
  std::uint64_t next_id_{0};
};

}  // namespace iot::relay

#endif  // MODULES_SERVER_RELAY_DAEMON_SERVER_H_
