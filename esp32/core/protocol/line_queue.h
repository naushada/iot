/// @file
/// @brief The line channel between the web task and the core task on the
/// ESP32: the queues that stand in for the Linux emulation's pipes (docs/02).
#ifndef ESP32_CORE_PROTOCOL_LINE_QUEUE_H_
#define ESP32_CORE_PROTOCOL_LINE_QUEUE_H_

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <list>
#include <mutex>
#include <optional>
#include <string>

namespace iot::line {

/// @brief A thread-safe queue of protocol messages, one per direction, fed and
/// read a line at a time. A message is a line with the PART lines before it.
///
/// A slow reader loses no value: a newer event for a path takes the place of
/// the one still waiting, unless a request or reply lies between them, so
/// events are bounded by the number of keys. Only
/// requests and replies past 64 KB are dropped, the oldest first and whole.
/// Each queue has one writing thread.
class Queue {
 public:
  /// @brief Adds a line. The reader sees it once its message is complete.
  /// @param line One protocol line, without the newline.
  void Push(const std::string& line);

  /// @brief Waits for a line.
  /// @param timeout Longest time to wait; zero for none.
  /// @return The next line, or nullopt on timeout.
  std::optional<std::string> Pop(std::chrono::milliseconds timeout);

  /// @brief Counts requests and replies dropped.
  /// @return A number that only grows.
  std::size_t Dropped() const;

 private:
  struct Message {
    std::string path;  // An event's path; empty for a request or a reply.
    std::deque<std::string> lines;
    std::size_t bytes{0};
  };

  void Add(Message message);

  mutable std::mutex mutex_;
  std::condition_variable ready_;
  Message building_;               // Parts waiting for their final line.
  std::list<Message> waiting_;     // Whole messages, oldest first.
  std::deque<std::string> going_;  // Rest of the message being read.
  std::size_t kept_bytes_{0};      // Waiting requests and replies.
  std::size_t dropped_{0};
};

}  // namespace iot::line

#endif  // ESP32_CORE_PROTOCOL_LINE_QUEUE_H_
