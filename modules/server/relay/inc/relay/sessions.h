/// @file
/// @brief Which connected boards are still being used, so idle connections can
/// be closed.
#ifndef MODULES_SERVER_RELAY_INC_RELAY_SESSIONS_H_
#define MODULES_SERVER_RELAY_INC_RELAY_SESSIONS_H_

#include <chrono>
#include <map>
#include <string>
#include <vector>

namespace iot::relay {

/// A connection with no browser request for this long is closed.
constexpr std::chrono::minutes kIdleLimit{5};

/// @brief Last use of each connected board. Not thread-safe.
class Sessions {
 public:
  /// Monotonic time: a clock change must not close connections.
  using TimePoint = std::chrono::steady_clock::time_point;

  /// @brief A board connected.
  /// @param endpoint The board.
  /// @param now Current time.
  void Opened(const std::string& endpoint, TimePoint now);

  /// @brief A browser request arrived for a board. Ignored if not connected.
  /// @param endpoint The board.
  /// @param now Current time.
  void Used(const std::string& endpoint, TimePoint now);

  /// @brief A board's connection ended.
  /// @param endpoint The board.
  void Closed(const std::string& endpoint);

  /// @brief Reports whether a board is connected.
  /// @param endpoint The board.
  /// @return True between Opened() and Closed().
  bool IsOpen(const std::string& endpoint) const;

  /// @brief Boards whose connections should now be closed.
  /// @param now Current time.
  /// @return Their names, in order.
  std::vector<std::string> Idle(TimePoint now) const;

 private:
  std::map<std::string, TimePoint> last_used_;
};

}  // namespace iot::relay

#endif  // MODULES_SERVER_RELAY_INC_RELAY_SESSIONS_H_
