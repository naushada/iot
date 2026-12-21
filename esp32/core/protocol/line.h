/// @file
/// @brief Framing of the web-to-core line protocol (docs/02-line-protocol.md).
#ifndef ESP32_CORE_PROTOCOL_LINE_H_
#define ESP32_CORE_PROTOCOL_LINE_H_

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace iot::line {

constexpr std::size_t kMaxLine = 512;  ///< Bytes, newline included.
constexpr std::size_t kMaxBody = std::size_t{16} * 1024;  ///< Joined body.

/// @brief Splits a message into protocol lines.
/// @param prefix "<id> <status>", "<id> METHOD path role" or "* EVENT path".
/// @param part_prefix "<id>" or "*", used when the body must be split.
/// @param body JSON text, possibly empty.
/// @return Lines without newlines; PART lines precede the final line.
std::vector<std::string> Encode(const std::string& prefix,
                                const std::string& part_prefix,
                                const std::string& body);

/// @brief Takes the first space-separated word off a line.
/// @param text Line remainder; the word and its space are removed.
/// @return The word, empty if none is left.
std::string TakeWord(std::string* text);

/// @brief Reassembles split bodies.
class Joiner {
 public:
  /// @brief Feeds one line.
  /// @param text A line without its newline.
  /// @return The line with its full body, or nullopt while parts are pending
  /// or after an oversized or malformed part sequence.
  std::optional<std::string> Feed(const std::string& text);

 private:
  std::string parts_;
};

}  // namespace iot::line

#endif  // ESP32_CORE_PROTOCOL_LINE_H_
