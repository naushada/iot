#include "relay.h"

#include <cstddef>
#include <mutex>
#include <string>
#include <utility>

namespace iot {
namespace {

// The token goes into an HTTP header: hex only, so it cannot add another.
bool Usable(const std::string& token) {
  constexpr std::size_t kMaxToken = 128;
  return !token.empty() && token.size() <= kMaxToken &&
         token.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos;
}

}  // namespace

void Relay::SetConnector(Connector connector) {
  const std::lock_guard<std::mutex> lock(mutex_);
  connector_ = std::move(connector);
}

void Relay::Configure(bool enabled, bool default_password) {
  const std::lock_guard<std::mutex> lock(mutex_);
  enabled_ = enabled;
  default_password_ = default_password;
  if (!AllowedLocked()) {
    link_ = Link::kIdle;
    token_.clear();
  }
}

bool Relay::AllowedLocked() const {
  return enabled_ && !default_password_ && static_cast<bool>(connector_);
}

bool Relay::Allowed() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return AllowedLocked();
}

bool Relay::Open(const RelayTarget& target) {
  Connector connector;
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    if (!AllowedLocked() || target.host.empty() || !Usable(target.token)) {
      return false;
    }
    // After a failure the same token is still unused, so it is tried again.
    if (target.token == token_ &&
        (link_ == Link::kConnecting || link_ == Link::kOpen)) {
      return true;
    }
    token_ = target.token;
    link_ = Link::kConnecting;
    connector = connector_;
  }
  connector(target);  // Unlocked: it may report at once.
  return true;
}

void Relay::Report(const std::string& token, Link link) {
  const std::lock_guard<std::mutex> lock(mutex_);
  if (token == token_) link_ = link;
}

std::string Relay::State() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  if (!AllowedLocked()) return "off";
  switch (link_) {
    case Link::kConnecting:
      return "connecting";
    case Link::kOpen:
      return "open";
    case Link::kFailed:
      return "failed";
    case Link::kIdle:
      break;
  }
  return "idle";
}

}  // namespace iot
