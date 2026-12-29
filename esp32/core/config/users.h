/// @file
/// @brief User accounts kept in the auth.users.* config keys, hashed with
/// SHA-256.
#ifndef ESP32_CORE_CONFIG_USERS_H_
#define ESP32_CORE_CONFIG_USERS_H_

#include <string>

#include "config_service.h"
#include "nlohmann/json.hpp"

namespace iot::users {

/// @brief Checks a login.
/// @param config Holds the accounts.
/// @param user User name.
/// @param password Plain text.
/// @return The user's role, or kNone if the login is wrong.
Role Verify(const ConfigService& config, const std::string& user,
            const std::string& password);

/// @brief Lists accounts without hashes.
/// @param config Holds the accounts.
/// @return Array of {"id":..,"access":..}, the built-in admin first.
nlohmann::json List(const ConfigService& config);

/// @brief Creates or updates an account. Admin only. For the built-in "admin"
/// it changes the password and ignores the access.
/// @param config Holds the accounts.
/// @param account {"id":..,"password":..,"access":"Admin|Engineer|Viewer"}.
/// @param role Caller's role.
/// @return 202 on success.
Result Put(ConfigService* config, const nlohmann::json& account, Role role);

/// @brief Deletes an account. Admin only.
/// @param config Holds the accounts.
/// @param user User name; the built-in admin cannot be removed.
/// @param role Caller's role.
/// @return 202 on success.
Result Remove(ConfigService* config, const std::string& user, Role role);

}  // namespace iot::users

#endif  // ESP32_CORE_CONFIG_USERS_H_
