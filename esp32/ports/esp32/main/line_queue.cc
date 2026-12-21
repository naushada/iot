#include "line_queue.h"

#include <chrono>
#include <cstddef>
#include <mutex>
#include <optional>
#include <string>

namespace iot::esp32_port {
namespace {

constexpr std::size_t kMaxLines = 64;

}  // namespace

void LineQueue::Push(const std::string& line) {
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    if (lines_.size() >= kMaxLines) lines_.pop_front();
    lines_.push_back(line);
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
  return line;
}

}  // namespace iot::esp32_port
