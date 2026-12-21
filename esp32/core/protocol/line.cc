#include "line.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

namespace iot::line {

std::vector<std::string> Encode(const std::string& prefix,
                                const std::string& part_prefix,
                                const std::string& body) {
  std::vector<std::string> lines;
  if (prefix.size() + 1 + body.size() < kMaxLine) {
    lines.push_back(body.empty() ? prefix : prefix + " " + body);
    return lines;
  }
  // A JSON string can grow sixfold when escaped, so parts carry 64 bytes.
  constexpr std::size_t kChunk = 64;
  std::size_t pos = 0;
  while (pos < body.size()) {
    std::size_t end = std::min(body.size(), pos + kChunk);
    // Do not cut a UTF-8 sequence in half.
    while (end < body.size() &&
           (static_cast<unsigned char>(body[end]) & 0xC0) == 0x80) {
      --end;
    }
    const nlohmann::json part = body.substr(pos, end - pos);
    lines.push_back(
        part_prefix + " PART " +
        part.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace));
    pos = end;
  }
  lines.push_back(prefix + " \"\"");
  return lines;
}

std::string TakeWord(std::string* text) {
  const auto space = text->find(' ');
  std::string word = text->substr(0, space);
  text->erase(0, space == std::string::npos ? text->size() : space + 1);
  return word;
}

std::optional<std::string> Joiner::Feed(const std::string& text) {
  std::string rest = text;
  TakeWord(&rest);
  if (TakeWord(&rest) == "PART") {
    const auto part = nlohmann::json::parse(rest, nullptr, false);
    if (part.is_string() && parts_.size() <= kMaxBody) {
      parts_ += part.get<std::string>();
    }
    return std::nullopt;
  }
  if (parts_.empty()) return text;
  std::string body;
  body.swap(parts_);
  const std::string tail = " \"\"";
  if (body.size() > kMaxBody || text.size() < tail.size() ||
      text.compare(text.size() - tail.size(), tail.size(), tail) != 0) {
    return std::nullopt;
  }
  return text.substr(0, text.size() - tail.size()) + " " + body;
}

}  // namespace iot::line
