/// @file
/// @brief Writes an update to the ESP32-S3's spare slot and its UI partition,
/// and confirms or undoes a new image.
#ifndef ESP32_PORTS_ESP32_MAIN_OTA_TARGET_H_
#define ESP32_PORTS_ESP32_MAIN_OTA_TARGET_H_

#include <esp_ota_ops.h>
#include <esp_partition.h>

#include <cstddef>
#include <string_view>

#include "update_package.h"
#include "update_service.h"

namespace iot::esp32_port {

/// @brief The spare slot. Use from one task.
class OtaTarget : public ota::UpdateTarget {
 public:
  std::size_t Capacity(ota::Part part) const override;
  bool Begin(ota::Part part, std::size_t size) override;
  bool Write(ota::Part part, std::string_view data) override;
  bool End(ota::Part part) override;
  bool Select() override;

  /// @brief Whether an update has written the spare UI partition.
  /// @return True once it has.
  bool web_written() const { return web_written_ > 0; }

 private:
  esp_ota_handle_t handle_{0};
  bool open_{false};
  std::size_t web_written_{0};
  std::size_t web_erased_{0};
};

/// @brief Reads what the slots hold.
/// @return The state.
ota::SlotStatus ReadSlots();

/// @brief Keeps the running image: the bootloader no longer rolls it back.
void ConfirmImage();

/// @brief Gives the running image up and starts the previous one.
void RollBack();

}  // namespace iot::esp32_port

#endif  // ESP32_PORTS_ESP32_MAIN_OTA_TARGET_H_
