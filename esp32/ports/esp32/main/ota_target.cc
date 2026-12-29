#include "ota_target.h"

#include <esp_app_desc.h>
#include <esp_log.h>

#include <algorithm>
#include <string>

namespace iot::esp32_port {
namespace {

constexpr char kTag[] = "ota";

const esp_partition_t* Spare() {
  return esp_ota_get_next_update_partition(nullptr);
}

// The UI partition that goes with the spare slot (partitions_s3.csv).
const esp_partition_t* SpareWeb() {
  const esp_partition_t* spare = Spare();
  if (spare == nullptr) return nullptr;
  return esp_partition_find_first(
      ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS,
      spare->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1 ? "www_1" : "www_0");
}

bool Ok(esp_err_t err, const char* what) {
  if (err == ESP_OK) return true;
  ESP_LOGE(kTag, "%s: %s", what, esp_err_to_name(err));
  return false;
}

}  // namespace

std::size_t OtaTarget::Capacity(ota::Part part) const {
  const esp_partition_t* partition =
      part == ota::Part::kFirmware ? Spare() : SpareWeb();
  return partition == nullptr ? 0 : partition->size;
}

bool OtaTarget::Begin(ota::Part part, std::size_t /*size*/) {
  if (part == ota::Part::kWeb) {
    web_written_ = 0;
    web_erased_ = 0;
    return SpareWeb() != nullptr;
  }
  if (open_) esp_ota_abort(handle_);  // An upload that was given up.
  // Erases as it goes: erasing a whole slot first would stall the server.
  open_ =
      Ok(esp_ota_begin(Spare(), OTA_WITH_SEQUENTIAL_WRITES, &handle_), "begin");
  return open_;
}

bool OtaTarget::Write(ota::Part part, std::string_view data) {
  if (part == ota::Part::kFirmware) {
    return open_ &&
           Ok(esp_ota_write(handle_, data.data(), data.size()), "write");
  }
  const esp_partition_t* web = SpareWeb();
  if (web == nullptr) return false;
  const std::size_t end = web_written_ + data.size();
  if (end > web_erased_) {
    const std::size_t sector = web->erase_size;
    const std::size_t upto = (end + sector - 1) / sector * sector;
    if (!Ok(esp_partition_erase_range(web, web_erased_, upto - web_erased_),
            "erase")) {
      return false;
    }
    web_erased_ = upto;
  }
  if (!Ok(esp_partition_write(web, web_written_, data.data(), data.size()),
          "write ui")) {
    return false;
  }
  web_written_ = end;
  return true;
}

bool OtaTarget::End(ota::Part part) {
  if (part == ota::Part::kWeb) return true;
  if (!open_) return false;
  open_ = false;
  return Ok(esp_ota_end(handle_), "end");  // Checks the image itself.
}

bool OtaTarget::Select() {
  return Ok(esp_ota_set_boot_partition(Spare()), "select");
}

ota::SlotStatus ReadSlots() {
  ota::SlotStatus status;
  const esp_partition_t* running = esp_ota_get_running_partition();
  status.running = running->label;
  esp_ota_img_states_t state = ESP_OTA_IMG_UNDEFINED;
  status.pending = esp_ota_get_state_partition(running, &state) == ESP_OK &&
                   state == ESP_OTA_IMG_PENDING_VERIFY;
  esp_app_desc_t description = {};
  if (const esp_partition_t* other = Spare();
      other != nullptr &&
      esp_ota_get_partition_description(other, &description) == ESP_OK) {
    status.other_version = description.version;
  }
  status.rolled_back = esp_ota_get_last_invalid_partition() != nullptr;
  return status;
}

void ConfirmImage() {
  if (Ok(esp_ota_mark_app_valid_cancel_rollback(), "confirm")) {
    ESP_LOGI(kTag, "new image confirmed");
  }
}

void RollBack() {
  ESP_LOGE(kTag, "new image not confirmed: going back");
  esp_ota_mark_app_invalid_rollback_and_reboot();
}

}  // namespace iot::esp32_port
