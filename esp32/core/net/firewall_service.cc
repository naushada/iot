#include "firewall_service.h"

#include <chrono>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "log.h"

namespace iot {
namespace {

constexpr const char* kKey = "net.custom.rules";

}  // namespace

FirewallService::FirewallService(ConfigService* config, DataStore* store,
                                 std::vector<ProtectedPort> protected_ports)
    : config_(config),
      store_(store),
      protected_ports_(std::move(protected_ports)) {
  config_->SetValidator(kKey, [this](const nlohmann::json& value) {
    return ParseRules(value.get<std::string>(), protected_ports_).error;
  });
}

void FirewallService::Protect(ProtectedPort port) {
  protected_ports_.push_back(port);
}

void FirewallService::Refresh(std::chrono::system_clock::time_point now) {
  const std::string text = config_->Value(kKey).get<std::string>();
  if (applied_text_ && *applied_text_ == text) return;
  applied_text_ = text;
  auto parsed = ParseRules(text, protected_ports_);
  if (!parsed.Ok()) {
    // The old rules stay in force.
    Log("firewall: " + parsed.error);
    store_->Set("net.state", "bad_custom_rules", parsed.error);
    return;
  }
  const std::size_t count = parsed.rules.size();
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    rules_ = std::move(parsed.rules);
  }
  ++applied_count_;
  Log("firewall: " + std::to_string(count) + " rules applied");
  store_->Set("net.rules.applied.count", applied_count_);
  store_->Set(
      "net.last.apply.unix",
      std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch())
          .count());
  store_->Set("net.state", "ready");
}

Verdict FirewallService::Filter(const Packet& packet) const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return Evaluate(rules_, packet);
}

std::vector<Rule> FirewallService::Forwards() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return PortMaps(rules_);
}

}  // namespace iot
