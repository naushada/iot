/// @file
/// @brief The web side of the line protocol: one request at a time, events
/// counted as they arrive.
#ifndef ESP32_WEB_CORE_LINK_H_
#define ESP32_WEB_CORE_LINK_H_

#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>

#include "line.h"
#include "nlohmann/json.hpp"

namespace iot::web {

/// @brief A reply with the events that preceded it.
struct Reply {
  /// Line-protocol status code.
  int status{500};
  /// Null when the reply had none.
  nlohmann::json body;
  std::map<std::string, nlohmann::json> events;  ///< Path to entry.
};

/// @brief Talks to the core through two line functions.
class CoreLink {
 public:
  /// Writes one line, without its newline.
  using Writer = std::function<void(const std::string&)>;
  /// Returns the next line, or nullopt after waiting `timeout`.
  using LineReader =
      std::function<std::optional<std::string>(std::chrono::milliseconds)>;

  /// @brief Binds the two directions.
  /// @param writer Output.
  /// @param reader Input.
  CoreLink(Writer writer, LineReader reader);

  /// @brief Sends a request and waits for its reply.
  /// @param method Protocol method.
  /// @param path Versioned path.
  /// @param role Session role token, or "-".
  /// @param body JSON body; null for none.
  /// @return The reply; status 500 if the core does not answer in 5 s.
  Reply Call(const std::string& method, const std::string& path,
             const std::string& role, const nlohmann::json& body = nullptr);

  /// @brief Consumes a line that arrived outside a Call.
  /// @param text The line.
  void Receive(const std::string& text);

  /// @brief Counts state events seen, so a long-poll can tell that one came.
  /// @return A number that only grows.
  std::uint64_t state_events() const { return state_events_; }

 private:
  void Take(const std::string& text, Reply* reply);

  Writer writer_;
  LineReader reader_;
  line::Joiner joiner_;
  std::uint32_t next_id_{0};
  std::uint64_t state_events_{0};
};

}  // namespace iot::web

#endif  // ESP32_WEB_CORE_LINK_H_
