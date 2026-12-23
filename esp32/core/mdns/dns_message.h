/// @file
/// @brief DNS wire format, as much as a multicast DNS responder needs: read a
/// query, write a reply. Adapted from naushada/esp-p2p-phone, core/mdns.
#ifndef ESP32_CORE_MDNS_DNS_MESSAGE_H_
#define ESP32_CORE_MDNS_DNS_MESSAGE_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>  // NOLINT(build/include_order): cpplint predates <span>.
#include <string>
#include <vector>

namespace iot::mdns {

/// Largest packet read or written: one Ethernet frame of UDP payload.
constexpr std::size_t kMaxPacket = 1472;

/// Record types.
enum class Type : std::uint16_t {
  kA = 1,
  kPtr = 12,
  kTxt = 16,
  kAaaa = 28,
  kSrv = 33,
  kNsec = 47,
  kAny = 255
};

/// One question of a query.
struct Question {
  std::string name;     ///< Lower case, dotted, no trailing dot.
  Type type{Type::kA};  ///< May hold a value not listed above.
};

/// A query as received.
struct Query {
  std::uint16_t id{0};              ///< Echoed to a legacy asker.
  std::vector<Question> questions;  ///< What is asked.
};

/// One record to send.
struct Record {
  std::string name;                 ///< Owner name.
  Type type{Type::kA};              ///< Record type.
  std::uint32_t ttl{120};           ///< Seconds.
  bool flush{false};                ///< Replaces cached records (unique name).
  std::vector<std::uint8_t> rdata;  ///< Already in wire form.
};

/// @brief Encodes a name without compression.
/// @param name Dotted name.
/// @return The bytes, or empty if a label or the name is too long.
std::vector<std::uint8_t> EncodeName(const std::string& name);

/// @brief Reads a query. Responses and other opcodes are not queries.
/// @param data The datagram.
/// @return The query, or nothing if it is malformed or not a query.
std::optional<Query> DecodeQuery(std::span<const std::uint8_t> data);

/// @brief Writes a response.
/// @param id Zero, except when answering a legacy asker.
/// @param questions Repeated to a legacy asker, else empty.
/// @param answers Answer section.
/// @param additional Additional section.
/// @return The datagram, or empty if it cannot be encoded.
std::vector<std::uint8_t> EncodeResponse(std::uint16_t id,
                                         const std::vector<Question>& questions,
                                         const std::vector<Record>& answers,
                                         const std::vector<Record>& additional);

}  // namespace iot::mdns

#endif  // ESP32_CORE_MDNS_DNS_MESSAGE_H_
