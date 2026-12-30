/// @file
/// @brief What the flash holds, partition by partition. A port reads the
/// figures; the core serves them (GET /v1/storage).
#ifndef ESP32_CORE_STORAGE_STORAGE_H_
#define ESP32_CORE_STORAGE_STORAGE_H_

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

namespace iot::storage {

/// @brief One partition of the flash.
struct Partition {
  std::string name;                 ///< Label, such as "ota_0".
  std::string group;                ///< "firmware", "web" or "system".
  std::size_t offset{0};            ///< Start, in bytes.
  std::size_t size{0};              ///< Length, in bytes.
  std::optional<std::size_t> used;  ///< Occupied bytes; unset if unknown.
  bool running{false};              ///< In use by the running firmware.
  std::string version;              ///< Firmware version held, if any.
};

/// @brief The whole flash.
struct Storage {
  std::size_t flash{0};               ///< Size of the chip, in bytes.
  std::vector<Partition> partitions;  ///< In the order they are on the chip.
};

/// Reads the flash as it is now.
using Reader = std::function<Storage()>;

/// @brief Describes the flash for the web UI.
/// @param storage What was read.
/// @return "flash" and "partitions"; "used" and "version" are left out of a
/// partition when unknown.
nlohmann::json ToJson(const Storage& storage);

}  // namespace iot::storage

#endif  // ESP32_CORE_STORAGE_STORAGE_H_
