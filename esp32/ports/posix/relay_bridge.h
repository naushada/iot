/// @file
/// @brief Hands relayed requests from the relay thread to the web server's
/// thread, and its responses back.
#ifndef ESP32_PORTS_POSIX_RELAY_BRIDGE_H_
#define ESP32_PORTS_POSIX_RELAY_BRIDGE_H_

#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

#include "stream.h"

namespace iot::posix_port {

/// @brief Two queues between the threads. Each connection to the cloud is a
/// session; anything left over from an earlier one is dropped.
class RelayBridge {
 public:
  /// Requests the web server works on at once; a held long-poll is one.
  static constexpr std::size_t kMaxInFlight = 12;
  /// Requests that may wait for their turn.
  static constexpr std::size_t kMaxWaiting = 16;
  /// Largest response sent on: what the cloud accepts.
  static constexpr std::size_t kMaxResponse = std::size_t{1024} * 1024;

  /// @brief A response on its way to the cloud.
  struct Response {
    std::uint32_t id{0};  ///< The request's id.
    std::string http;     ///< Raw HTTP/1.1 bytes.
  };

  /// @brief Starts or ends a session, dropping what is queued.
  /// @param open True when a session starts.
  void SetOpen(bool open);

  /// @brief Reports whether a session is up.
  /// @return True between SetOpen(true) and SetOpen(false).
  bool IsOpen() const;

  /// @brief Queues a request from the cloud; one too many is answered 503.
  /// @param id The cloud's id for it.
  /// @param http Raw HTTP/1.1 bytes.
  void Add(std::uint32_t id, std::string http);

  /// @brief Takes a finished response.
  /// @return It, or nullopt if there is none.
  std::optional<Response> Take();

  /// @brief For the web server: the next request as a connection of its own.
  /// The response is taken when the stream is destroyed.
  /// @return The stream, or null if nothing can be started now. The bridge
  /// must outlive it.
  std::unique_ptr<Stream> Next();

 private:
  class Connection;

  struct Request {
    std::uint32_t id{0};
    std::string http;
  };

  void Done(std::uint32_t session, std::uint32_t id, std::string http);

  mutable std::mutex mutex_;
  std::deque<Request> waiting_;
  std::deque<Response> done_;
  std::size_t in_flight_{0};
  std::uint32_t session_{0};
  bool open_{false};
};

}  // namespace iot::posix_port

#endif  // ESP32_PORTS_POSIX_RELAY_BRIDGE_H_
