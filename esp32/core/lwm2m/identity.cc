#include "identity.h"

#include <mbedtls/sha256.h>

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace iot {
namespace {

int Nibble(char digit) {
  if (digit >= '0' && digit <= '9') return digit - '0';
  const auto lower = std::tolower(static_cast<unsigned char>(digit));
  return (lower >= 'a' && lower <= 'f') ? lower - 'a' + 10 : -1;
}

}  // namespace

std::string BsIdentity(const std::string& serial) {
  unsigned char digest[32];
  mbedtls_sha256(reinterpret_cast<const unsigned char*>(serial.data()),
                 serial.size(), digest, 0);
  static constexpr char kHex[] = "0123456789abcdef";
  std::string out;
  for (int i = 0; i < 16; ++i) {
    out.push_back(kHex[digest[i] >> 4]);
    out.push_back(kHex[digest[i] & 0x0F]);
  }
  return out;
}

std::string SerialFromMac(const std::array<std::uint8_t, 6>& mac) {
  constexpr const char* kDigits = "0123456789abcdef";
  std::string out;
  for (const std::uint8_t byte : mac) {
    out += kDigits[byte >> 4];
    out += kDigits[byte & 0x0F];
  }
  return out;
}

std::optional<std::string> HexToBytes(const std::string& hex) {
  if (hex.empty() || hex.size() % 2 != 0) return std::nullopt;
  std::string out;
  for (std::size_t i = 0; i < hex.size(); i += 2) {
    const int high = Nibble(hex[i]);
    const int low = Nibble(hex[i + 1]);
    if (high < 0 || low < 0) return std::nullopt;
    out.push_back(static_cast<char>((high << 4) | low));
  }
  return out;
}

std::optional<Uri> ParseCoapsUri(const std::string& uri) {
  const std::string scheme = "coaps://";
  if (uri.compare(0, scheme.size(), scheme) != 0) return std::nullopt;
  std::string rest = uri.substr(scheme.size());
  rest = rest.substr(0, rest.find('/'));
  Uri out;
  out.port = 5684;
  const auto colon = rest.rfind(':');
  out.host = rest.substr(0, colon);
  if (colon != std::string::npos) {
    const std::string port = rest.substr(colon + 1);
    if (port.empty() || port.size() > 5 ||
        port.find_first_not_of("0123456789") != std::string::npos) {
      return std::nullopt;
    }
    std::uint32_t value = 0;
    for (const char digit : port) value = value * 10 + (digit - '0');
    if (value == 0 || value > 65535) return std::nullopt;
    out.port = static_cast<std::uint16_t>(value);
  }
  if (out.host.empty()) return std::nullopt;
  return out;
}

}  // namespace iot
