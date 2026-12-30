#include "relay/websocket.h"

#include <openssl/evp.h>
#include <openssl/sha.h>

#include <array>
#include <string>
#include <utility>

namespace iot::relay::ws {
namespace {

constexpr const char* kGuid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
constexpr std::size_t kMaxControl = 125;
constexpr std::size_t kMaskSize = 4;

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

bool Known(std::uint8_t opcode) {
  return opcode <= 0x2 || (opcode >= 0x8 && opcode <= 0xA);
}

}  // namespace

std::string AcceptKey(const std::string& key) {
  const std::string input = key + kGuid;
  std::array<unsigned char, SHA_DIGEST_LENGTH> digest{};
  SHA1(reinterpret_cast<const unsigned char*>(input.data()), input.size(),
       digest.data());
  // Base64 of 20 bytes is 28 characters, plus the terminator it writes.
  std::array<unsigned char, 29> text{};
  EVP_EncodeBlock(text.data(), digest.data(), static_cast<int>(digest.size()));
  return reinterpret_cast<const char*>(text.data());
}

std::string Encode(Opcode opcode, const std::string& payload) {
  std::string out;
  out += static_cast<char>(kFin | static_cast<std::uint8_t>(opcode));
  const std::uint64_t length = payload.size();
  int bytes = 0;
  if (length < kLength16) {
    out += static_cast<char>(length);
  } else if (length <= 0xFFFF) {
    out += static_cast<char>(kLength16);
    bytes = 2;
  } else {
    out += static_cast<char>(kLength64);
    bytes = 8;
  }
  for (int i = bytes - 1; i >= 0; --i) {
    out += static_cast<char>((length >> (8 * i)) & 0xFF);
  }
  return out + payload;
}

Decoder::Decoder(std::size_t max_message) : max_message_(max_message) {}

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
    // A client must mask every frame, and no extension was agreed.
    if ((first & kReserved) != 0 || (second & kMasked) == 0 || !Known(opcode)) {
      return Fail();
    }

    std::uint64_t length = second & kLengthBits;
    std::size_t header = 2;
    const int extra = length == kLength16 ? 2 : length == kLength64 ? 8 : 0;
    if (extra != 0) {
      if (input_.size() < header + extra) return std::nullopt;
      length = 0;
      for (int i = 0; i < extra; ++i) {
        length = (length << 8) | Byte(input_, header + i);
      }
      header += extra;
    }
    // Refused from the header, before the bytes are buffered.
    if (control ? (!fin || length > kMaxControl)
                : length > max_message_ - partial_.size()) {
      return Fail();
    }
    if (input_.size() < header + kMaskSize + length) return std::nullopt;

    std::string payload = input_.substr(header + kMaskSize, length);
    for (std::size_t i = 0; i < payload.size(); ++i) {
      payload[i] = static_cast<char>(Byte(payload, i) ^
                                     Byte(input_, header + i % kMaskSize));
    }
    input_.erase(0, header + kMaskSize + length);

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

}  // namespace iot::relay::ws
