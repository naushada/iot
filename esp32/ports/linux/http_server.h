/// @file
/// @brief A small single-threaded HTTP/1.1 server for the emulation; the ESP32
/// port uses esp_http_server instead.
#ifndef ESP32_PORTS_LINUX_HTTP_SERVER_H_
#define ESP32_PORTS_LINUX_HTTP_SERVER_H_

#include <chrono>
#include <cstdint>
#include <map>
#include <optional>
#include <string>

#include "api.h"
#include "core_link.h"
#include "line_pipe.h"

namespace iot::linux_port {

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

  /// @brief Starts listening on all interfaces.
  /// @param port TCP port.
  /// @return True on success.
  bool Listen(std::uint16_t port);

  /// @brief Serves until the core channel closes.
  /// @param core_fd Descriptor the core writes to.
  /// @param reader Reads that descriptor.
  /// @param link Receives unsolicited lines.
  void Run(int core_fd, LineReader* reader, web::CoreLink* link);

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
  int listener_{-1};
  std::map<int, Connection> connections_;
};

}  // namespace iot::linux_port

#endif  // ESP32_PORTS_LINUX_HTTP_SERVER_H_
