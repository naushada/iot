#include "data_store.h"

#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace iot {

namespace {

std::int64_t UnixNow() {
  return std::chrono::duration_cast<std::chrono::seconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

}  // namespace

void to_json(nlohmann::json& json, const Value& value) {
  // The base is visited: C++17 does not promise visit() on a derived type.
  std::visit([&json](const auto& held) { json = held; },
             static_cast<const Value::variant&>(value));
}

void DataStore::Subscribe(Subscriber subscriber) {
  const std::lock_guard<std::mutex> lock(mutex_);
  subscribers_.push_back(std::move(subscriber));
}

void DataStore::Set(const std::string& key, const nlohmann::json& value,
                    const std::string& error, bool every) {
  bool changed = false;
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    changed = Write(key, value, error, UnixNow());
  }
  // Outside the lock, so a subscriber may read the store.
  if (changed || every) Notify(key);
}

void DataStore::Set(const std::map<std::string, Value>& values) {
  std::vector<std::string> changed;
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    const std::int64_t now = UnixNow();
    for (const auto& [key, value] : values) {
      if (Write(key, value, "", now)) changed.push_back(key);
    }
  }
  for (const auto& key : changed) Notify(key);
}

bool DataStore::Write(const std::string& key, const nlohmann::json& value,
                      const std::string& error, std::int64_t now) {
  Entry& entry = entries_[key];
  const bool changed = entry.value != value || entry.error != error;
  entry.value = value;
  entry.error = error;
  entry.updated = now;
  return changed;
}

void DataStore::Notify(const std::string& key) const {
  for (const auto& subscriber : subscribers_) subscriber(key);
}

std::optional<Entry> DataStore::Get(const std::string& key) const {
  const std::lock_guard<std::mutex> lock(mutex_);
  const auto found = entries_.find(key);
  if (found == entries_.end()) return std::nullopt;
  return found->second;
}

}  // namespace iot
