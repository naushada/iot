#include "http_settings.h"

#include <string>

#include "ui_access.h"

namespace iot {
namespace {

std::string PortError(const nlohmann::json& value) {
  const auto port = value.get<std::int64_t>();
  if (port >= 1 && port <= 65535) {
    return {};
  }
  return "a port is 1 to 65535";
}

}  // namespace

void SetHttpValidators(ConfigService* config, bool https_supported) {
  config->SetValidator("http.access", [](const nlohmann::json& value) {
    return UiAccessError(value.get<std::string>());
  });
  config->SetValidator("http.port", PortError);
  config->SetValidator("https.port", PortError);
  config->SetValidator("http.secure",
                       [https_supported](const nlohmann::json& value) {
                         if (https_supported || !value.get<bool>()) {
                           return std::string();
                         }
                         return std::string("this hardware has no HTTPS");
                       });
}

HttpSettings ReadHttpSettings(const ConfigService& config) {
  HttpSettings settings;
  settings.secure = config.Value("http.secure") == true;
  const auto port = [&config](const char* key, std::uint16_t fallback) {
    const auto value = config.Value(key);
    return value.is_number_integer() ? value.get<std::uint16_t>() : fallback;
  };
  settings.port = port("http.port", settings.port);
  settings.https_port = port("https.port", settings.https_port);
  return settings;
}

}  // namespace iot
