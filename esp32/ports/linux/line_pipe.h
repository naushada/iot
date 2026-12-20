/// @file
/// @brief Newline-framed reads and writes on a pipe file descriptor.
#ifndef ESP32_PORTS_LINUX_LINE_PIPE_H_
#define ESP32_PORTS_LINUX_LINE_PIPE_H_

#include <chrono>
#include <optional>
#include <string>

namespace iot::linux_port {

/// @brief Buffers one direction of the line channel.
class LineReader {
 public:
  /// @brief Wraps a readable descriptor, not owned.
  /// @param fd The descriptor.
  explicit LineReader(int fd) : fd_(fd) {}

  /// @brief Returns the next complete line.
  /// @param timeout Longest time to wait.
  /// @return The line without newline, or nullopt.
  std::optional<std::string> Next(std::chrono::milliseconds timeout);

  /// @brief Reports end of stream.
  /// @return True once the other end has closed.
  bool closed() const { return closed_; }

 private:
  int fd_;
  bool closed_{false};
  std::string buffer_;
};

/// @brief Writes a line and its newline, retrying partial writes.
/// @param fd Writable descriptor.
/// @param text The line.
void WriteLine(int fd, const std::string& text);

}  // namespace iot::linux_port

#endif  // ESP32_PORTS_LINUX_LINE_PIPE_H_
