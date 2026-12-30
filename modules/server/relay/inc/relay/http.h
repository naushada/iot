/// @file
/// @brief Just enough HTTP/1.1 for relayd: reading a request from either
/// listener, writing it on to a board, and short replies.
#ifndef MODULES_SERVER_RELAY_INC_RELAY_HTTP_H_
#define MODULES_SERVER_RELAY_INC_RELAY_HTTP_H_

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace iot::relay {

/// Largest request line plus headers.
constexpr std::size_t kMaxHead = std::size_t{8} * 1024;

/// @brief A parsed request.
struct Request {
  std::string method;  ///< "GET", "POST", ...
  std::string target;  ///< Path and query.
  /// Names in lower case, in the order received.
  std::vector<std::pair<std::string, std::string>> headers;
  std::string body;  ///< Content-Length bytes.

  /// @brief Looks up a header.
  /// @param name Lower-case name.
  /// @return The first value, or empty.
  std::string Header(const std::string& name) const;
};

/// @brief What ParseRequest() found.
enum class Parse { kMore, kDone, kBad };

/// @brief Reads one request from the start of a buffer. Chunked bodies are
/// refused.
/// @param input Bytes received so far.
/// @param max_body Largest body to accept.
/// @param request Filled when the result is kDone.
/// @param used Bytes the request took, when the result is kDone.
/// @return Whether the request is complete, incomplete or unacceptable.
Parse ParseRequest(const std::string& input, std::size_t max_body,
                   Request* request, std::size_t* used);

/// @brief Writes a request for a board: without the relay's own headers and
/// the hop-by-hop ones.
/// @param request As received from the proxy.
/// @return The request bytes.
std::string Forwarded(const Request& request);

/// @brief Builds a short reply that closes the connection.
/// @param status For example "502 Bad Gateway".
/// @param body Plain text or HTML.
/// @param headers Extra header lines, each ending in CRLF.
/// @return The response bytes.
std::string Reply(const std::string& status, const std::string& body,
                  const std::string& headers = {});

}  // namespace iot::relay

#endif  // MODULES_SERVER_RELAY_INC_RELAY_HTTP_H_
