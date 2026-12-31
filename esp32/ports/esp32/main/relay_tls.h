/// @file
/// @brief The relay's connection to the cloud: TLS to port 443, the server
/// verified against ESP-IDF's certificate bundle.
#ifndef ESP32_PORTS_ESP32_MAIN_RELAY_TLS_H_
#define ESP32_PORTS_ESP32_MAIN_RELAY_TLS_H_

#include <chrono>
#include <memory>
#include <string>

#include "stream.h"

namespace iot::esp32_port {

/// @brief Connects and completes the handshake; blocks for at most about 30 s.
/// @param host Name to connect to and to find in the certificate.
/// @param stall How long a write may make no progress before it fails.
/// @return A stream whose Read() does not block, or null.
std::unique_ptr<posix_port::Stream> DialTls(const std::string& host,
                                            std::chrono::seconds stall);

}  // namespace iot::esp32_port

#endif  // ESP32_PORTS_ESP32_MAIN_RELAY_TLS_H_
