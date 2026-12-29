#include "radio_settings.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace iot {
namespace {

// What esp_wifi_set_max_tx_power() takes, in whole dBm.
constexpr std::int64_t kMinPower = 2;
constexpr std::int64_t kMaxPower = 20;
// 14 is for Japan's 802.11b only and is left out.
constexpr std::int64_t kMaxChannel = 13;
// What esp_wifi_set_country_code() takes (ESP-IDF 5.4, esp_wifi.h).
constexpr std::array<std::string_view, 45> kCountries = {
    "01", "AT", "AU", "BE", "BG", "BR", "CA", "CH", "CN", "CY", "CZ", "DE",
    "DK", "EE", "ES", "FI", "FR", "GB", "GR", "HK", "HR", "HU", "IE", "IN",
    "IS", "IT", "JP", "KR", "LI", "LT", "LU", "LV", "MT", "MX", "NL", "NO",
    "NZ", "PL", "PT", "RO", "SE", "SI", "SK", "TW", "US"};
// Those with channels 1 to 11 only, and world safe mode.
constexpr std::array<std::string_view, 5> kElevenChannels = {"01", "CA", "MX",
                                                             "TW", "US"};

}  // namespace

int MaxApChannel(const std::string& country) {
  const bool eleven = std::find(kElevenChannels.begin(), kElevenChannels.end(),
                                country) != kElevenChannels.end();
  return eleven ? 11 : 13;
}

void SetRadioValidators(ConfigService* config) {
  config->SetValidator("wifi.country", [](const nlohmann::json& value) {
    const auto country = value.get<std::string>();
    if (std::find(kCountries.begin(), kCountries.end(), country) !=
        kCountries.end()) {
      return std::string();
    }
    return std::string("not a supported country code");
  });
  config->SetValidator("wifi.tx.power", [](const nlohmann::json& value) {
    const auto dbm = value.get<std::int64_t>();
    if (dbm >= kMinPower && dbm <= kMaxPower) return std::string();
    return std::string("transmit power is 2 to 20 dBm");
  });
  config->SetValidator("wifi.ap.channel", [](const nlohmann::json& value) {
    const auto channel = value.get<std::int64_t>();
    if (channel >= 0 && channel <= kMaxChannel) return std::string();
    return std::string("a channel is 1 to 13, or 0 for automatic");
  });
}

RadioSettings ReadRadioSettings(const ConfigService& config) {
  RadioSettings settings;
  if (const auto country = config.Value("wifi.country"); country.is_string()) {
    settings.country = country.get<std::string>();
  }
  const auto number = [&config](const char* key, int fallback) {
    const auto value = config.Value(key);
    return value.is_number_integer() ? value.get<int>() : fallback;
  };
  settings.tx_power_dbm = number("wifi.tx.power", settings.tx_power_dbm);
  settings.ap_channel = number("wifi.ap.channel", settings.ap_channel);
  return settings;
}

}  // namespace iot
