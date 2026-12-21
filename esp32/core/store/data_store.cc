#include "data_store.h"

#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

namespace iot {

void DataStore::Subscribe(Subscriber subscriber) {
  const std::lock_guard<std::mutex> lock(mutex_);
  subscribers_.push_back(std::move(subscriber));
}

void DataStore::Set(const std::string& key, const nlohmann::json& value,
                    const std::string& error, bool every) {
  bool notify = every;
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    Entry& entry = entries_[key];
    notify = notify || entry.value != value || entry.error != error;
    entry.value = value;
    entry.error = error;
    entry.updated = std::chrono::duration_cast<std::chrono::seconds>(
                        std::chrono::system_clock::now().time_since_epoch())
                        .count();
  }
  // Outside the lock, so a subscriber may read the store.
  if (notify) {
    for (const auto& subscriber : subscribers_) subscriber(key);
  }
}

std::optional<Entry> DataStore::Get(const std::string& key) const {
  const std::lock_guard<std::mutex> lock(mutex_);
  const auto found = entries_.find(key);
  if (found == entries_.end()) return std::nullopt;
  return found->second;
}

}  // namespace iot
