#include "relay_bridge.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

namespace iot::posix_port {
namespace {

std::string Short(const char* status) {
  return std::string("HTTP/1.1 ") + status +
         "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
}

}  // namespace

// Gives the web server the request and collects what it writes.
class RelayBridge::Connection final : public Stream {
 public:
  Connection(RelayBridge* bridge, std::uint32_t session, std::uint32_t id,
             std::string request)
      : bridge_(bridge),
        session_(session),
        id_(id),
        request_(std::move(request)) {}

  Connection(const Connection&) = delete;
  Connection& operator=(const Connection&) = delete;

  ~Connection() override {
    if (response_.empty()) response_ = Short("400 Bad Request");
    bridge_->Done(session_, id_, std::move(response_));
  }

  int Read(char* out, std::size_t size) override {
    const std::size_t count = std::min(size, request_.size() - read_);
    request_.copy(out, count, read_);
    read_ += count;
    return static_cast<int>(count);
  }

  bool Write(const char* data, std::size_t size) override {
    if (too_large_ || size > kMaxResponse - response_.size()) {
      too_large_ = true;
      response_ = Short("500 Response Too Large");
      return false;
    }
    response_.append(data, size);
    return true;
  }

 private:
  RelayBridge* bridge_;
  std::uint32_t session_;
  std::uint32_t id_;
  std::string request_;
  std::size_t read_{0};
  std::string response_;
  bool too_large_{false};
};

void RelayBridge::SetOpen(bool open) {
  const std::lock_guard<std::mutex> lock(mutex_);
  open_ = open;
  ++session_;
  waiting_.clear();
  done_.clear();
}

bool RelayBridge::IsOpen() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return open_;
}

void RelayBridge::Add(std::uint32_t id, std::string http) {
  const std::lock_guard<std::mutex> lock(mutex_);
  if (!open_) return;
  if (waiting_.size() >= kMaxWaiting) {
    done_.push_back({id, Short("503 Busy")});
    return;
  }
  waiting_.push_back({id, std::move(http)});
}

std::optional<RelayBridge::Response> RelayBridge::Take() {
  const std::lock_guard<std::mutex> lock(mutex_);
  if (done_.empty()) return std::nullopt;
  Response out = std::move(done_.front());
  done_.pop_front();
  return out;
}

std::unique_ptr<Stream> RelayBridge::Next() {
  const std::lock_guard<std::mutex> lock(mutex_);
  if (waiting_.empty() || in_flight_ >= kMaxInFlight) return nullptr;
  Request request = std::move(waiting_.front());
  waiting_.pop_front();
  ++in_flight_;
  return std::make_unique<Connection>(this, session_, request.id,
                                      std::move(request.http));
}

void RelayBridge::Done(std::uint32_t session, std::uint32_t id,
                       std::string http) {
  const std::lock_guard<std::mutex> lock(mutex_);
  --in_flight_;
  if (open_ && session == session_) done_.push_back({id, std::move(http)});
}

}  // namespace iot::posix_port
