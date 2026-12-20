/// @file
/// @brief The only place Lua files are read or written.
#ifndef ESP32_CORE_CONFIG_LUA_FILE_H_
#define ESP32_CORE_CONFIG_LUA_FILE_H_

#include <optional>
#include <string>

#include "nlohmann/json.hpp"

namespace iot::lua_file {

/// @brief Evaluates a `return {...}` chunk with no libraries available.
/// @param path File to read.
/// @return The table as JSON objects and values, or nullopt on any error.
std::optional<nlohmann::json> Read(const std::string& path);

/// @brief Atomically writes a flat table as `return {...}`, mode 0600.
/// @param path File to replace.
/// @param table JSON object of strings, booleans and integers.
/// @return True on success.
bool WriteTable(const std::string& path, const nlohmann::json& table);

}  // namespace iot::lua_file

#endif  // ESP32_CORE_CONFIG_LUA_FILE_H_
