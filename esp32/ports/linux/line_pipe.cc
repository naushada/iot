#include "line_pipe.h"

#include <poll.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstddef>
#include <optional>
#include <string>

#include "line.h"

namespace iot::linux_port {

std::optional<std::string> LineReader::Next(std::chrono::milliseconds timeout) {
  for (;;) {
    const auto newline = buffer_.find('\n');
    if (newline != std::string::npos) {
      std::string text = buffer_.substr(0, newline);
      buffer_.erase(0, newline + 1);
      return text;
    }
    pollfd waiter{fd_, POLLIN, 0};
    if (closed_ || ::poll(&waiter, 1, static_cast<int>(timeout.count())) <= 0) {
      return std::nullopt;
    }
    char chunk[1024];
    const auto got = ::read(fd_, chunk, sizeof chunk);
    if (got <= 0) {
      closed_ = got == 0 || errno != EINTR;
      return std::nullopt;
    }
    buffer_.append(chunk, static_cast<std::size_t>(got));
    // A peer that never sends a newline must not grow the buffer for ever.
    if (buffer_.size() > line::kMaxBody * 2 &&
        buffer_.find('\n') == std::string::npos) {
      buffer_.clear();
    }
  }
}

void WriteLine(int fd, const std::string& text) {
  const std::string out = text + '\n';
  std::size_t done = 0;
  while (done < out.size()) {
    const auto sent = ::write(fd, out.data() + done, out.size() - done);
    if (sent < 0 && errno == EINTR) continue;
    if (sent <= 0) return;
    done += static_cast<std::size_t>(sent);
  }
}

}  // namespace iot::linux_port
