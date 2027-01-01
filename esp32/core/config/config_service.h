/// @file
/// @brief Config and state containers with per-key access (docs/03-config.md).
#ifndef ESP32_CORE_CONFIG_CONFIG_SERVICE_H_
#define ESP32_CORE_CONFIG_CONFIG_SERVICE_H_

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "data_store.h"
#include "nlohmann/json.hpp"

namespace iot {

/// @brief Roles in ascending order of rights.
enum class Role { kNone, kViewer, kEngineer, kAdmin };

/// @brief Parses a role token.
/// @param text "admin", "engineer" or "viewer".
/// @return The role, or kNone for anything else.
Role ParseRole(const std::string& text);

/// @brief Names a role.
/// @param role The role.
/// @return Its token, or "-" for kNone.
std::string RoleName(Role role);

/// @brief Outcome of a change request; values are line-protocol status codes.
struct Result {
  /// Line-protocol status code.
  int status{204};
  /// Empty on success.
  std::string error;
};

/// @brief Owns the schema and the stored config, and publishes state.
/// Called from one thread; other threads read the DataStore.
class ConfigService {
 public:
  /// @brief Binds to the store; call Load() before anything else.
  /// @param store Receives state; must outlive this object.
  /// @param saved_path Lua file for changed values.
  ConfigService(DataStore* store, std::string saved_path);

  /// Returns an error text for a value the key must not take, else empty.
  using Validator = std::function<std::string(const nlohmann::json&)>;

  /// @brief Adds a check run after the type check, when a key is set and when
  /// saved values are loaded. Register before Load().
  /// @param key Config key.
  /// @param validator The check.
  void SetValidator(const std::string& key, Validator validator);

  /// @brief Loads the schema and saved values and publishes every mirror.
  ///
  /// Saved entries this firmware does not know or accept are written back
  /// unchanged on every save, so newer firmware finds them after a rollback.
  /// A schema key with `was = "old.key"` takes the old key's saved value when
  /// it has none of its own.
  /// @param schema_path The schema Lua file.
  /// @return False if the schema cannot be read.
  bool Load(const std::string& schema_path);

  /// @brief Changes several keys, all or nothing.
  /// @param values Object of key to new value.
  /// @param role Caller's role.
  /// @return 202 on success, else 400, 403, 404 or 500.
  Result Set(const nlohmann::json& values, Role role);

  /// @brief Returns a key to its default.
  /// @param key Key name.
  /// @param role Caller's role.
  /// @return 204 on success, else 403, 404 or 500.
  Result Reset(const std::string& key, Role role);

  /// @brief Returns every key to its default, without role checks.
  void FactoryReset();

  /// @brief Reads the effective value, including secrets. Firmware use only.
  /// @param key A config key.
  /// @return The value, or null for an unknown key.
  nlohmann::json Value(const std::string& key) const;

  /// @brief Reads a config entry as shown to a client.
  /// @param key A config key.
  /// @return {"value":..} or, for secrets, {"set":..}; nullopt if unknown.
  std::optional<nlohmann::json> ConfigEntry(const std::string& key) const;

  /// @brief Reads a state entry as shown to a client.
  /// @param key A state key.
  /// @return The entry, or nullopt if unknown or never published.
  std::optional<nlohmann::json> StateEntry(const std::string& key) const;

  /// @brief Lists keys.
  /// @param state True for the state container, false for config.
  /// @return Key names in order.
  std::vector<std::string> Keys(bool state) const;

 private:
  Result Check(const std::string& key, const nlohmann::json& value,
               Role role) const;
  bool Save() const;
  void Mirror(const std::string& key);

  DataStore* store_;
  std::string saved_path_;
  nlohmann::json schema_;
  nlohmann::json saved_ = nlohmann::json::object();
  /// Saved entries not in use: unknown here, or not accepted.
  nlohmann::json kept_ = nlohmann::json::object();
  std::map<std::string, Validator> validators_;
};

}  // namespace iot

#endif  // ESP32_CORE_CONFIG_CONFIG_SERVICE_H_
