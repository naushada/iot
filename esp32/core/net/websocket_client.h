/// @file
/// @brief The client side of the WebSocket protocol (RFC 6455), as far as the
/// relay needs it: the handshake and the framing. No sockets here.
#ifndef ESP32_CORE_NET_WEBSOCKET_CLIENT_H_
#define ESP32_CORE_NET_WEBSOCKET_CLIENT_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace iot::ws {

/// @brief Frame types (RFC 6455 section 5.2).
enum class Opcode : std::uint8_t {
  kContinuation = 0x0,
  kText = 0x1,
  kBinary = 0x2,
  kClose = 0x8,
  kPing = 0x9,
  kPong = 0xA,
};

/// @brief A whole message, or one control frame.
struct Message {
  Opcode opcode{Opcode::kBinary};  ///< Never kContinuation.
  std::string payload;             ///< Its content.
};

/// @brief Makes a random Sec-WebSocket-Key.
/// @return The header value.
std::string NewKey();

/// @brief Builds the upgrade request.
/// @param host Host header.
/// @param path Request path.
/// @param key From NewKey().
/// @param headers Further headers, name and value.
/// @return The request, or empty if any part has a space, a control character
/// or, in a value, a line break.
std::string UpgradeRequest(
    const std::string& host, const std::string& path, const std::string& key,
    const std::vector<std::pair<std::string, std::string>>& headers);

/// @brief Checks the server's answer to the upgrade.
/// @param head Status line and headers, up to the empty line.
/// @param key The key that was sent.
/// @return True for a 101 with the matching Sec-WebSocket-Accept.
bool Accepted(const std::string& head, const std::string& key);

/// @brief Builds one masked, unfragmented frame, as a client must send it.
/// @param opcode Frame type.
/// @param payload At most 125 bytes for a control frame.
/// @return The bytes to send.
std::string Encode(Opcode opcode, const std::string& payload);

/// @brief Reassembles the server's frames. Call Next() until it is empty after
/// each Feed(), which keeps the buffer bounded.
class Decoder {
 public:
  /// @brief Creates a decoder for one connection.
  /// @param max_message Largest reassembled message to accept.
  explicit Decoder(std::size_t max_message) : max_message_(max_message) {}

  /// @brief Adds received bytes.
  /// @param bytes As read from the connection.
  void Feed(const std::string& bytes);

  /// @brief Takes the next complete message.
  /// @return It, or nullopt if more bytes are needed or the server broke the
  /// protocol.
  std::optional<Message> Next();

  /// @brief Reports a protocol error; the connection must be closed.
  /// @return True after the first bad frame.
  bool Failed() const { return failed_; }

 private:
  std::optional<Message> Fail();

  std::size_t max_message_;
  std::string input_;
  std::string partial_;  // Fragments of the message being received.
  std::optional<Opcode> partial_opcode_;
  bool failed_{false};
};

}  // namespace iot::ws

#endif  // ESP32_CORE_NET_WEBSOCKET_CLIENT_H_
