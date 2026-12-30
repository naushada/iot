/// @file
/// @brief When the DM server tells a board to open its relay connection: an
/// Execute of /33001/0/0 carrying the token from cloud.relay.wanted
/// (esp32/docs/21-remote-ui-relay-spec.md). No sockets, so it is tested alone.
#ifndef MODULES_SERVER_LWM2M_INC_RELAY_COMMAND_H_
#define MODULES_SERVER_LWM2M_INC_RELAY_COMMAND_H_

#include <chrono>
#include <cstdint>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

namespace server::lwm2m::relay_command {

/// The data-store key relayd publishes its waiting list in.
inline constexpr const char* kWantedKey = "cloud.relay.wanted";
/// The Execute target: Object 33001, instance 0, resource 0 (Open).
inline constexpr std::uint32_t kObject = 33001;
/// First byte of the CoAP token, which marks the answers to these commands.
inline constexpr std::uint8_t kTokenTag = 0x20;
/// Sent again after this long without an answer.
inline constexpr std::chrono::seconds kResendUnanswered{5};
/// Sent again after this long if answered but the board is still waited for.
inline constexpr std::chrono::seconds kResendAnswered{30};

/// @brief One Execute to send.
struct Command {
  std::string endpoint;  ///< The registered board.
  std::string token;     ///< The Execute argument.
  std::uint32_t seq;     ///< 24 bits, for the CoAP token.
};

/// @brief Remembers what was sent. Thread-safe: the tick and the response
/// handler may run on different threads.
class Commander {
 public:
  /// @brief Decides what to send now.
  /// @param wanted_json The value of cloud.relay.wanted.
  /// @param registered Endpoint to registration location, which changes when a
  /// board registers again.
  /// @param wall Current time, against which entries expire.
  /// @param mono Current time, against which resends are spaced.
  /// @return The commands, none for an offline board or an expired entry.
  std::vector<Command> Due(const std::string& wanted_json,
                           const std::map<std::string, std::string>& registered,
                           std::chrono::system_clock::time_point wall,
                           std::chrono::steady_clock::time_point mono) {
    const std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Command> out;
    std::set<std::string> waiting;
    const auto rows = nlohmann::json::parse(wanted_json, nullptr, false);
    if (!rows.is_array()) {
      sent_.clear();
      return out;
    }
    for (const auto& row : rows) {
      if (!row.is_object()) continue;
      const auto endpoint = row.find("endpoint");
      const auto token = row.find("token");
      const auto expires = row.find("expires");
      if (endpoint == row.end() || !endpoint->is_string() ||
          token == row.end() || !token->is_string() || expires == row.end() ||
          !expires->is_number_integer()) {
        continue;
      }
      const std::chrono::system_clock::time_point until{
          std::chrono::seconds(expires->get<std::int64_t>())};
      if (until <= wall) continue;
      const std::string name = endpoint->get<std::string>();
      const auto board = registered.find(name);
      if (board == registered.end()) continue;  // Sent once it registers.
      waiting.insert(name);

      Sent& sent = sent_[name];
      const std::string value = token->get<std::string>();
      const bool fresh = sent.token != value || sent.location != board->second;
      const auto wait = sent.answered ? kResendAnswered : kResendUnanswered;
      if (!fresh && mono - sent.at < wait) continue;
      seq_ = (seq_ + 1) & 0xFFFFFF;
      if (fresh) sent = Sent{value, board->second, mono, seq_, seq_, false};
      sent.at = mono;
      sent.last = seq_;
      sent.answered = false;
      out.push_back({name, value, seq_});
    }
    // Forget boards that connected, were cancelled, expired or went offline.
    for (auto it = sent_.begin(); it != sent_.end();) {
      it = waiting.count(it->first) != 0 ? std::next(it) : sent_.erase(it);
    }
    return out;
  }

  /// @brief Records an answer, to any of the sends of the current token.
  /// @param seq From the answer's CoAP token.
  /// @return The board that answered, or empty for a stale answer.
  std::string Answered(std::uint32_t seq) {
    const std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [endpoint, sent] : sent_) {
      if (seq >= sent.first && seq <= sent.last) {
        sent.answered = true;
        return endpoint;
      }
    }
    return {};
  }

 private:
  struct Sent {
    std::string token;
    std::string location;
    std::chrono::steady_clock::time_point at{};
    std::uint32_t first{0};  // Sequence numbers used for this token.
    std::uint32_t last{0};
    bool answered{false};
  };

  std::mutex mutex_;
  std::map<std::string, Sent> sent_;  // By endpoint.
  std::uint32_t seq_{0};
};

}  // namespace server::lwm2m::relay_command

#endif  // MODULES_SERVER_LWM2M_INC_RELAY_COMMAND_H_
