/// @file
/// @brief The board's side of the remote UI relay (docs/21): whether it may
/// connect, what the cloud asked for, and how that is going. The connection
/// itself is made by a connector that the platform supplies.
#ifndef ESP32_CORE_LWM2M_RELAY_H_
#define ESP32_CORE_LWM2M_RELAY_H_

#include <functional>
#include <mutex>
#include <string>

namespace iot {

/// @brief One connection the cloud asked for.
struct RelayTarget {
  std::string host;      ///< From the device-management URI, never the command.
  std::string endpoint;  ///< This board's LwM2M endpoint name.
  std::string token;     ///< Good for one connection.
};

/// @brief Shared by the LwM2M client, the settings and the connector, each on
/// its own thread.
class Relay {
 public:
  /// Starts a connection, without blocking, and reports on it with Report().
  using Connector = std::function<void(const RelayTarget&)>;
  /// How a connection is going.
  enum class Link { kIdle, kConnecting, kOpen, kFailed };

  /// @brief Supplies the platform's connector. Without one the relay is off.
  /// @param connector Called from Open().
  void SetConnector(Connector connector);

  /// @brief Applies the settings.
  /// @param enabled iot.relay.enable.
  /// @param default_password True while the admin password is the built-in one.
  void Configure(bool enabled, bool default_password);

  /// @brief Reports whether the board may connect. A connector closes its
  /// connection when this turns false.
  /// @return True if switched on, with a changed password and a connector.
  bool Allowed() const;

  /// @brief The cloud's Execute of /33001/0/0. A repeat of the command already
  /// being acted on is accepted and ignored.
  /// @param target Where to connect and with which token.
  /// @return False if not allowed or the target is unusable.
  bool Open(const RelayTarget& target);

  /// @brief The connector's news.
  /// @param token The token of the connection reported on; news of one that
  /// has been replaced is ignored.
  /// @param link How it is going.
  void Report(const std::string& token, Link link);

  /// @brief Resource /33001/0/1.
  /// @return "off", "idle", "connecting", "open" or "failed".
  std::string State() const;

 private:
  bool AllowedLocked() const;

  mutable std::mutex mutex_;
  Connector connector_;
  bool enabled_{false};
  bool default_password_{true};
  Link link_{Link::kIdle};
  std::string token_;  // Of the newest command.
};

}  // namespace iot

#endif  // ESP32_CORE_LWM2M_RELAY_H_
