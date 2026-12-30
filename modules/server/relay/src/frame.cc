#include "relay/frame.h"

#include <string>

namespace iot::relay {

std::string EncodeFrame(const Frame& frame) {
  std::string out;
  out.reserve(kIdSize + frame.http.size());
  for (int shift = 24; shift >= 0; shift -= 8) {
    out += static_cast<char>((frame.id >> shift) & 0xFF);
  }
  return out + frame.http;
}

std::optional<Frame> DecodeFrame(const std::string& message,
                                 std::size_t max_http) {
  if (message.size() <= kIdSize || message.size() - kIdSize > max_http) {
    return std::nullopt;
  }
  Frame out;
  for (std::size_t i = 0; i < kIdSize; ++i) {
    out.id = (out.id << 8) | static_cast<std::uint8_t>(message[i]);
  }
  out.http = message.substr(kIdSize);
  return out;
}

}  // namespace iot::relay
