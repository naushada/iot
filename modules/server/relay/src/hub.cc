#include "relay/hub.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "relay/frame.h"

namespace iot::relay {
namespace {

// The names serials and LwM2M endpoints are made of.
bool ValidName(const std::string& name) {
  return !name.empty() && name.size() <= 64 &&
         name.find_first_not_of(
             "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
             "0123456789._:-") == std::string::npos;
}

const char* const kWaitingPage =
    "<!doctype html><meta charset=\"utf-8\"><title>Waiting for device</title>"
    "<p>Waiting for the device to connect. This page reloads by itself.</p>";

}  // namespace

Hub::Hub(HubIo* io, Wanted::TokenSource tokens)
    : io_(io), wanted_(std::move(tokens)) {}

void Hub::Load(const std::string& wanted_json, Now now) {
  wanted_.Load(wanted_json, now.wall);
  io_->Store(wanted_.ToJson());
}

std::size_t Hub::PendingFor(const std::string& endpoint) const {
  std::size_t count = 0;
  for (const auto& [id, pending] : pending_) {
    if (pending.endpoint == endpoint) ++count;
  }
  return count;
}

void Hub::Browser(std::uint64_t browser, const Request& request, Now now) {
  const std::string endpoint = request.Header("x-relay-endpoint");
  if (!ValidName(endpoint)) {
    io_->Answer(browser, Reply("400 Bad Request", "no endpoint"));
    return;
  }
  if (request.Header("x-relay-action") == "cancel") {
    if (wanted_.Cancel(endpoint)) io_->Store(wanted_.ToJson());
    io_->Answer(browser, Reply("200 OK", "cancelled"));
    return;
  }
  if (!sessions_.IsOpen(endpoint)) {
    if (!wanted_.Request(endpoint, now.wall)) {
      io_->Answer(browser, Reply("500 Internal Server Error", "no token"));
      return;
    }
    io_->Store(wanted_.ToJson());
    io_->Answer(browser, Reply("503 Service Unavailable", kWaitingPage,
                               "Refresh: 2\r\nX-Relay-State: waiting\r\n"));
    return;
  }
  sessions_.Used(endpoint, now.mono);
  if (PendingFor(endpoint) >= kMaxPending) {
    io_->Answer(browser, Reply("503 Service Unavailable", "device is busy"));
    return;
  }
  const std::string http = Forwarded(request);
  if (http.size() > kMaxRequest) {
    io_->Answer(browser, Reply("413 Content Too Large", "too large"));
    return;
  }
  const std::uint32_t id = ++next_id_;
  pending_[id] =
      Pending{browser, endpoint, now.mono + answer_, now.mono + cap_};
  io_->ToBoard(endpoint, EncodeFrame({id, http}));
}

void Hub::BrowserGone(std::uint64_t browser) {
  for (auto it = pending_.begin(); it != pending_.end(); ++it) {
    if (it->second.browser == browser) {
      pending_.erase(it);
      return;
    }
  }
}

// Forgets a board's connection and fails what it had not answered.
void Hub::Drop(const std::string& endpoint) {
  sessions_.Closed(endpoint);
  for (auto it = pending_.begin(); it != pending_.end();) {
    if (it->second.endpoint == endpoint) {
      io_->Answer(it->second.browser,
                  Reply("502 Bad Gateway", "device disconnected"));
      it = pending_.erase(it);
    } else {
      ++it;
    }
  }
}

bool Hub::BoardConnect(const std::string& endpoint, const std::string& token,
                       Now now) {
  if (!wanted_.Redeem(endpoint, token, now.wall)) return false;
  io_->Store(wanted_.ToJson());
  if (sessions_.IsOpen(endpoint)) {
    Drop(endpoint);
    io_->CloseBoard(endpoint);
  }
  sessions_.Opened(endpoint, now.mono);
  return true;
}

bool Hub::BoardMessage(const std::string& endpoint,
                       const std::string& message) {
  const auto frame = DecodeFrame(message, kMaxResponse);
  if (!frame) return false;
  const auto found = pending_.find(frame->id);
  // Late, cancelled, or another board's request: ignored.
  if (found == pending_.end() || found->second.endpoint != endpoint) {
    return true;
  }
  io_->Answer(found->second.browser, frame->http);
  pending_.erase(found);
  return true;
}

void Hub::BoardReceiving(const std::string& endpoint, Now now) {
  for (auto& [id, pending] : pending_) {
    if (pending.endpoint != endpoint) continue;
    pending.deadline = std::min(now.mono + answer_, pending.cap);
    sessions_.Used(endpoint, now.mono);  // A long reply is not an idle board.
  }
}

void Hub::BoardClosed(const std::string& endpoint) { Drop(endpoint); }

void Hub::Tick(Now now) {
  if (wanted_.Expire(now.wall)) io_->Store(wanted_.ToJson());
  for (const auto& endpoint : sessions_.Idle(now.mono)) {
    Drop(endpoint);
    io_->CloseBoard(endpoint);
  }
  for (auto it = pending_.begin(); it != pending_.end();) {
    if (now.mono >= it->second.deadline) {
      io_->Answer(it->second.browser,
                  Reply("504 Gateway Timeout", "device did not answer"));
      it = pending_.erase(it);
    } else {
      ++it;
    }
  }
}

}  // namespace iot::relay
