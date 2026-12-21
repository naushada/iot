/// @file
/// @brief POSIX implementation of the DatagramSocket abstraction, for the
/// Linux emulation.
#ifndef ESP32_PORTS_POSIX_UDP_SOCKET_H_
#define ESP32_PORTS_POSIX_UDP_SOCKET_H_

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

#include "datagram_socket.h"

namespace iot::posix_port {

/// @brief A connected IPv4 UDP socket.
class UdpSocket final : public hal::DatagramSocket {
 public:
  UdpSocket() = default;
  ~UdpSocket() override { Reset(); }
  UdpSocket(const UdpSocket&) = delete;
  UdpSocket& operator=(const UdpSocket&) = delete;

  bool Open(const std::string& host, std::uint16_t port) override;
  int Send(const unsigned char* data, std::size_t length) override;
  int Receive(unsigned char* buffer, std::size_t length,
              std::chrono::milliseconds timeout) override;
  void Close() override { Reset(); }

  /// @brief Finds the local address used to reach a peer.
  /// @param host Peer host name or address.
  /// @param port Peer UDP port.
  /// @return Dotted IPv4 address, or empty if it cannot be determined.
  static std::string LocalAddressTowards(const std::string& host,
                                         std::uint16_t port);

 private:
  void Reset();

  int fd_{-1};
};

}  // namespace iot::posix_port

#endif  // ESP32_PORTS_POSIX_UDP_SOCKET_H_
