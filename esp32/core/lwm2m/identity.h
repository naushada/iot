/// @file
/// @brief Device identity and address rules of the cloud contract
/// (docs/04-cloud-contract.md).
#ifndef ESP32_CORE_LWM2M_IDENTITY_H_
#define ESP32_CORE_LWM2M_IDENTITY_H_

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace iot {

/// @brief A server address.
struct Uri {
  /// Host name or address.
  std::string host;
  /// UDP port.
  std::uint16_t port{0};
};

/// @brief Derives the bootstrap PSK identity.
/// @param serial Device serial number.
/// @return The first 32 hex characters of sha256(serial).
std::string BsIdentity(const std::string& serial);

/// @brief The device serial: the factory base MAC in lower-case hex
/// (docs/04-cloud-contract.md).
/// @param mac The six bytes of the base MAC address.
/// @return Twelve hex characters.
std::string SerialFromMac(const std::array<std::uint8_t, 6>& mac);

/// @brief Decodes hex text such as "0a1b".
/// @param hex An even number of hex digits.
/// @return The bytes, or nullopt for empty or invalid text.
std::optional<std::string> HexToBytes(const std::string& hex);

/// @brief Parses "coaps://host:port"; the port defaults to 5684.
/// @param uri Text to parse.
/// @return The address, or nullopt for another scheme or a bad port.
std::optional<Uri> ParseCoapsUri(const std::string& uri);

}  // namespace iot

#endif  // ESP32_CORE_LWM2M_IDENTITY_H_
