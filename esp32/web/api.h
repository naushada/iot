/// @file
/// @brief Maps the /api/v1 calls of the existing device UI onto the line
/// protocol, and owns the browser sessions.
#ifndef ESP32_WEB_API_H_
#define ESP32_WEB_API_H_

#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>

#include "core_link.h"
#include "http.h"

namespace iot::web {

/// @brief A long-poll that has not been answered yet.
struct Held {
  std::string key;  ///< Empty for /api/v1/status.
  /// When to answer regardless.
  std::chrono::steady_clock::time_point deadline;
  std::uint64_t seen{0};  ///< State events when it started.
};

/// @brief What Handle() decided.
struct Outcome {
  std::optional<Response> response;  ///< Unset if the request is held.
  /// Valid only when there is no response.
  Held held;
};

/// @brief The /api/v1 surface.
class Api {
 public:
  /// Time as seen by the API.
  using TimePoint = std::chrono::steady_clock::time_point;
  /// Returns an unguessable session token.
  using TokenSource = std::function<std::string()>;

  /// @brief Binds to the core.
  /// @param link Must outlive this object.
  /// @param tokens Secure token generator.
  Api(CoreLink* link, TokenSource tokens);

  /// @brief Handles one request.
  /// @param request The request.
  /// @param now Current time.
  /// @return A response, or what to hold.
  Outcome Handle(const Request& request, TimePoint now);

  /// @brief Completes a held request if something changed or time is up.
  /// @param held From an earlier Handle().
  /// @param now Current time.
  /// @return The response, or nullopt to keep holding.
  std::optional<Response> Resume(const Held& held, TimePoint now);

  /// @brief Stops the watch once no browser has asked for 60 s.
  /// @param now Current time.
  void Tick(TimePoint now);

 private:
  struct Session {
    std::string role;
    TimePoint last_used;
  };

  Response Login(const Request& request, TimePoint now);
  Response Update(const Request& request, const std::string& role);
  Response DbGet(const Request& request, const std::string& role);
  Response DbSet(const Request& request, const std::string& role);
  Response Users(const Request& request, const std::string& role);
  Response Status(const std::string& role);
  Response Key(const std::string& key, const std::string& role, bool changed);
  Session* Find(const Request& request, TimePoint now);
  void StartWatch(const std::string& role);

  CoreLink* link_;
  TokenSource tokens_;
  std::map<std::string, Session> sessions_;
  TimePoint last_poll_{};
  TimePoint started_{std::chrono::steady_clock::now()};
  bool watching_{false};
  int scan_requests_{0};
};

}  // namespace iot::web

#endif  // ESP32_WEB_API_H_
