/// @file
/// @brief Where /dev/<ep>/ goes: over the VPN tunnel, or to iot-relayd for a
/// board that has none (esp32/docs/21-remote-ui-relay-spec.md). No sockets, so
/// it is tested on its own.
#ifndef MODULES_HTTP_SERVER_INC_RELAY_ROUTE_H_
#define MODULES_HTTP_SERVER_INC_RELAY_ROUTE_H_

#include <string>

#include <nlohmann/json.hpp>

#include "vpn_gate.hpp"

namespace http_server::relay {

/// The serials with the relay switched off. It is on for every other device.
inline constexpr const char* kDisabledKey = "cloud.relay.disabled.endpoints";
/// Holds live relay tokens, so the web API never serves or accepts it.
inline constexpr const char* kWantedKey = "cloud.relay.wanted";
/// iot-relayd's proxy port, on loopback in the shared network namespace.
inline constexpr int kProxyPort = 8082;
/// The path under /dev/<ep>/ that stops waiting for a board.
inline constexpr const char* kCancelPath = "/__relay/cancel";

/// @brief How to reach one device's UI.
struct Route {
  enum class Kind {
    kUnknown,      ///< No such device for this caller.
    kUnreachable,  ///< No tunnel, and the relay is off.
    kTunnel,       ///< Connect to tunnel_ip.
    kRelay,        ///< Connect to iot-relayd.
  };
  Kind kind{Kind::kUnknown};  ///< What to do.
  std::string tunnel_ip;      ///< Set for kTunnel.
};

/// @brief Reports whether a device may be reached through the relay.
/// @param disabled_json The value of cloud.relay.disabled.endpoints. A damaged
/// value turns the relay off, never on.
/// @param endpoint The device.
/// @return True unless the device is listed.
inline bool Allowed(const std::string& disabled_json,
                    const std::string& endpoint) {
  return nlohmann::json::parse(disabled_json, nullptr, false).is_array() &&
         !server::lwm2m::vpn_gate::enabled(disabled_json, endpoint);
}

/// @brief Chooses the route. A tunnel, when up, wins over the relay.
/// @param endpoints_json cloud.endpoints, already scoped to the caller's tenant.
/// @param disabled_json The value of cloud.relay.disabled.endpoints.
/// @param endpoint The device asked for.
/// @return The route.
inline Route Choose(const std::string& endpoints_json,
                    const std::string& disabled_json,
                    const std::string& endpoint) {
  const auto rows = nlohmann::json::parse(endpoints_json, nullptr, false);
  if (!rows.is_array()) return {};
  for (const auto& row : rows) {
    if (!row.is_object()) continue;
    const auto name = row.find("endpoint");
    if (name == row.end() || *name != endpoint) continue;
    const auto ip = row.find("dev_tun_ip");
    if (ip != row.end() && ip->is_string() && *ip != "") {
      return {Route::Kind::kTunnel, ip->get<std::string>()};
    }
    if (Allowed(disabled_json, endpoint)) {
      return {Route::Kind::kRelay, {}};
    }
    return {Route::Kind::kUnreachable, {}};
  }
  return {};
}

/// @brief Recognises the headers only the proxy may set.
/// @param name A header name in lower case.
/// @return True for x-relay-*.
inline bool IsRelayHeader(const std::string& name) {
  return name.rfind("x-relay-", 0) == 0;
}

/// @brief Makes a path safe inside a quoted attribute; it comes from the
/// request.
/// @param text The path.
/// @return The escaped text.
inline std::string Escaped(const std::string& text) {
  std::string out;
  for (const char c : text) {
    if (c == '&') {
      out += "&amp;";
    } else if (c == '"') {
      out += "&quot;";
    } else if (c == '<') {
      out += "&lt;";
    } else {
      out += c;
    }
  }
  return out;
}

/// @brief The page shown while the board has not connected yet.
/// @param prefix The device's path, "/dev/<ep>/", still URL-encoded.
/// @return HTML. The response should also carry "Refresh: 2".
inline std::string WaitingPage(const std::string& prefix) {
  std::string action = Escaped(prefix);
  action += kCancelPath + 1;  // The prefix ends in a slash.
  return "<!doctype html><meta charset=\"utf-8\">"
         "<title>Waiting for device</title>"
         "<p>Waiting for the device to connect. This page reloads by itself; "
         "an offline device connects when it next registers.</p>"
         "<form method=\"post\" action=\"" +
         action + "\"><button>Cancel</button></form>";
}

/// @brief The page shown after Cancel. It stays in the tab Launch UI opened,
/// which a script cannot reliably close.
/// @param prefix The device's path, as for WaitingPage().
/// @return HTML.
inline std::string CancelledPage(const std::string& prefix) {
  return "<!doctype html><meta charset=\"utf-8\">"
         "<title>Cancelled</title>"
         "<p>Cancelled. You can close this tab.</p>"
         "<p><a href=\"" +
         Escaped(prefix) + "\">Try again</a></p>";
}

}  // namespace http_server::relay

#endif  // MODULES_HTTP_SERVER_INC_RELAY_ROUTE_H_
