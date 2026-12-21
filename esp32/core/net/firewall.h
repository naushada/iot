/// @file
/// @brief Packet filter rules: parsing the net.custom.rules list and deciding
/// a verdict for one packet (docs/11-routing-nat-services.md). Pure logic, no
/// sockets, so it is tested on the host and called from the lwIP input hook on
/// the board.
#ifndef ESP32_CORE_NET_FIREWALL_H_
#define ESP32_CORE_NET_FIREWALL_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace iot {

/// Transport protocols a rule can name.
enum class Proto { kTcp, kUdp };

/// What a rule does.
enum class Action { kAccept, kDrop, kForward };

/// What the filter decides for a packet.
enum class Verdict { kAccept, kDrop };

/// @brief One rule, as in the JSON list.
struct Rule {
  Action action{Action::kAccept};      ///< accept, drop or forward.
  Proto proto{Proto::kTcp};            ///< Protocol to match.
  std::optional<std::uint16_t> dport;  ///< Destination port, if named.
  std::optional<std::uint16_t> sport;  ///< Source port, if named.
  std::string to_ip;                   ///< Forward target, dotted quad.
  std::uint16_t to_port{0};            ///< Forward target port.
};

/// @brief The part of a received packet the filter looks at.
struct Packet {
  Proto proto{Proto::kTcp};   ///< Transport protocol.
  std::uint16_t src_port{0};  ///< Source port.
  std::uint16_t dst_port{0};  ///< Destination port.
};

/// @brief A port the filter must never cut: the web server and the LwM2M link.
struct ProtectedPort {
  Proto proto{Proto::kTcp};  ///< Protocol of the flow.
  std::uint16_t port{0};     ///< Its fixed port on the device or the server.
};

/// The most rules a list may hold.
constexpr std::size_t kMaxRules = 32;

/// @brief Outcome of parsing.
struct ParseResult {
  std::vector<Rule> rules;  ///< The rules, in list order; empty on error.
  std::string error;        ///< Empty on success; else why, naming the rule.

  /// @brief Tells success from failure.
  /// @return True if the list is usable.
  bool Ok() const { return error.empty(); }
};

/// @brief Parses and validates a rule list.
///
/// A drop rule is refused if it names a protected port or names no port at all
/// (it would cut every flow of that protocol). A forward rule is refused if its
/// destination port is protected.
/// @param text JSON array, as stored in net.custom.rules.
/// @param protected_ports Flows that must stay reachable.
/// @return The rules, or an error.
ParseResult ParseRules(const std::string& text,
                       const std::vector<ProtectedPort>& protected_ports);

/// @brief Decides what to do with a packet. First matching accept or drop rule
/// wins; forward rules are not filter rules and are skipped. No match accepts.
/// @param rules A parsed list.
/// @param packet The packet.
/// @return The verdict.
Verdict Evaluate(const std::vector<Rule>& rules, const Packet& packet);

/// @brief Picks the forward rules, which become lwIP port maps.
/// @param rules A parsed list.
/// @return The forward rules, in order.
std::vector<Rule> PortMaps(const std::vector<Rule>& rules);

}  // namespace iot

#endif  // ESP32_CORE_NET_FIREWALL_H_
