#include "relay/sessions.h"

#include <string>
#include <vector>

namespace iot::relay {

void Sessions::Opened(const std::string& endpoint, TimePoint now) {
  last_used_[endpoint] = now;
}

void Sessions::Used(const std::string& endpoint, TimePoint now) {
  const auto found = last_used_.find(endpoint);
  if (found != last_used_.end()) found->second = now;
}

void Sessions::Closed(const std::string& endpoint) {
  last_used_.erase(endpoint);
}

bool Sessions::IsOpen(const std::string& endpoint) const {
  return last_used_.count(endpoint) != 0;
}

std::vector<std::string> Sessions::Idle(TimePoint now) const {
  std::vector<std::string> out;
  for (const auto& [endpoint, used] : last_used_) {
    if (now - used >= kIdleLimit) out.push_back(endpoint);
  }
  return out;
}

}  // namespace iot::relay
