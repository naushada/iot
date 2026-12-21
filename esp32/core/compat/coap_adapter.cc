#include "coap_adapter.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace {

// Decodes a delta or length nibble together with its extension bytes.
bool Extend(const std::string& in, std::size_t* pos, std::uint32_t* value) {
  if (*value < 13) return true;
  if (*value == 13) {
    if (*pos >= in.size()) return false;
    *value = 13U + static_cast<std::uint8_t>(in[(*pos)++]);
    return true;
  }
  if (*value == 14) {
    if (in.size() - *pos < 2) return false;
    *value = 269U + ((static_cast<std::uint8_t>(in[*pos]) << 8) |
                     static_cast<std::uint8_t>(in[*pos + 1]));
    *pos += 2;
    return true;
  }
  return false;  // 15 is reserved outside the payload marker.
}

}  // namespace

// NOLINTBEGIN(readability-identifier-naming)
bool CoAPAdapter::parseRequest(const std::string& in, CoAPMessage& out) const {
  out = CoAPMessage{};
  if (in.size() < 4) return false;
  const auto first = static_cast<std::uint8_t>(in[0]);
  auto& header = out.coapheader;
  header.ver = first >> 6;
  header.type = (first >> 4) & 0x03;
  header.tokenlength = first & 0x0F;
  header.code = static_cast<std::uint8_t>(in[1]);
  header.msgid =
      static_cast<std::uint16_t>((static_cast<std::uint8_t>(in[2]) << 8) |
                                 static_cast<std::uint8_t>(in[3]));
  if (header.ver != 1 || header.tokenlength > 8) return false;

  std::size_t pos = 4;
  if (in.size() - pos < header.tokenlength) return false;
  const auto start = in.begin() + static_cast<std::ptrdiff_t>(pos);
  out.tokens.assign(start, start + header.tokenlength);
  pos += header.tokenlength;

  std::uint32_t number = 0;
  while (pos < in.size()) {
    const auto byte = static_cast<std::uint8_t>(in[pos++]);
    if (byte == 0xFF) {
      if (pos == in.size()) return false;  // Marker without a payload.
      out.payload = in.substr(pos);
      return true;
    }
    std::uint32_t delta = byte >> 4;
    std::uint32_t length = byte & 0x0F;
    if (!Extend(in, &pos, &delta) || !Extend(in, &pos, &length)) return false;
    if (in.size() - pos < length) return false;
    number += delta;
    out.uripath.push_back({number, length, in.substr(pos, length)});
    pos += length;
  }
  return true;
}

std::string CoAPAdapter::getOptionNumber(std::uint32_t number) const {
  switch (number) {
    case 6:
      return "Observe";
    case 8:
      return "Location-Path";
    case 11:
      return "Uri-Path";
    case 12:
      return "Content-Format";
    case 15:
      return "Uri-Query";
    case 17:
      return "Accept";
    case 20:
      return "Location-Query";
    case 27:
      return "Block1";
    default:
      return {};
  }
}
// NOLINTEND(readability-identifier-naming)
