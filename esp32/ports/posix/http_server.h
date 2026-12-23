/// @file
/// @brief A small single-threaded HTTP/1.1 server for the emulation; the ESP32
/// firmware uses it too.
#ifndef ESP32_PORTS_POSIX_HTTP_SERVER_H_
#define ESP32_PORTS_POSIX_HTTP_SERVER_H_

#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>

#include "api.h"

namespace iot::posix_port {

/// @brief Serves the API and the UI's static files.
class HttpServer {
 public:
  /// @brief Binds to the API.
  /// @param api Must outlive this object.
  /// @param www_root Directory of the UI build.
  HttpServer(web::Api* api, std::string www_root);
  ~HttpServer();
  HttpServer(const HttpServer&) = delete;
  HttpServer& operator=(const HttpServer&) = delete;

  /// Decides from a client's IPv4 address, in network byte order.
  using PeerFilter = std::function<bool(std::uint32_t)>;

  /// @brief Refuses connections the filter rejects; without one all are taken.
  /// @param filter Asked once for each new connection.
  void SetPeerFilter(PeerFilter filter) { filter_ = std::move(filter); }

  /// @brief Starts listening on all interfaces.
  /// @param port TCP port.
  /// @return True on success.
  bool Listen(std::uint16_t port);

  /// @brief Serves until `pump` returns false.
  /// @param wake_fd A descriptor that becomes readable when the core has
  /// something to say, so the loop wakes at once; -1 to wake every 200 ms.
  /// @param pump Called each turn to move lines from the core into the API.
  void Run(int wake_fd, const std::function<bool()>& pump);

 private:
  struct Connection {
    std::string input;
    std::optional<web::Held> held;
    std::chrono::steady_clock::time_point since;
  };

  void Accept();
  bool Serve(int fd, Connection* connection);
  web::Response File(const std::string& path) const;
  static void Send(int fd, const web::Response& response);

  web::Api* api_;
  std::string www_root_;
  PeerFilter filter_;
  int listener_{-1};
  std::map<int, Connection> connections_;
};

}  // namespace iot::posix_port

#endif  // ESP32_PORTS_POSIX_HTTP_SERVER_H_
