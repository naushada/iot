#include "line_queue.h"

#include <chrono>
#include <cstddef>
#include <mutex>
#include <optional>
#include <string>

namespace iot::esp32_port {
namespace {

// Bytes held at most. A full state read is a burst of about a hundred short
// lines (long values are cut into 64-byte parts), and the reader may not run
// until the burst is over, so a count of lines is the wrong limit.
constexpr std::size_t kMaxBytes = std::size_t{24} * 1024;

}  // namespace

void LineQueue::Push(const std::string& line) {
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    bytes_ += line.size();
    lines_.push_back(line);
    while (bytes_ > kMaxBytes && lines_.size() > 1) {
      bytes_ -= lines_.front().size();
      lines_.pop_front();
    }
  }
  ready_.notify_one();
}

std::optional<std::string> LineQueue::Pop(std::chrono::milliseconds timeout) {
  std::unique_lock<std::mutex> lock(mutex_);
  if (!ready_.wait_for(lock, timeout, [this] { return !lines_.empty(); })) {
    return std::nullopt;
  }
  std::string line = std::move(lines_.front());
  lines_.pop_front();
  bytes_ -= line.size();
  return line;
}

}  // namespace iot::esp32_port
