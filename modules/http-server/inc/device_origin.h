/// @file
/// @brief Gives each device's web UI its own origin: host names, the one-time
/// login handoff from the console and the sessions it opens
/// (apps/docs/tdd-device-ui-origin-isolation.md). No sockets and no data store,
/// so it is tested on its own.
#ifndef MODULES_HTTP_SERVER_INC_DEVICE_ORIGIN_H_
#define MODULES_HTTP_SERVER_INC_DEVICE_ORIGIN_H_

#include <chrono>
#include <map>
#include <mutex>
#include <optional>
#include <string>

namespace http_server::origin {

/// The domain the device hosts are under. Empty: devices have no hosts.
inline constexpr const char* kDomainKey = "cloud.proxy.ui.domain";
/// Accepts serving device UIs on the console's own origin when there is no
/// domain.
inline constexpr const char* kSharedKey = "cloud.proxy.ui.shared.origin";
/// The device host's session cookie.
inline constexpr const char* kSessionCookie = "__Host-iot-dev-session";
/// The device host's path that exchanges a one-time code for a session.
inline constexpr const char* kSessionPath = "/__session";

/// @brief How device UIs are served. Read once at startup.
struct Config {
  std::string domain;      ///< See kDomainKey. Lower case.
  bool shared_allowed{false};  ///< See kSharedKey.
  bool tls{false};         ///< This server itself listens with TLS.

  /// @brief Reports whether devices get their own hosts.
  /// @return True when a domain is set.
  bool isolated() const { return !domain.empty(); }
};

/// @brief The name in a Host header: lower case, without port or final dot.
/// @param host The header value.
/// @return The name.
std::string HostName(const std::string& host);

/// @brief The port in a Host header.
/// @param host The header value.
/// @return ":<port>", or empty.
std::string HostPort(const std::string& host);

/// @brief Reports whether a request is for a device host, that is any name
/// under the domain. Such a name never serves the console.
/// @param host The Host header.
/// @param domain Config::domain.
/// @return True for a name under the domain.
bool IsDeviceHost(const std::string& host, const std::string& domain);

/// @brief The part of a device host before the domain.
/// @param host The Host header, for which IsDeviceHost() holds.
/// @param domain Config::domain.
/// @return The label.
std::string HostLabel(const std::string& host, const std::string& domain);

/// @brief A device's host label: "iot-" and the endpoint name, so an operator
/// can read it. Certificates are logged publicly, and so is this name.
/// A name a host label cannot hold as it is gets "--" and a hash, which a plain
/// name never contains, so no two devices share a label.
/// @param endpoint The device.
/// @return At most 63 characters of a-z, 0-9 and "-".
std::string Label(const std::string& endpoint);

/// @brief Reports whether a browser sent a request from another origin.
/// @param headers Request headers, names in lower case.
/// @return True when an Origin header names a host other than the request's.
/// A request without Origin does not come from another site's script.
bool ForeignOrigin(const std::map<std::string, std::string>& headers);

/// @brief What a device host's session may do.
struct Grant {
  std::string label;          ///< The host it is valid on.
  std::string endpoint;       ///< The only device it reaches.
  std::string tenant;         ///< The operator's tenant.
  std::string console_token;  ///< Ends when this console session does.
};

/// @brief One-time codes and the device sessions they open. Thread safe.
class Handoff {
 public:
  using TimePoint = std::chrono::steady_clock::time_point;
  /// How long a code may wait to be used.
  static constexpr std::chrono::seconds kCodeLife{30};
  /// The longest a device session lasts.
  static constexpr std::chrono::hours kSessionLife{8};

  /// @brief A redeemed code.
  struct Opened {
    std::string token;  ///< The new session's token.
    std::string path;   ///< Where the operator was going.
  };

  /// @brief Makes a one-time code.
  /// @param grant What the session will be.
  /// @param path The path asked for on the device; "/" if not a local path.
  /// @param now The time.
  /// @return The code.
  std::string Mint(Grant grant, const std::string& path, TimePoint now);

  /// @brief Uses up a code.
  /// @param code The code.
  /// @param label The host it was presented on.
  /// @param now The time.
  /// @return The session, or nothing for a wrong, used or old code.
  std::optional<Opened> Redeem(const std::string& code,
                               const std::string& label, TimePoint now);

  /// @brief Looks a session up.
  /// @param token The session cookie's value.
  /// @param label The host it was presented on.
  /// @param now The time.
  /// @return The grant, or nothing.
  std::optional<Grant> Find(const std::string& token, const std::string& label,
                            TimePoint now);

 private:
  struct Entry {
    Grant grant;
    std::string path;
    TimePoint expires;
  };

  void Sweep(TimePoint now);

  std::mutex mutex_;
  std::map<std::string, Entry> codes_;
  std::map<std::string, Entry> sessions_;
};

}  // namespace http_server::origin

#endif  // MODULES_HTTP_SERVER_INC_DEVICE_ORIGIN_H_
