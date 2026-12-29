/// @file
/// @brief What the device says about itself over multicast DNS: its host name
/// and the web services. No sockets; the caller gives the address to answer
/// with, which differs per interface.
#ifndef ESP32_CORE_MDNS_RESPONDER_H_
#define ESP32_CORE_MDNS_RESPONDER_H_

#include <cstdint>
#include <span>  // NOLINT(build/include_order): cpplint predates <span>.
#include <string>
#include <vector>

#include "dns_message.h"

namespace iot::mdns {

/// A service on the host, such as {"_http._tcp", 80}.
struct Service {
  std::string type;       ///< Service and protocol labels.
  std::uint16_t port{0};  ///< Where it listens.

  /// @brief Compares every field.
  /// @param other The one to compare with.
  /// @return True if they are the same.
  bool operator==(const Service& other) const {
    return type == other.type && port == other.port;
  }
};

/// Who the device is.
struct Identity {
  std::string host;               ///< Label before ".local".
  std::vector<Service> services;  ///< Advertised services.

  /// @brief Compares every field.
  /// @param other The one to compare with.
  /// @return True if they are the same.
  bool operator==(const Identity& other) const {
    return host == other.host && services == other.services;
  }
};

/// @brief Checks a value before it is saved as iot.hostname.
/// @param hostname The new value.
/// @return An error text, or empty if it is empty or a usable label.
std::string HostNameError(const std::string& hostname);

/// @brief Makes the host label: hostname if set, else "iot-" and the serial,
/// reduced to what a name may hold.
/// @param hostname iot.hostname; used as it is when not empty.
/// @param serial The device serial; may be empty.
/// @param fallback Used in its place, such as the last MAC bytes.
/// @return At most 63 of a-z, 0-9 and '-'.
std::string HostLabel(const std::string& hostname, const std::string& serial,
                      const std::string& fallback);

/// @brief The names the device's HTTPS certificate carries: "iot-" and the
/// serial, that name in .local, and the host name in .local if it differs.
/// @param hostname iot.hostname; may be empty.
/// @param serial The device serial; may be empty.
/// @param fallback Used in place of an empty serial.
/// @return Two or three names; the first is the common name.
std::vector<std::string> CertificateNames(const std::string& hostname,
                                          const std::string& serial,
                                          const std::string& fallback);

/// @brief Words for the questions of a query, for the log.
/// @param data The datagram received.
/// @return Such as "A iot-x.local, PTR _http._tcp.local"; empty if it is not a
/// query.
std::string Questions(std::span<const std::uint8_t> data);

/// @brief Answers a query.
/// @param identity Who is asked about.
/// @param address IPv4 address on the asking interface, first octet highest.
/// @param data The datagram received.
/// @param legacy True if it did not come from port 5353: the asker expects a
/// plain DNS reply to its own port.
/// @param sent If not null, receives the records of the reply in words.
/// @return The reply, or empty if nothing is for us.
std::vector<std::uint8_t> Answer(const Identity& identity,
                                 std::uint32_t address,
                                 std::span<const std::uint8_t> data,
                                 bool legacy, std::string* sent = nullptr);

/// @brief Builds the unasked announcement of every record.
/// @param identity Who announces.
/// @param address IPv4 address on the interface, first octet highest.
/// @param goodbye True to withdraw the records instead.
/// @param sent If not null, receives the records in words.
/// @return The datagram.
std::vector<std::uint8_t> Announcement(const Identity& identity,
                                       std::uint32_t address, bool goodbye,
                                       std::string* sent = nullptr);

}  // namespace iot::mdns

#endif  // ESP32_CORE_MDNS_RESPONDER_H_
