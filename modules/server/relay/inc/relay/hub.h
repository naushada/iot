/// @file
/// @brief What relayd does, without its sockets: browser requests in, frames to
/// boards, responses back, and the upkeep of who is waiting or idle.
#ifndef MODULES_SERVER_RELAY_INC_RELAY_HUB_H_
#define MODULES_SERVER_RELAY_INC_RELAY_HUB_H_

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>

#include "relay/http.h"
#include "relay/sessions.h"
#include "relay/wanted.h"

namespace iot::relay {

/// A board has this long to answer, counted again from whenever part of a
/// reply arrives from it: on a weak link a large file takes minutes.
constexpr std::chrono::seconds kAnswerLimit{70};  ///< The default.
/// No request waits longer than this, whatever arrives; iot-httpd gives up
/// just after.
constexpr std::chrono::minutes kAnswerCap{10};  ///< The default.
/// Requests one board may have unanswered: what an ESP32 holds (12 in
/// progress and 16 waiting, RelayBridge). A page asks for many at once.
constexpr std::size_t kMaxPending = 28;

/// @brief Both clocks: wall time for expiry, monotonic for timeouts.
struct Now {
  Clock::time_point wall;    ///< Shared with other processes.
  Sessions::TimePoint mono;  ///< Unaffected by clock changes.
};

/// @brief What the hub asks of the network and the data store. None of these
/// may call back into the hub.
class HubIo {
 public:
  virtual ~HubIo() = default;

  /// @brief Answers a browser request; its connection then closes.
  /// @param browser The id given to Browser().
  /// @param response Raw HTTP response.
  virtual void Answer(std::uint64_t browser, const std::string& response) = 0;

  /// @brief Sends one binary message to a connected board.
  /// @param endpoint The board.
  /// @param message An encoded Frame.
  virtual void ToBoard(const std::string& endpoint,
                       const std::string& message) = 0;

  /// @brief Ends a board's connection.
  /// @param endpoint The board.
  virtual void CloseBoard(const std::string& endpoint) = 0;

  /// @brief Publishes the waiting list.
  /// @param wanted_json The value for cloud.relay.wanted.
  virtual void Store(const std::string& wanted_json) = 0;
};

/// @brief The relay's state. One thread.
class Hub {
 public:
  /// @brief Creates an empty hub.
  /// @param io Must outlive this object.
  /// @param tokens Where tokens come from.
  explicit Hub(HubIo* io, Wanted::TokenSource tokens = RandomToken);

  /// @brief Changes the waits, for requests from now on.
  /// @param answer Without any of the reply arriving.
  /// @param cap In all; raised to `answer` if below it.
  void SetLimits(std::chrono::seconds answer, std::chrono::seconds cap) {
    answer_ = answer;
    cap_ = cap < answer ? answer : cap;
  }

  /// @brief Takes over a stored waiting list, after a restart.
  /// @param wanted_json The value of cloud.relay.wanted.
  /// @param now Current time.
  void Load(const std::string& wanted_json, Now now);

  /// @brief A request from the cloud's proxy. X-Relay-Endpoint names the
  /// board; X-Relay-Action: cancel stops waiting for it.
  /// @param browser Id for the answer, unique among open requests.
  /// @param request The request.
  /// @param now Current time.
  void Browser(std::uint64_t browser, const Request& request, Now now);

  /// @brief A browser connection closed before its answer.
  /// @param browser Its id.
  void BrowserGone(std::uint64_t browser);

  /// @brief A board asks to connect. An older connection of the same board is
  /// closed.
  /// @param endpoint The name it gave.
  /// @param token The token it presented.
  /// @param now Current time.
  /// @return True if accepted.
  bool BoardConnect(const std::string& endpoint, const std::string& token,
                    Now now);

  /// @brief A binary message from a connected board.
  /// @param endpoint The board that sent it.
  /// @param message An encoded Frame.
  /// @return False if it is not a frame; the connection should be closed.
  bool BoardMessage(const std::string& endpoint, const std::string& message);

  /// @brief Part of a message has arrived from a board: it is still sending, so
  /// its waiting requests get more time.
  /// @param endpoint The board.
  /// @param now Current time.
  void BoardReceiving(const std::string& endpoint, Now now);

  /// @brief A board's connection ended.
  /// @param endpoint The board.
  void BoardClosed(const std::string& endpoint);

  /// @brief Expires waiting entries, closes idle boards and gives up on
  /// unanswered requests. Call about once a second.
  /// @param now Current time.
  void Tick(Now now);

 private:
  struct Pending {
    std::uint64_t browser;
    std::string endpoint;
    Sessions::TimePoint deadline;
    Sessions::TimePoint cap;  ///< The deadline never passes this.
  };

  void Drop(const std::string& endpoint);
  std::size_t PendingFor(const std::string& endpoint) const;

  HubIo* io_;
  Wanted wanted_;
  std::chrono::seconds answer_{kAnswerLimit};
  std::chrono::seconds cap_{kAnswerCap};
  Sessions sessions_;
  std::map<std::uint32_t, Pending> pending_;  // By frame id.
  std::uint32_t next_id_{0};
};

}  // namespace iot::relay

#endif  // MODULES_SERVER_RELAY_INC_RELAY_HUB_H_
