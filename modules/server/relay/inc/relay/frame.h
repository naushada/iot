/// @file
/// @brief One relayed HTTP message: a 4-byte request id in network byte order,
/// then the raw request or response. Carried in a binary WebSocket message.
#ifndef MODULES_SERVER_RELAY_INC_RELAY_FRAME_H_
#define MODULES_SERVER_RELAY_INC_RELAY_FRAME_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace iot::relay {

/// Largest request sent to a board: its 32 KB upload limit plus headers.
constexpr std::size_t kMaxRequest = std::size_t{40} * 1024;
/// Largest response taken from a board; the UI's largest file is under this.
constexpr std::size_t kMaxResponse = std::size_t{1024} * 1024;
/// Bytes the id adds in front of a message.
constexpr std::size_t kIdSize = 4;

/// @brief A request or a response with the id that matches the two.
struct Frame {
  std::uint32_t id{0};  ///< Chosen by relayd.
  std::string http;     ///< Raw HTTP/1.1 bytes.
};

/// @brief Builds the message bytes.
/// @param frame Id and HTTP bytes.
/// @return The id followed by the HTTP bytes.
std::string EncodeFrame(const Frame& frame);

/// @brief Splits a message.
/// @param message The message bytes.
/// @param max_http Largest HTTP part to accept.
/// @return The frame, or nullopt if it has no id, no HTTP part or too much.
std::optional<Frame> DecodeFrame(const std::string& message,
                                 std::size_t max_http);

}  // namespace iot::relay

#endif  // MODULES_SERVER_RELAY_INC_RELAY_FRAME_H_
