/// @file
/// @brief Hardware abstraction for a connected UDP socket: POSIX in the Linux
/// emulation, lwIP on the ESP32.
#ifndef ESP32_HAL_DATAGRAM_SOCKET_H_
#define ESP32_HAL_DATAGRAM_SOCKET_H_

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

namespace iot::hal {

/// @brief A UDP socket connected to one peer.
class DatagramSocket {
 public:
  virtual ~DatagramSocket() = default;

  /// @brief Connects to a peer, closing any previous connection.
  /// @param host Host name or IPv4 address.
  /// @param port UDP port.
  /// @return True on success.
  virtual bool Open(const std::string& host, std::uint16_t port) = 0;

  /// @brief Sends one datagram.
  /// @param data Bytes to send.
  /// @param length Number of bytes.
  /// @return Bytes sent, or -1 on error.
  virtual int Send(const unsigned char* data, std::size_t length) = 0;

  /// @brief Waits for one datagram.
  /// @param buffer Receives the datagram.
  /// @param length Size of the buffer.
  /// @param timeout Longest time to wait.
  /// @return Bytes received, 0 on timeout, -1 on error.
  virtual int Receive(unsigned char* buffer, std::size_t length,
                      std::chrono::milliseconds timeout) = 0;

  /// @brief Closes the socket. Safe to call when already closed.
  virtual void Close() = 0;
};

}  // namespace iot::hal

#endif  // ESP32_HAL_DATAGRAM_SOCKET_H_
