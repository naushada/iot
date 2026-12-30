#include "runner_config.h"

#include <chrono>
#include <cstdint>
#include <string>

#include "identity.h"
#include "users.h"

namespace iot {

void SetRunnerValidators(ConfigService* config) {
  config->SetValidator("iot.nat.keepalive", [](const nlohmann::json& value) {
    const auto seconds = value.get<std::int64_t>();
    return seconds >= 0 && seconds <= 3600
               ? std::string()
               : std::string("0 to 3600 seconds; 0 sends no pings");
  });
}

RunnerConfig RunnerConfigFrom(const ConfigService& config,
                              const std::string& version,
                              const LocalAddressFn& local_address) {
  const auto text = [&config](const char* key) {
    return config.Value(key).get<std::string>();
  };
  RunnerConfig out;
  out.device.serial = text("iot.serial");
  out.device.bs_uri = text("iot.bs.uri");
  out.device.bs_psk = HexToBytes(text("iot.bs.psk.key")).value_or("");
  if (config.Value("iot.bs.psk.override") == true) {
    out.device.bs_identity = text("iot.bs.psk.identity");
  }
  out.device.version = version;
  out.device.keepalive = std::chrono::seconds(
      config.Value("iot.nat.keepalive").get<std::int64_t>());
  if (const auto uri = ParseCoapsUri(out.device.bs_uri)) {
    out.device.lan_ip = local_address(uri->host, uri->port);
  }
  out.relay_enabled = config.Value("iot.relay.enable") == true;
  out.default_password = users::Verify(config, "admin", "admin") != Role::kNone;
  return out;
}

}  // namespace iot
