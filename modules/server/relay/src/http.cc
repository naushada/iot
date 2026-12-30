#include "relay/http.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>

namespace iot::relay {
namespace {

std::string Lower(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return text;
}

std::string Trimmed(const std::string& text) {
  const auto first = text.find_first_not_of(" \t");
  if (first == std::string::npos) return {};
  return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

// Digits only; false for anything else or a value over the limit.
bool Length(const std::string& text, std::size_t limit, std::size_t* out) {
  if (text.empty()) return false;
  std::size_t value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<std::size_t>(c - '0');
    if (value > limit) return false;
  }
  *out = value;
  return true;
}

bool ParseHead(const std::string& head, Request* request) {
  std::size_t at = 0;
  bool first = true;
  while (at < head.size()) {
    const auto end = head.find("\r\n", at);
    const std::string line = head.substr(at, end - at);
    at = end + 2;
    // A stray CR or LF could start a second header at the board.
    if (line.find_first_of(std::string("\r\n\0", 3)) != std::string::npos) {
      return false;
    }
    if (first) {
      const auto space = line.find(' ');
      const auto last = line.rfind(' ');
      if (space == std::string::npos || last <= space + 1 || space == 0 ||
          line.compare(last + 1, 7, "HTTP/1.") != 0) {
        return false;
      }
      request->method = line.substr(0, space);
      request->target = line.substr(space + 1, last - space - 1);
      first = false;
      continue;
    }
    const auto colon = line.find(':');
    if (colon == std::string::npos || colon == 0) return false;
    request->headers.emplace_back(Lower(line.substr(0, colon)),
                                  Trimmed(line.substr(colon + 1)));
  }
  return !first;
}

}  // namespace

std::string Request::Header(const std::string& name) const {
  for (const auto& [key, value] : headers) {
    if (key == name) return value;
  }
  return {};
}

Parse ParseRequest(const std::string& input, std::size_t max_body,
                   Request* request, std::size_t* used) {
  const auto end = input.find("\r\n\r\n");
  if (end == std::string::npos) {
    return input.size() > kMaxHead ? Parse::kBad : Parse::kMore;
  }
  if (end > kMaxHead) return Parse::kBad;
  Request out;
  if (!ParseHead(input.substr(0, end + 2), &out)) return Parse::kBad;

  std::size_t length = 0;
  bool seen = false;
  for (const auto& [key, value] : out.headers) {
    if (key == "transfer-encoding") return Parse::kBad;
    if (key != "content-length") continue;
    std::size_t next = 0;
    if (!Length(value, max_body, &next) || (seen && next != length)) {
      return Parse::kBad;
    }
    length = next;
    seen = true;
  }
  if (input.size() - (end + 4) < length) return Parse::kMore;
  out.body = input.substr(end + 4, length);
  *used = end + 4 + length;
  *request = std::move(out);
  return Parse::kDone;
}

std::string Forwarded(const Request& request) {
  std::string out = request.method + " " + request.target + " HTTP/1.1\r\n";
  for (const auto& [key, value] : request.headers) {
    if (key.rfind("x-relay-", 0) == 0 || key == "connection" ||
        key == "content-length" || key == "keep-alive" || key == "upgrade") {
      continue;
    }
    out += key + ": " + value + "\r\n";
  }
  out += "content-length: " + std::to_string(request.body.size()) + "\r\n\r\n";
  return out + request.body;
}

std::string Reply(const std::string& status, const std::string& body,
                  const std::string& headers) {
  return "HTTP/1.1 " + status +
         "\r\nContent-Type: text/html; charset=utf-8\r\n"
         "Cache-Control: no-store\r\nConnection: close\r\n" +
         headers + "Content-Length: " + std::to_string(body.size()) +
         "\r\n\r\n" + body;
}

}  // namespace iot::relay
