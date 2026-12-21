/// @file
/// @brief In-process publish/subscribe store that stands in for ds-server.
#ifndef ESP32_CORE_STORE_DATA_STORE_H_
#define ESP32_CORE_STORE_DATA_STORE_H_

#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

namespace iot {

/// @brief A published value.
struct Entry {
  nlohmann::json value;     ///< String, boolean or number.
  std::string error;        ///< Why the value is not good; empty if it is.
  std::int64_t updated{0};  ///< Unix time of the last publish.
};

/// @brief Thread-safe map of key to Entry with change notification.
class DataStore {
 public:
  /// Told the key that was published. Runs on the publisher's thread.
  using Subscriber = std::function<void(const std::string&)>;

  /// @brief Adds a subscriber; do this before publishers start.
  /// @param subscriber Called after each notification-worthy publish.
  void Subscribe(Subscriber subscriber);

  /// @brief Publishes a value. Subscribers hear of changes, or of every
  /// publish when `every` is set.
  /// @param key Key name.
  /// @param value New value.
  /// @param error Optional error text.
  /// @param every True for periodic readings.
  void Set(const std::string& key, const nlohmann::json& value,
           const std::string& error = "", bool every = false);

  /// @brief Reads one entry.
  /// @param key Key name.
  /// @return The entry, or nullopt if never published.
  std::optional<Entry> Get(const std::string& key) const;

 private:
  mutable std::mutex mutex_;
  std::map<std::string, Entry> entries_;
  std::vector<Subscriber> subscribers_;
};

}  // namespace iot

#endif  // ESP32_CORE_STORE_DATA_STORE_H_
