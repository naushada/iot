/// @file
/// @brief SecureChannel on mbedTLS: DTLS 1.2 with
/// TLS_PSK_WITH_AES_128_CCM_8, the cipher the cloud servers require.
#ifndef ESP32_CORE_NET_MBEDTLS_CHANNEL_H_
#define ESP32_CORE_NET_MBEDTLS_CHANNEL_H_

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "datagram_socket.h"
#include "secure_channel.h"

namespace iot {

/// @brief DTLS client session over a DatagramSocket.
class MbedtlsChannel final : public SecureChannel {
 public:
  /// @brief Seeds the random generator; no network traffic yet.
  /// @param socket Transport, owned by the channel.
  explicit MbedtlsChannel(std::unique_ptr<hal::DatagramSocket> socket);
  ~MbedtlsChannel() override;
  MbedtlsChannel(const MbedtlsChannel&) = delete;
  MbedtlsChannel& operator=(const MbedtlsChannel&) = delete;

  bool Connect(const std::string& host, std::uint16_t port,
               const std::string& identity, const std::string& key) override;
  bool Send(const std::string& datagram) override;
  std::optional<std::string> Receive(
      std::chrono::milliseconds timeout) override;
  bool IsOpen() const override;
  void Close() override;

 private:
  struct Impl;  // Keeps the mbedTLS headers out of this one.
  std::unique_ptr<Impl> impl_;
};

}  // namespace iot

#endif  // ESP32_CORE_NET_MBEDTLS_CHANNEL_H_
