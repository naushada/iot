#include "config_service.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "log.h"
#include "lua_file.h"

namespace iot {
namespace {

constexpr std::size_t kMaxText = 4096;

bool TypeMatches(const std::string& type, const nlohmann::json& value) {
  if (type == "boolean") return value.is_boolean();
  if (type == "integer") return value.is_number_integer();
  return value.is_string() &&
         value.get_ref<const std::string&>().size() <= kMaxText;
}

}  // namespace

Role ParseRole(const std::string& text) {
  if (text == "admin") return Role::kAdmin;
  if (text == "engineer") return Role::kEngineer;
  if (text == "viewer") return Role::kViewer;
  return Role::kNone;
}

std::string RoleName(Role role) {
  switch (role) {
    case Role::kAdmin:
      return "admin";
    case Role::kEngineer:
      return "engineer";
    case Role::kViewer:
      return "viewer";
    case Role::kNone:
      break;
  }
  return "-";
}

ConfigService::ConfigService(DataStore* store, std::string saved_path)
    : store_(store), saved_path_(std::move(saved_path)) {}

void ConfigService::SetValidator(const std::string& key, Validator validator) {
  validators_[key] = std::move(validator);
}

bool ConfigService::Load(const std::string& schema_path) {
  auto schema = lua_file::Read(schema_path);
  if (!schema || !schema->contains("config") || !schema->contains("state")) {
    return false;
  }
  schema_ = std::move(*schema);
  if (const auto saved = lua_file::Read(saved_path_)) {
    for (const auto& [key, value] : saved->items()) {
      // A value the current schema does not accept falls back to default,
      // and stays in the file. Only what WriteTable can write is kept.
      if (Check(key, value, Role::kAdmin).status == 202) {
        saved_[key] = value;
      } else if (value.is_string() || value.is_boolean() ||
                 value.is_number_integer()) {
        kept_[key] = value;
      }
    }
    for (const auto& [key, entry] : schema_["config"].items()) {
      const std::string was = entry.value("was", std::string());
      if (was.empty() || saved->contains(key) || !saved->contains(was)) {
        continue;
      }
      const auto& value = (*saved)[was];
      if (Check(key, value, Role::kAdmin).status == 202) saved_[key] = value;
    }
  }
  for (const auto& key : Keys(false)) Mirror(key);
  return true;
}

nlohmann::json ConfigService::Value(const std::string& key) const {
  const auto entry = schema_["config"].find(key);
  if (entry == schema_["config"].end()) return nullptr;
  const auto saved = saved_.find(key);
  if (saved != saved_.end()) return *saved;
  return entry->value("default", nlohmann::json(""));
}

void ConfigService::Mirror(const std::string& key) {
  const auto value = Value(key);
  if (schema_["config"][key].value("secret", false)) {
    store_->Set(key, nlohmann::json{{"set", value != ""}});
  } else {
    store_->Set(key, value);
  }
}

Result ConfigService::Check(const std::string& key, const nlohmann::json& value,
                            Role role) const {
  const auto entry = schema_["config"].find(key);
  if (entry == schema_["config"].end()) return {404, "unknown key " + key};
  if (role < ParseRole(entry->value("access", std::string("admin")))) {
    return {403, "role may not change " + key};
  }
  if (!TypeMatches(entry->value("type", std::string("string")), value)) {
    return {400, "wrong type for " + key};
  }
  const auto validator = validators_.find(key);
  if (validator != validators_.end()) {
    const std::string error = validator->second(value);
    if (!error.empty()) return {400, error};
  }
  return {202, ""};
}

bool ConfigService::Save() const {
  nlohmann::json table = kept_;
  table.update(saved_);  // A value in use replaces a kept one.
  if (lua_file::WriteTable(saved_path_, table)) return true;
  Log("config: cannot write " + saved_path_);
  return false;
}

Result ConfigService::Set(const nlohmann::json& values, Role role) {
  if (!values.is_object() || values.empty()) return {400, "expected object"};
  for (const auto& [key, value] : values.items()) {
    const Result result = Check(key, value, role);
    if (result.status != 202) return result;
  }
  const auto before = saved_;
  for (const auto& [key, value] : values.items()) saved_[key] = value;
  if (!Save()) {
    saved_ = before;
    return {500, "cannot store config"};
  }
  for (const auto& [key, value] : values.items()) {
    static_cast<void>(value);
    Log("config: " + key + " changed by " + RoleName(role));
    Mirror(key);
  }
  return {202, ""};
}

Result ConfigService::Reset(const std::string& key, Role role) {
  const auto entry = schema_["config"].find(key);
  if (entry == schema_["config"].end()) return {404, "unknown key " + key};
  if (role < ParseRole(entry->value("access", std::string("admin")))) {
    return {403, "role may not change " + key};
  }
  saved_.erase(key);
  kept_.erase(key);
  // Or the old name's value would come back at the next start.
  kept_.erase(entry->value("was", std::string()));
  if (!Save()) return {500, "cannot store config"};
  Mirror(key);
  return {204, ""};
}

void ConfigService::FactoryReset() {
  saved_ = nlohmann::json::object();
  kept_ = nlohmann::json::object();
  static_cast<void>(Save());
  for (const auto& key : Keys(false)) Mirror(key);
  Log("config: factory reset");
}

std::optional<nlohmann::json> ConfigService::ConfigEntry(
    const std::string& key) const {
  const auto entry = schema_["config"].find(key);
  if (entry == schema_["config"].end()) return std::nullopt;
  if (entry->value("secret", false)) {
    return nlohmann::json{{"set", Value(key) != ""}};
  }
  return nlohmann::json{{"value", Value(key)}};
}

std::optional<nlohmann::json> ConfigService::StateEntry(
    const std::string& key) const {
  const auto entry = schema_["state"].find(key);
  if (entry == schema_["state"].end()) return std::nullopt;
  const auto stored = store_->Get(key);
  if (!stored) return std::nullopt;
  nlohmann::json out;
  if (entry->value("secret", false)) {
    out = stored->value;  // Already only {"set":..}.
  } else {
    out["value"] = stored->value;
  }
  out["updated"] = stored->updated;
  if (!stored->error.empty()) out["error"] = stored->error;
  return out;
}

std::vector<std::string> ConfigService::Keys(bool state) const {
  std::vector<std::string> keys;
  for (const auto& [key, value] : schema_[state ? "state" : "config"].items()) {
    static_cast<void>(value);
    keys.push_back(key);
  }
  return keys;
}

}  // namespace iot
