/// @file
/// @brief A small single-threaded HTTP/1.1 server for the emulation; the ESP32
/// firmware uses it too.
#ifndef ESP32_PORTS_POSIX_HTTP_SERVER_H_
#define ESP32_PORTS_POSIX_HTTP_SERVER_H_

#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "api.h"
#include "stream.h"

namespace iot::posix_port {

/// @brief Builds the address a plain request is redirected to.
/// @param host The request's Host header.
/// @param https_port The HTTPS port.
/// @param target Path and query.
/// @return The https URL, or empty if host or target cannot be used.
std::string HttpsLocation(const std::string& host, std::uint16_t https_port,
                          const std::string& target);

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

  /// @brief While the check returns true, API calls other than signing in and
  /// saving are answered 503: building a reply with too little memory would
  /// crash the device.
  /// @param busy Asked before each API call.
  void SetBusyCheck(std::function<bool()> busy) { busy_ = std::move(busy); }

  /// @brief Whether anything has been served successfully since the start.
  /// @return True once a page or a reply has gone out with status 200.
  bool Served() const { return served_; }

  /// @brief Starts listening on all interfaces.
  /// @param port TCP port.
  /// @return True on success.
  bool Listen(std::uint16_t port);

  /// @brief Also serves HTTPS, and turns the plain port into a redirect: pages
  /// get a 307 to HTTPS, API calls are refused.
  /// @param port TCP port.
  /// @param wrap Starts TLS on an accepted socket.
  /// @return True on success.
  bool ListenSecure(std::uint16_t port, StreamFactory wrap);

  /// @brief Takes a connection that has no socket: a relayed request, already
  /// complete in the stream. Served like any other, except that the peer
  /// filter does not apply and firmware upload is refused.
  /// @param stream Gives the request and takes the response; destroyed once
  /// the response is written, which for a long-poll is later.
  void Inject(std::unique_ptr<Stream> stream);

  /// @brief Sets how long Run() waits with nothing to read, 200 ms at first.
  /// @param interval Longest wait between two calls of pump.
  void SetInterval(std::chrono::milliseconds interval) { interval_ = interval; }

  /// @brief Serves until `pump` returns false.
  /// @param wake_fd A descriptor that becomes readable when the core has
  /// something to say, so the loop wakes at once; -1 to wake every 200 ms.
  /// @param pump Called each turn to move lines from the core into the API.
  void Run(int wake_fd, const std::function<bool()>& pump);

 private:
  struct Connection {
    std::unique_ptr<Stream> stream;  // Null for plain HTTP.
    std::string input;
    std::optional<web::Held> held;
    std::chrono::steady_clock::time_point since;
    bool relayed{false};
  };

  static int Bind(std::uint16_t port);
  void Accept(int listener, bool secure);
  bool Serve(int fd, Connection* connection);
  void Redirect(int fd, Connection* connection, const std::string& head,
                const std::string& method, const std::string& target) const;
  web::Response File(const std::string& path) const;
  static void Send(int fd, const Connection& connection,
                   const web::Response& response);

  web::Api* api_;
  bool served_{false};
  std::string www_root_;
  PeerFilter filter_;
  std::function<bool()> busy_;
  int listener_{-1};
  int secure_listener_{-1};
  std::uint16_t https_port_{0};
  StreamFactory wrap_;
  std::chrono::milliseconds interval_{200};
  int next_relayed_{-1};  // Relayed connections have negative keys.
  std::map<int, Connection> connections_;
};

}  // namespace iot::posix_port

#endif  // ESP32_PORTS_POSIX_HTTP_SERVER_H_
