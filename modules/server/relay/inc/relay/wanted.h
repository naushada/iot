/// @file
/// @brief The boards the relay is waiting for: one-time tokens with an expiry,
/// shared with the DM server through cloud.relay.wanted
/// (esp32/docs/21-remote-ui-relay-spec.md).
#ifndef MODULES_SERVER_RELAY_INC_RELAY_WANTED_H_
#define MODULES_SERVER_RELAY_INC_RELAY_WANTED_H_

#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace iot::relay {

/// Wall-clock time: the expiry is shared between processes.
using Clock = std::chrono::system_clock;

/// How long a request waits for its board after the last browser request.
constexpr std::chrono::minutes kWaitLimit{5};

/// @brief One board the cloud wants to connect.
struct Entry {
  std::string endpoint;       ///< The board's LwM2M endpoint name.
  std::string token;          ///< Good for one connection by this endpoint.
  Clock::time_point expires;  ///< Not sent or accepted from this time on.
};

/// @brief Makes an unguessable token.
/// @return 64 hex characters, or empty if no randomness is available.
std::string RandomToken();

/// @brief Reads the stored list. Damaged or expired rows are left out.
/// @param json The value of cloud.relay.wanted.
/// @param now Current time.
/// @return The rows that may still be used.
std::vector<Entry> ParseWanted(const std::string& json, Clock::time_point now);

/// @brief The list as relayd keeps it. Not thread-safe: one reactor thread.
class Wanted {
 public:
  /// Returns a new token, or empty on failure.
  using TokenSource = std::function<std::string()>;

  /// @brief Creates an empty list.
  /// @param tokens Where tokens come from.
  explicit Wanted(TokenSource tokens = RandomToken);

  /// @brief Takes over the rows of a stored list, after a restart.
  /// @param json The value of cloud.relay.wanted.
  /// @param now Current time.
  void Load(const std::string& json, Clock::time_point now);

  /// @brief A browser asked for a board that is not connected. A waiting entry
  /// keeps its token and waits longer.
  /// @param endpoint The board.
  /// @param now Current time.
  /// @return True if the board is now waited for.
  bool Request(const std::string& endpoint, Clock::time_point now);

  /// @brief Stops waiting, at the operator's wish.
  /// @param endpoint The board.
  /// @return True if it was waited for.
  bool Cancel(const std::string& endpoint);

  /// @brief Checks a connecting board's token and uses it up.
  /// @param endpoint The name the board gave.
  /// @param token The token it presented.
  /// @param now Current time.
  /// @return True if the board may connect.
  bool Redeem(const std::string& endpoint, const std::string& token,
              Clock::time_point now);

  /// @brief Drops entries that have expired.
  /// @param now Current time.
  /// @return True if the list changed.
  bool Expire(Clock::time_point now);

  /// @brief Looks up one waiting board.
  /// @param endpoint The board.
  /// @return Its entry, or nullopt.
  std::optional<Entry> Find(const std::string& endpoint) const;

  /// @brief The value to store in cloud.relay.wanted.
  /// @return A JSON array of {endpoint, token, expires in Unix seconds}.
  std::string ToJson() const;

 private:
  TokenSource tokens_;
  std::map<std::string, Entry> entries_;  // By endpoint.
};

}  // namespace iot::relay

#endif  // MODULES_SERVER_RELAY_INC_RELAY_WANTED_H_
