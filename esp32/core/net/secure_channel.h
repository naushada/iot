/// @file
/// @brief The secure datagram session that the LwM2M state machine runs over,
/// so that tests can replace DTLS with an in-memory peer.
#ifndef ESP32_CORE_NET_SECURE_CHANNEL_H_
#define ESP32_CORE_NET_SECURE_CHANNEL_H_

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace iot {

/// @brief A DTLS-PSK client session.
class SecureChannel {
 public:
  virtual ~SecureChannel() = default;

  /// @brief Closes any session, then handshakes with a server.
  /// @param host Server host name or address.
  /// @param port Server UDP port.
  /// @param identity PSK identity.
  /// @param key PSK as raw bytes.
  /// @return True once the handshake has completed.
  virtual bool Connect(const std::string& host, std::uint16_t port,
                       const std::string& identity, const std::string& key) = 0;

  /// @brief Sends one datagram.
  /// @param datagram Bytes to send.
  /// @return True if all of it was sent.
  virtual bool Send(const std::string& datagram) = 0;

  /// @brief Waits for one datagram. A dead session closes itself.
  /// @param timeout Longest time to wait.
  /// @return The datagram, or nullopt if none arrived.
  virtual std::optional<std::string> Receive(
      std::chrono::milliseconds timeout) = 0;

  /// @brief Reports whether a session is established.
  /// @return True while the session is usable.
  virtual bool IsOpen() const = 0;

  /// @brief Ends the session. Safe to call when already closed.
  virtual void Close() = 0;
};

}  // namespace iot

#endif  // ESP32_CORE_NET_SECURE_CHANNEL_H_
