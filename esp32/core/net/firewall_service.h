/// @file
/// @brief Keeps the active rule set in step with the net.custom.rules key and
/// publishes net.state and the apply counters, as the Linux router does.
#ifndef ESP32_CORE_NET_FIREWALL_SERVICE_H_
#define ESP32_CORE_NET_FIREWALL_SERVICE_H_

#include <chrono>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "config_service.h"
#include "data_store.h"
#include "firewall.h"

namespace iot {

/// @brief Owns the active rules. Refresh() runs on the core's loop; Filter()
/// may run on any thread (the lwIP input hook on the board).
class FirewallService {
 public:
  /// @brief Registers the validator that refuses a bad list when it is saved.
  /// Construct before ConfigService::Load().
  /// @param config Receives the validator; must outlive this object.
  /// @param store Receives net.state and the counters; must outlive this.
  /// @param protected_ports Flows no drop or forward rule may touch.
  FirewallService(ConfigService* config, DataStore* store,
                  std::vector<ProtectedPort> protected_ports);

  /// @brief Adds a flow no rule may touch, for a port known only once the
  /// configuration is loaded. Call before the first Refresh().
  /// @param port The flow.
  void Protect(ProtectedPort port);

  /// @brief Applies the stored list if it changed since the last call.
  /// @param now Time to publish as the last apply.
  void Refresh(std::chrono::system_clock::time_point now);

  /// @brief Decides one received packet.
  /// @param packet The packet.
  /// @return The verdict under the active rules.
  Verdict Filter(const Packet& packet) const;

  /// @brief Lists the active forward rules.
  /// @return Forward rules, in order.
  std::vector<Rule> Forwards() const;

 private:
  ConfigService* config_;
  DataStore* store_;
  std::vector<ProtectedPort> protected_ports_;
  mutable std::mutex mutex_;
  std::vector<Rule> rules_;
  std::optional<std::string> applied_text_;
  std::int64_t applied_count_{0};
};

}  // namespace iot

#endif  // ESP32_CORE_NET_FIREWALL_SERVICE_H_
