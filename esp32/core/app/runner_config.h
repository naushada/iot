/// @file
/// @brief Builds the client's configuration from the stored config keys. Shared
/// by the Linux core and the ESP32 firmware.
#ifndef ESP32_CORE_APP_RUNNER_CONFIG_H_
#define ESP32_CORE_APP_RUNNER_CONFIG_H_

#include <cstdint>
#include <functional>
#include <string>

#include "config_service.h"
#include "device_runner.h"

namespace iot {

/// Finds the local address used to reach a host: the platform's socket layer.
using LocalAddressFn =
    std::function<std::string(const std::string& host, std::uint16_t port)>;

/// @brief Refuses an iot.nat.keepalive outside 0 to 3600 seconds.
/// @param config The config store.
void SetRunnerValidators(ConfigService* config);

/// @brief Reads iot.serial, iot.bs.* and the firmware version into a client
/// configuration.
/// @param config The config store.
/// @param version Firmware version to report.
/// @param local_address Finds the device's address towards the bootstrap
/// server.
/// @return The configuration; fields stay empty while a key is unset.
RunnerConfig RunnerConfigFrom(const ConfigService& config,
                              const std::string& version,
                              const LocalAddressFn& local_address);

}  // namespace iot

#endif  // ESP32_CORE_APP_RUNNER_CONFIG_H_
