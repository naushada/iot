#include "relay_client.h"

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

#include "log.h"
#include "websocket_client.h"

namespace iot::posix_port {
namespace {

using Clock = std::chrono::steady_clock;

constexpr const char* kPath = "/relay/v1";
constexpr std::size_t kIdSize = 4;
// The id and a request: the 32 KB upload limit plus headers.
constexpr std::size_t kMaxMessage = std::size_t{40} * 1024 + kIdSize;
constexpr std::size_t kMaxHead = std::size_t{4} * 1024;
constexpr std::chrono::milliseconds kIdle{20};

std::string Frame(const RelayBridge::Response& response) {
  std::string message;
  message.reserve(kIdSize + response.http.size());
  for (int shift = 24; shift >= 0; shift -= 8) {
    message += static_cast<char>((response.id >> shift) & 0xFF);
  }
  return ws::Encode(ws::Opcode::kBinary, message + response.http);
}

}  // namespace

RelayClient::RelayClient(Relay* relay, RelayBridge* bridge, Dialer dialer,
                         Limits limits)
    : relay_(relay),
      bridge_(bridge),
      dialer_(std::move(dialer)),
      limits_(limits) {}

void RelayClient::Connect(const RelayTarget& target) {
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    next_ = target;
  }
  wake_.notify_one();
}

void RelayClient::Stop() {
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    stop_ = true;
  }
  wake_.notify_one();
}

bool RelayClient::Superseded() {
  const std::lock_guard<std::mutex> lock(mutex_);
  return stop_ || next_.has_value();
}

void RelayClient::Run() {
  while (!stop_) {
    RelayTarget target;
    {
      std::unique_lock<std::mutex> lock(mutex_);
      wake_.wait(lock, [this] { return stop_ || next_.has_value(); });
      if (stop_ || !next_) return;
      target = std::move(*next_);
      next_.reset();
    }
    Session(target);
  }
}

void RelayClient::Session(const RelayTarget& target) {
  if (!relay_->Allowed()) return;
  Log("relay: connecting to " + target.host);
  const std::unique_ptr<Stream> stream = dialer_(target.host);
  const Relay::Link end =
      stream ? Serve(stream.get(), target) : Relay::Link::kFailed;
  bridge_->SetOpen(false);
  relay_->Report(target.token, end);
  Log(end == Relay::Link::kFailed ? "relay: connection failed"
                                  : "relay: closed");
}

// Runs one connection; returns how it ended.
Relay::Link RelayClient::Serve(Stream* stream, const RelayTarget& target) {
  const std::string key = ws::NewKey();
  const std::string request =
      ws::UpgradeRequest(target.host, kPath, key,
                         {{"X-Relay-Endpoint", target.endpoint},
                          {"Authorization", "Bearer " + target.token}});
  if (request.empty() || !stream->Write(request.data(), request.size())) {
    return Relay::Link::kFailed;
  }

  std::array<char, 1024> chunk{};
  std::string input;
  const auto deadline = Clock::now() + limits_.handshake;
  std::size_t end = std::string::npos;
  while (end == std::string::npos) {
    if (Superseded()) return Relay::Link::kIdle;
    const int count = stream->Read(chunk.data(), chunk.size());
    if (count < 0 || input.size() > kMaxHead || Clock::now() > deadline) {
      return Relay::Link::kFailed;
    }
    if (count == 0) std::this_thread::sleep_for(kIdle);
    input.append(chunk.data(), static_cast<std::size_t>(count));
    end = input.find("\r\n\r\n");
  }
  if (!ws::Accepted(input.substr(0, end + 4), key)) return Relay::Link::kFailed;

  bridge_->SetOpen(true);
  relay_->Report(target.token, Relay::Link::kOpen);
  Log("relay: open");
  ws::Decoder decoder(kMaxMessage);
  decoder.Feed(input.substr(end + 4));
  auto heard = Clock::now();
  const auto send = [stream](const std::string& bytes) {
    return stream->Write(bytes.data(), bytes.size());
  };

  while (!Superseded() && relay_->Allowed()) {
    bool busy = false;
    while (const auto message = decoder.Next()) {
      busy = true;
      if (message->opcode == ws::Opcode::kClose) {
        send(ws::Encode(ws::Opcode::kClose, ""));
        return Relay::Link::kIdle;
      }
      if (message->opcode == ws::Opcode::kPing &&
          !send(ws::Encode(ws::Opcode::kPong, message->payload))) {
        return Relay::Link::kFailed;
      }
      if (message->opcode == ws::Opcode::kBinary &&
          message->payload.size() > kIdSize) {
        std::uint32_t id = 0;
        for (std::size_t i = 0; i < kIdSize; ++i) {
          id = (id << 8) | static_cast<std::uint8_t>(message->payload[i]);
        }
        bridge_->Add(id, message->payload.substr(kIdSize));
      }
    }
    if (decoder.Failed()) return Relay::Link::kFailed;
    while (const auto response = bridge_->Take()) {
      busy = true;
      if (!send(Frame(*response))) return Relay::Link::kFailed;
      // A large reply can take longer than the silence limit on a weak link,
      // and nothing is read meanwhile: that time is not the cloud's silence.
      heard = Clock::now();
    }
    const int count = stream->Read(chunk.data(), chunk.size());
    if (count < 0) return Relay::Link::kFailed;
    if (count > 0) {
      decoder.Feed({chunk.data(), static_cast<std::size_t>(count)});
      heard = Clock::now();
    } else if (Clock::now() - heard > limits_.silence) {
      return Relay::Link::kFailed;
    } else if (!busy) {
      std::this_thread::sleep_for(kIdle);
    }
  }
  send(ws::Encode(ws::Opcode::kClose, ""));
  return Relay::Link::kIdle;
}

}  // namespace iot::posix_port
