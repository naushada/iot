/// @file
/// @brief ACE-free stand-in for apps/inc/coap_adapter.hpp: the parsed CoAP
/// message and option names that the shared LwM2M code uses.
///
/// Names follow the class being replaced, not the Google style, because the
/// shared code refers to them.
#ifndef ESP32_CORE_COMPAT_COAP_ADAPTER_H_
#define ESP32_CORE_COMPAT_COAP_ADAPTER_H_
// Claims the real header's guard so that it expands to nothing.
#define __coap_adapter_hpp__  // NOLINT(bugprone-reserved-identifier)

#include <cstdint>
#include <string>
#include <vector>

// NOLINTBEGIN(readability-identifier-naming)

/// @brief Parses CoAP datagrams (RFC 7252).
class CoAPAdapter {
 public:
  /// @brief One CoAP option.
  struct CoAPOptions {
    std::uint32_t optiondelta{0};  ///< Absolute option number after parsing.
    /// Length of the value in bytes.
    std::uint32_t optionlength{0};
    /// Value bytes.
    std::string optionvalue;
  };
  /// @brief The fixed CoAP header fields.
  struct CoAPHeader {
    /// Protocol version.
    std::uint8_t ver{0};
    /// CON, NON, ACK or RST.
    std::uint8_t type{0};
    /// Token length, 0 to 8.
    std::uint8_t tokenlength{0};
    /// Method or response code.
    std::uint8_t code{0};
    /// Message ID.
    std::uint16_t msgid{0};
  };
  /// @brief A parsed CoAP message.
  struct CoAPMessage {
    /// Fixed header.
    CoAPHeader coapheader;
    /// Token bytes.
    std::vector<std::uint8_t> tokens;
    std::vector<CoAPOptions> uripath;  ///< All options, in wire order.
    /// Block1 "more" flag; this parser leaves it false.
    bool ismorebitset{false};
    /// Bytes after the payload marker.
    std::string payload;
  };

  /// @brief Parses one datagram.
  /// @param in The datagram bytes.
  /// @param out Receives the message; reset before parsing.
  /// @return False if the datagram is malformed.
  bool parseRequest(const std::string& in, CoAPMessage& out) const;

  /// @brief Names an option.
  /// @param number The option number.
  /// @return The option name, or empty if the shared code does not use it.
  std::string getOptionNumber(std::uint32_t number) const;
};

// NOLINTEND(readability-identifier-naming)

#endif  // ESP32_CORE_COMPAT_COAP_ADAPTER_H_
