#include "storage.h"

#include <utility>

namespace iot::storage {

nlohmann::json ToJson(const Storage& storage) {
  nlohmann::json partitions = nlohmann::json::array();
  for (const Partition& partition : storage.partitions) {
    nlohmann::json entry = {{"name", partition.name},
                            {"group", partition.group},
                            {"offset", partition.offset},
                            {"size", partition.size},
                            {"running", partition.running}};
    if (partition.used) entry["used"] = *partition.used;
    if (!partition.version.empty()) entry["version"] = partition.version;
    partitions.push_back(std::move(entry));
  }
  return {{"flash", storage.flash}, {"partitions", std::move(partitions)}};
}

}  // namespace iot::storage
