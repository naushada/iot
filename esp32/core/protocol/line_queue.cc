#include "line_queue.h"

#include <chrono>
#include <cstddef>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

#include "line.h"

namespace iot::line {
namespace {

// Bytes of requests and replies held at most: a few of the largest messages.
constexpr std::size_t kMaxKept = std::size_t{64} * 1024;

}  // namespace

void Queue::Push(const std::string& line) {
  std::string rest = line;
  const std::string tag = TakeWord(&rest);
  const std::string word = TakeWord(&rest);
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    building_.bytes += line.size();
    building_.lines.push_back(line);
    if (word == "PART") return;
    Message message = std::move(building_);
    building_ = Message{};
    if (tag == "*" && word == "EVENT") message.path = TakeWord(&rest);
    Add(std::move(message));
  }
  ready_.notify_one();
}

// Called with the lock held.
void Queue::Add(Message message) {
  if (!message.path.empty()) {
    // The newer value takes the waiting one's place, but never moves past a
    // request or a reply: each still follows the values it followed.
    for (auto it = waiting_.rbegin();
         it != waiting_.rend() && !it->path.empty(); ++it) {
      if (it->path == message.path) {
        *it = std::move(message);
        return;
      }
    }
    waiting_.push_back(std::move(message));
    return;
  }
  kept_bytes_ += message.bytes;
  waiting_.push_back(std::move(message));
  for (auto it = waiting_.begin(); kept_bytes_ > kMaxKept;) {
    if (&*it == &waiting_.back()) break;  // The newest is always kept.
    if (it->path.empty()) {
      kept_bytes_ -= it->bytes;
      ++dropped_;
      it = waiting_.erase(it);
    } else {
      ++it;
    }
  }
}

std::optional<std::string> Queue::Pop(std::chrono::milliseconds timeout) {
  std::unique_lock<std::mutex> lock(mutex_);
  if (!ready_.wait_for(lock, timeout, [this] {
        return !going_.empty() || !waiting_.empty();
      })) {
    return std::nullopt;
  }
  if (going_.empty()) {
    Message& next = waiting_.front();
    if (next.path.empty()) kept_bytes_ -= next.bytes;
    going_ = std::move(next.lines);
    waiting_.pop_front();
  }
  std::string line = std::move(going_.front());
  going_.pop_front();
  return line;
}

std::size_t Queue::Dropped() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return dropped_;
}

}  // namespace iot::line
