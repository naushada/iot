#include "storage_reader.h"

#include <esp_app_desc.h>
#include <esp_flash.h>
#include <esp_image_format.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_spiffs.h>
#include <nvs.h>

#include <algorithm>
#include <cstdint>
#include <string>

namespace iot::esp32_port {
namespace {

constexpr std::size_t kNvsEntryBytes = 32;

// The UI partition of the running slot, or of the other one.
std::string WebLabel(bool running) {
  const esp_partition_t* slot = esp_ota_get_running_partition();
  const bool second = slot->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1;
  return second == running ? "www_1" : "www_0";
}

std::optional<std::size_t> SpiffsUsed(const char* label) {
  std::size_t total = 0;
  std::size_t used = 0;
  if (esp_spiffs_info(label, &total, &used) != ESP_OK) return std::nullopt;
  return used;
}

// An app slot's image: its length and version. An erased slot holds nothing.
void ReadImage(const esp_partition_t* slot, storage::Partition* out) {
  std::uint8_t magic = 0;
  if (esp_partition_read(slot, 0, &magic, sizeof magic) != ESP_OK) return;
  if (magic != ESP_IMAGE_HEADER_MAGIC) {
    out->used = 0;
    return;
  }
  const esp_partition_pos_t position = {slot->address, slot->size};
  esp_image_metadata_t image = {};
  if (esp_image_get_metadata(&position, &image) == ESP_OK) {
    out->used = image.image_len;
  }
  esp_app_desc_t description = {};
  if (esp_ota_get_partition_description(slot, &description) == ESP_OK) {
    out->version = description.version;
  }
}

storage::Partition Describe(const esp_partition_t* partition,
                            std::optional<std::size_t> spare_web) {
  storage::Partition out;
  out.name = partition->label;
  out.group = "system";
  out.offset = partition->address;
  out.size = partition->size;
  if (partition->type == ESP_PARTITION_TYPE_APP) {
    out.group = "firmware";
    out.running = out.name == esp_ota_get_running_partition()->label;
    ReadImage(partition, &out);
  } else if (out.name == WebLabel(true)) {
    out.group = "web";
    out.running = true;
    out.used = SpiffsUsed(partition->label);
  } else if (out.name == WebLabel(false)) {
    out.group = "web";
    out.used = spare_web;
  } else if (partition->subtype == ESP_PARTITION_SUBTYPE_DATA_SPIFFS) {
    out.used = SpiffsUsed(partition->label);
  } else if (partition->subtype == ESP_PARTITION_SUBTYPE_DATA_NVS) {
    nvs_stats_t stats = {};
    if (nvs_get_stats(partition->label, &stats) == ESP_OK) {
      out.used = stats.used_entries * kNvsEntryBytes;
    }
  }
  return out;
}

}  // namespace

std::optional<std::size_t> MeasureSpareWeb() {
  const std::string label = WebLabel(false);
  esp_vfs_spiffs_conf_t conf = {};
  conf.base_path = "/spare";
  conf.partition_label = label.c_str();
  conf.max_files = 1;
  conf.format_if_mount_failed = false;  // Never touch what is there.
  if (esp_vfs_spiffs_register(&conf) != ESP_OK) return std::nullopt;
  const std::optional<std::size_t> used = SpiffsUsed(label.c_str());
  esp_vfs_spiffs_unregister(label.c_str());
  return used;
}

storage::Storage ReadStorage(std::optional<std::size_t> spare_web) {
  storage::Storage storage;
  std::uint32_t flash = 0;
  if (esp_flash_get_size(nullptr, &flash) == ESP_OK) storage.flash = flash;
  for (esp_partition_iterator_t it = esp_partition_find(
           ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, nullptr);
       it != nullptr; it = esp_partition_next(it)) {
    storage.partitions.push_back(Describe(esp_partition_get(it), spare_web));
  }
  std::sort(storage.partitions.begin(), storage.partitions.end(),
            [](const storage::Partition& a, const storage::Partition& b) {
              return a.offset < b.offset;
            });
  return storage;
}

}  // namespace iot::esp32_port
