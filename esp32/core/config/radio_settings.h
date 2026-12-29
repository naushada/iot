/// @file
/// @brief The radio's settings: wifi.tx.power and wifi.ap.channel.
#ifndef ESP32_CORE_CONFIG_RADIO_SETTINGS_H_
#define ESP32_CORE_CONFIG_RADIO_SETTINGS_H_

#include <string>

#include "config_service.h"

namespace iot {

/// What the radio is told. The defaults are the Wi-Fi stack's own behaviour.
struct RadioSettings {
  std::string country{"01"};  ///< wifi.country; "01" is world safe mode.
  int tx_power_dbm{20};  ///< Highest transmit power, station and access point.
  int ap_channel{0};     ///< Access point channel; 0 leaves it to the stack.
};

/// @brief The highest access point channel a country is offered.
/// @param country A code wifi.country accepts.
/// @return 11 or 13.
int MaxApChannel(const std::string& country);

/// @brief Registers the checks on the radio's keys. Call before Load().
/// @param config Receives the validators.
void SetRadioValidators(ConfigService* config);

/// @brief Reads the radio settings.
/// @param config A loaded configuration.
/// @return The settings.
RadioSettings ReadRadioSettings(const ConfigService& config);

}  // namespace iot

#endif  // ESP32_CORE_CONFIG_RADIO_SETTINGS_H_
