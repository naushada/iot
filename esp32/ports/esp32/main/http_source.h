/// @file
/// @brief The update download: HTTP or HTTPS, the server verified against
/// ESP-IDF's certificate bundle, redirects followed.
#ifndef ESP32_PORTS_ESP32_MAIN_HTTP_SOURCE_H_
#define ESP32_PORTS_ESP32_MAIN_HTTP_SOURCE_H_

#include <cstddef>
#include <memory>
#include <string>

#include "cloud_update.h"

namespace iot::esp32_port {

/// @brief Sends a GET and reads up to the body.
/// @param url The address.
/// @param offset First byte wanted; above 0 a Range header asks for it.
/// @return The reply, or null without a connection.
std::unique_ptr<ota::Source> FetchHttp(const std::string& url,
                                       std::size_t offset);

}  // namespace iot::esp32_port

#endif  // ESP32_PORTS_ESP32_MAIN_HTTP_SOURCE_H_
