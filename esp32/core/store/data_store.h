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
#include <variant>
#include <vector>

#include "nlohmann/json.hpp"

namespace iot {

/// @brief A published value.
struct Entry {
  nlohmann::json value;     ///< String, boolean or number.
  std::string error;        ///< Why the value is not good; empty if it is.
  std::int64_t updated{0};  ///< Unix time of the last publish.
};

/// @brief A scalar to publish: the kinds Entry holds.
struct Value : std::variant<bool, std::int64_t, double, std::string> {
  using variant::variant;
};

/// @brief Converts a Value to the JSON scalar it holds (nlohmann hook).
/// @param json Receives the scalar.
/// @param value Value to convert.
// NOLINTNEXTLINE(readability-identifier-naming): nlohmann finds this name.
void to_json(nlohmann::json& json, const Value& value);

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

  /// @brief Publishes several values at once: readers see all of them or none,
  /// and they share one timestamp. Subscribers hear of each changed key, in
  /// key order, after all are written. Errors are cleared.
  /// @param values New value for each key.
  void Set(const std::map<std::string, Value>& values);

  /// @brief Reads one entry.
  /// @param key Key name.
  /// @return The entry, or nullopt if never published.
  std::optional<Entry> Get(const std::string& key) const;

 private:
  // Stores one entry, mutex_ held; true if its value or error changed.
  bool Write(const std::string& key, const nlohmann::json& value,
             const std::string& error, std::int64_t now);
  void Notify(const std::string& key) const;

  mutable std::mutex mutex_;
  std::map<std::string, Entry> entries_;
  std::vector<Subscriber> subscribers_;
};

}  // namespace iot

#endif  // ESP32_CORE_STORE_DATA_STORE_H_
