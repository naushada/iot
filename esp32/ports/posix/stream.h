/// @file
/// @brief A connection's byte stream, for one that is not plain TCP.
#ifndef ESP32_PORTS_POSIX_STREAM_H_
#define ESP32_PORTS_POSIX_STREAM_H_

#include <cstddef>
#include <functional>
#include <memory>

namespace iot::posix_port {

/// @brief Reads and writes over an accepted socket.
class Stream {
 public:
  virtual ~Stream() = default;

  /// @brief Reads what has arrived without waiting for more.
  /// @param out Receives the bytes.
  /// @param size Room in out.
  /// @return Bytes read, 0 if there is nothing yet, -1 if the stream is over.
  virtual int Read(char* out, std::size_t size) = 0;

  /// @brief Writes all of the data.
  /// @param data Bytes to send.
  /// @param size Their number.
  /// @return False if the peer went away.
  virtual bool Write(const char* data, std::size_t size) = 0;
};

/// Wraps an accepted socket; null if it cannot.
using StreamFactory = std::function<std::unique_ptr<Stream>(int)>;

}  // namespace iot::posix_port

#endif  // ESP32_PORTS_POSIX_STREAM_H_
