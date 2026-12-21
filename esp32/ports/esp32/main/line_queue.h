/// @file
/// @brief The line channel between the web task and the core task: the queues
/// that stand in for the Linux emulation's pipes (docs/01).
#ifndef ESP32_PORTS_ESP32_MAIN_LINE_QUEUE_H_
#define ESP32_PORTS_ESP32_MAIN_LINE_QUEUE_H_

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <string>

namespace iot::esp32_port {

/// @brief A thread-safe queue of protocol lines, one per direction.
class LineQueue {
 public:
  /// @brief Adds a line. Drops the oldest lines past 24 KB, so a stalled
  /// reader cannot use up the heap.
  /// @param line One protocol line, without the newline.
  void Push(const std::string& line);

  /// @brief Waits for a line.
  /// @param timeout Longest time to wait; zero for none.
  /// @return The oldest line, or nullopt on timeout.
  std::optional<std::string> Pop(std::chrono::milliseconds timeout);

 private:
  std::mutex mutex_;
  std::condition_variable ready_;
  std::deque<std::string> lines_;
  std::size_t bytes_{0};
};

}  // namespace iot::esp32_port

#endif  // ESP32_PORTS_ESP32_MAIN_LINE_QUEUE_H_
