/// @file
/// @brief Reads how the ESP32-S3's flash is divided and how full each part is.
#ifndef ESP32_PORTS_ESP32_MAIN_STORAGE_READER_H_
#define ESP32_PORTS_ESP32_MAIN_STORAGE_READER_H_

#include <cstddef>
#include <optional>

#include "storage.h"

namespace iot::esp32_port {

/// @brief Measures the UI partition that goes with the spare slot, by mounting
/// it for a moment. Call once at start, before any update can write it.
/// @return Occupied bytes, or unset if it cannot be mounted.
std::optional<std::size_t> MeasureSpareWeb();

/// @brief Reads the partitions. Call from the task that runs updates.
/// @param spare_web Occupied bytes of the spare UI partition, or unset if
/// unknown or since rewritten.
/// @return The flash as it is now.
storage::Storage ReadStorage(std::optional<std::size_t> spare_web);

}  // namespace iot::esp32_port

#endif  // ESP32_PORTS_ESP32_MAIN_STORAGE_READER_H_
