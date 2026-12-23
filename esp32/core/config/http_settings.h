/// @file
/// @brief The web server's settings: http.secure, http.port, https.port and
/// the check on http.access.
#ifndef ESP32_CORE_CONFIG_HTTP_SETTINGS_H_
#define ESP32_CORE_CONFIG_HTTP_SETTINGS_H_

#include <cstdint>

#include "config_service.h"

namespace iot {

/// How the web server listens. Read once, at start.
struct HttpSettings {
  bool secure{false};             ///< HTTPS, with plain HTTP redirecting.
  std::uint16_t port{80};         ///< Plain HTTP port.
  std::uint16_t https_port{443};  ///< HTTPS port, used when secure.
};

/// @brief Registers the checks on the web server's keys. Call before Load().
/// @param config Receives the validators.
/// @param https_supported False on hardware without HTTPS: http.secure is then
/// refused.
void SetHttpValidators(ConfigService* config, bool https_supported);

/// @brief Reads the listening settings.
/// @param config A loaded configuration.
/// @return The settings.
HttpSettings ReadHttpSettings(const ConfigService& config);

}  // namespace iot

#endif  // ESP32_CORE_CONFIG_HTTP_SETTINGS_H_
