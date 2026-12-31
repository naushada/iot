/// @file
/// @brief The server side of the WebSocket protocol (RFC 6455): the handshake
/// key and the framing. No sockets here.
#ifndef MODULES_SERVER_RELAY_INC_RELAY_WEBSOCKET_H_
#define MODULES_SERVER_RELAY_INC_RELAY_WEBSOCKET_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace iot::relay::ws {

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
  std::string payload;             ///< Unmasked.
};

/// @brief Computes Sec-WebSocket-Accept.
/// @param key The client's Sec-WebSocket-Key.
/// @return The header value.
std::string AcceptKey(const std::string& key);

/// @brief Builds one unmasked, unfragmented frame, as a server sends it.
/// @param opcode Frame type.
/// @param payload At most 125 bytes for a control frame.
/// @return The bytes to send.
std::string Encode(Opcode opcode, const std::string& payload);

/// @brief Reassembles the client's frames. Call Next() until it is empty after
/// each Feed(), which keeps the buffer bounded.
class Decoder {
 public:
  /// @brief Creates a decoder for one connection.
  /// @param max_message Largest reassembled message to accept.
  explicit Decoder(std::size_t max_message);

  /// @brief Adds received bytes.
  /// @param bytes As read from the connection.
  void Feed(const std::string& bytes);

  /// @brief Takes the next complete message.
  /// @return It, or nullopt if more bytes are needed or the peer broke the
  /// protocol.
  std::optional<Message> Next();

  /// @brief Reports a protocol error; the connection must be closed.
  /// @return True after the first bad frame.
  bool failed() const { return failed_; }

  /// @brief Reports a message that has started to arrive and is not complete.
  /// Meaningful once Next() has returned nullopt.
  /// @return True while part of a message is held.
  bool receiving() const {
    return !input_.empty() || partial_opcode_.has_value();
  }

 private:
  std::optional<Message> Fail();

  std::size_t max_message_;
  std::string input_;
  std::string partial_;  // Fragments of the message being received.
  std::optional<Opcode> partial_opcode_;
  bool failed_{false};
};

}  // namespace iot::relay::ws

#endif  // MODULES_SERVER_RELAY_INC_RELAY_WEBSOCKET_H_
