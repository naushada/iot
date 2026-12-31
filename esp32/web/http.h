/// @file
/// @brief The parts of HTTP the API needs, independent of the server that
/// parses it.
#ifndef ESP32_WEB_HTTP_H_
#define ESP32_WEB_HTTP_H_

#include <map>
#include <string>

namespace iot::web {

/// @brief One request.
struct Request {
  /// GET, POST and so on.
  std::string method;
  std::string path;                          ///< Without the query.
  std::map<std::string, std::string> query;  ///< Percent-decoded.
  std::string cookie;                        ///< Cookie header value.
  /// Request body.
  std::string body;
  bool secure{false};  ///< Came over HTTPS.
};

/// @brief One response.
struct Response {
  /// HTTP status.
  int status{200};
  /// Content type.
  std::string type{"application/json"};
  std::string body;        ///< Response body.
  std::string set_cookie;  ///< Set-Cookie value, if any.
  std::string location;    ///< Location value of a redirect.
  /// If set, the server streams this file instead of `body`, so a large UI file
  /// never has to fit in RAM.
  std::string file;
  std::string encoding;  ///< Content-Encoding of `file`, such as "gzip".
  /// The content never changes under this name, so the browser may keep it.
  bool immutable{false};
};

}  // namespace iot::web

#endif  // ESP32_WEB_HTTP_H_
