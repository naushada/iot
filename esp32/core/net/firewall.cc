#include "firewall.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

namespace iot {
namespace {

std::string Which(std::size_t index) {
  return "rule " + std::to_string(index + 1) + ": ";
}

// Reads a port 1..65535 from an optional field. Returns false if present but
// not valid.
bool ReadPort(const nlohmann::json& rule, const char* name,
              std::optional<std::uint16_t>* out) {
  const auto found = rule.find(name);
  if (found == rule.end()) return true;
  if (!found->is_number_integer()) return false;
  const std::int64_t value = found->get<std::int64_t>();
  if (value < 1 || value > 65535) return false;
  *out = static_cast<std::uint16_t>(value);
  return true;
}

bool IsIpv4(const std::string& text) {
  int parts = 0;
  std::size_t pos = 0;
  while (pos <= text.size()) {
    const std::size_t end = std::min(text.find('.', pos), text.size());
    if (end == pos || end - pos > 3) return false;
    int value = 0;
    for (std::size_t i = pos; i < end; ++i) {
      if (text[i] < '0' || text[i] > '9') return false;
      value = value * 10 + (text[i] - '0');
    }
    if (value > 255) return false;
    ++parts;
    pos = end + 1;
    if (end == text.size()) break;
  }
  return parts == 4;
}

bool IsProtected(const std::vector<ProtectedPort>& ports, Proto proto,
                 const std::optional<std::uint16_t>& port) {
  return port &&
         std::any_of(ports.begin(), ports.end(), [&](const ProtectedPort& p) {
           return p.proto == proto && p.port == *port;
         });
}

// Fills one rule; returns an error text, or empty.
std::string ParseOne(const nlohmann::json& json,
                     const std::vector<ProtectedPort>& protected_ports,
                     Rule* rule) {
  if (!json.is_object()) return "not an object";
  const std::string action = json.value("action", std::string());
  if (action == "accept") {
    rule->action = Action::kAccept;
  } else if (action == "drop") {
    rule->action = Action::kDrop;
  } else if (action == "forward") {
    rule->action = Action::kForward;
  } else {
    return "action must be accept, drop or forward";
  }
  const std::string proto = json.value("proto", std::string());
  if (proto == "tcp") {
    rule->proto = Proto::kTcp;
  } else if (proto == "udp") {
    rule->proto = Proto::kUdp;
  } else {
    return "proto must be tcp or udp";
  }
  if (!ReadPort(json, "dport", &rule->dport)) return "dport must be 1-65535";
  if (!ReadPort(json, "sport", &rule->sport)) return "sport must be 1-65535";

  const bool cuts = IsProtected(protected_ports, rule->proto, rule->dport) ||
                    IsProtected(protected_ports, rule->proto, rule->sport);
  if (rule->action == Action::kDrop) {
    if (!rule->dport && !rule->sport) {
      return "a drop rule needs a port; without one it cuts every " + proto +
             " flow";
    }
    if (cuts) return "port is needed for management or the cloud link";
  }
  if (rule->action == Action::kForward) {
    if (!rule->dport) return "forward needs dport";
    if (IsProtected(protected_ports, rule->proto, rule->dport)) {
      return "port is needed for management or the cloud link";
    }
    rule->to_ip = json.value("to_ip", std::string());
    if (!IsIpv4(rule->to_ip)) return "forward needs a valid to_ip";
    std::optional<std::uint16_t> to_port;
    if (!ReadPort(json, "to_port", &to_port)) return "to_port must be 1-65535";
    rule->to_port = to_port.value_or(*rule->dport);
  }
  return "";
}

}  // namespace

ParseResult ParseRules(const std::string& text,
                       const std::vector<ProtectedPort>& protected_ports) {
  ParseResult result;
  const auto json = nlohmann::json::parse(text, nullptr, false);
  if (!json.is_array()) {
    result.error = "rules must be a JSON array";
    return result;
  }
  if (json.size() > kMaxRules) {
    result.error = "at most " + std::to_string(kMaxRules) + " rules";
    return result;
  }
  for (std::size_t i = 0; i < json.size(); ++i) {
    Rule rule;
    const std::string error = ParseOne(json[i], protected_ports, &rule);
    if (!error.empty()) {
      result.rules.clear();
      result.error = Which(i) + error;
      return result;
    }
    if (rule.action == Action::kForward) {
      for (const Rule& earlier : result.rules) {
        if (earlier.action == Action::kForward && earlier.proto == rule.proto &&
            earlier.dport == rule.dport) {
          result.rules.clear();
          result.error = Which(i) + "dport is already forwarded";
          return result;
        }
      }
    }
    result.rules.push_back(rule);
  }
  return result;
}

Verdict Evaluate(const std::vector<Rule>& rules, const Packet& packet) {
  for (const Rule& rule : rules) {
    if (rule.action == Action::kForward || rule.proto != packet.proto) continue;
    if (rule.dport && *rule.dport != packet.dst_port) continue;
    if (rule.sport && *rule.sport != packet.src_port) continue;
    return rule.action == Action::kDrop ? Verdict::kDrop : Verdict::kAccept;
  }
  return Verdict::kAccept;
}

std::vector<Rule> PortMaps(const std::vector<Rule>& rules) {
  std::vector<Rule> maps;
  std::copy_if(
      rules.begin(), rules.end(), std::back_inserter(maps),
      [](const Rule& rule) { return rule.action == Action::kForward; });
  return maps;
}

}  // namespace iot
