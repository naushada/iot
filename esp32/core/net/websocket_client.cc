#include "websocket_client.h"

#include <mbedtls/base64.h>
#include <mbedtls/sha1.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace iot::ws {
namespace {

constexpr const char* kGuid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
constexpr std::size_t kKeySize = 16;
constexpr std::size_t kDigestSize = 20;
constexpr std::size_t kMaskSize = 4;
constexpr std::size_t kMaxControl = 125;

constexpr std::uint8_t kFin = 0x80;
constexpr std::uint8_t kReserved = 0x70;
constexpr std::uint8_t kOpcodeBits = 0x0F;
constexpr std::uint8_t kMasked = 0x80;
constexpr std::uint8_t kLengthBits = 0x7F;
constexpr std::uint8_t kLength16 = 126;
constexpr std::uint8_t kLength64 = 127;

std::uint8_t Byte(const std::string& text, std::size_t at) {
  return static_cast<std::uint8_t>(text[at]);
}

std::string Base64(const unsigned char* data, std::size_t size) {
  std::array<unsigned char, 64> text{};
  std::size_t used = 0;
  if (mbedtls_base64_encode(text.data(), text.size(), &used, data, size) != 0) {
    return {};
  }
  return {reinterpret_cast<const char*>(text.data()), used};
}

std::string Lower(std::string text) {
  for (char& c : text) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  }
  return text;
}

// Nothing that could end a line or, outside a value, a word.
bool Clean(const std::string& text, bool value) {
  for (const char c : text) {
    const auto byte = static_cast<unsigned char>(c);
    if (byte < 0x20 || byte == 0x7F || (!value && byte == ' ')) return false;
  }
  return !text.empty();
}

}  // namespace

std::string NewKey() {
  std::random_device random;
  std::array<unsigned char, kKeySize> bytes{};
  for (auto& byte : bytes) byte = static_cast<unsigned char>(random());
  return Base64(bytes.data(), bytes.size());
}

std::string UpgradeRequest(
    const std::string& host, const std::string& path, const std::string& key,
    const std::vector<std::pair<std::string, std::string>>& headers) {
  if (!Clean(host, false) || !Clean(path, false) || !Clean(key, false)) {
    return {};
  }
  std::string out = "GET " + path + " HTTP/1.1\r\nHost: " + host +
                    "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                    "Sec-WebSocket-Version: 13\r\nSec-WebSocket-Key: " +
                    key + "\r\n";
  for (const auto& [name, value] : headers) {
    if (!Clean(name, false) || !Clean(value, true)) return {};
    out.append(name).append(": ").append(value).append("\r\n");
  }
  return out + "\r\n";
}

bool Accepted(const std::string& head, const std::string& key) {
  if (head.rfind("HTTP/1.1 101", 0) != 0) return false;
  const std::string input = key + kGuid;
  std::array<unsigned char, kDigestSize> digest{};
  if (mbedtls_sha1(reinterpret_cast<const unsigned char*>(input.data()),
                   input.size(), digest.data()) != 0) {
    return false;
  }
  const std::string lower = Lower(head);
  const std::string name = "\r\nsec-websocket-accept:";
  auto start = lower.find(name);
  if (start == std::string::npos) return false;
  start += name.size();
  const auto end = head.find("\r\n", start);
  if (end == std::string::npos) return false;
  while (start < end && head[start] == ' ') ++start;
  return head.substr(start, end - start) ==
         Base64(digest.data(), digest.size());
}

std::string Encode(Opcode opcode, const std::string& payload) {
  std::random_device random;
  std::array<char, kMaskSize> mask{};
  for (auto& byte : mask) byte = static_cast<char>(random() & 0xFF);

  const std::uint64_t length = payload.size();
  std::string out;
  out.reserve(payload.size() + 14);
  out += static_cast<char>(kFin | static_cast<std::uint8_t>(opcode));
  int bytes = 0;
  if (length < kLength16) {
    out += static_cast<char>(kMasked | length);
  } else if (length <= 0xFFFF) {
    out += static_cast<char>(kMasked | kLength16);
    bytes = 2;
  } else {
    out += static_cast<char>(kMasked | kLength64);
    bytes = 8;
  }
  for (int i = bytes - 1; i >= 0; --i) {
    out += static_cast<char>((length >> (8 * i)) & 0xFF);
  }
  out.append(mask.data(), mask.size());
  for (std::size_t i = 0; i < payload.size(); ++i) {
    out += static_cast<char>(payload[i] ^ mask[i % kMaskSize]);
  }
  return out;
}

void Decoder::Feed(const std::string& bytes) {
  if (!failed_) input_ += bytes;
}

std::optional<Message> Decoder::Fail() {
  failed_ = true;
  input_.clear();
  partial_.clear();
  return std::nullopt;
}

std::optional<Message> Decoder::Next() {
  while (!failed_ && input_.size() >= 2) {
    const std::uint8_t first = Byte(input_, 0);
    const std::uint8_t second = Byte(input_, 1);
    const std::uint8_t opcode = first & kOpcodeBits;
    const bool fin = (first & kFin) != 0;
    const bool control = (opcode & 0x8) != 0;
    const bool known = opcode <= 0x2 || (opcode >= 0x8 && opcode <= 0xA);
    // A server must not mask, and no extension was agreed.
    if ((first & kReserved) != 0 || (second & kMasked) != 0 || !known) {
      return Fail();
    }
    std::uint64_t length = second & kLengthBits;
    std::size_t header = 2;
    std::size_t extra = 0;
    if (length == kLength16) extra = 2;
    if (length == kLength64) extra = 8;
    if (extra != 0) {
      if (input_.size() < header + extra) return std::nullopt;
      length = 0;
      for (std::size_t i = 0; i < extra; ++i) {
        length = (length << 8) | Byte(input_, header + i);
      }
      header += extra;
    }
    // Refused from the header, before the bytes are buffered.
    if (control ? (!fin || length > kMaxControl)
                : length > max_message_ - partial_.size()) {
      return Fail();
    }
    if (input_.size() < header + length) return std::nullopt;

    std::string payload = input_.substr(header, length);
    input_.erase(0, header + length);
    const auto type = static_cast<Opcode>(opcode);
    if (control) return Message{type, std::move(payload)};
    // A continuation needs a started message; a new one must not interrupt it.
    if ((type == Opcode::kContinuation) != partial_opcode_.has_value()) {
      return Fail();
    }
    if (!partial_opcode_) partial_opcode_ = type;
    partial_ += payload;
    if (fin) {
      Message out{*partial_opcode_, std::move(partial_)};
      partial_opcode_.reset();
      partial_.clear();
      return out;
    }
  }
  return std::nullopt;
}

}  // namespace iot::ws
