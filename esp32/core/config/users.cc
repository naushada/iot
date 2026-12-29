#include "users.h"

#include <mbedtls/sha256.h>

#include <cstddef>
#include <string>

namespace iot::users {
namespace {

constexpr char kAdmin[] = "admin";
constexpr char kHashKey[] = "auth.users.admin.password.hash";
constexpr char kAccountsKey[] = "auth.users.accounts";
constexpr std::size_t kMaxAccounts = 16;
constexpr std::size_t kMaxName = 32;

std::string Hash(const std::string& text) {
  unsigned char digest[32];
  mbedtls_sha256(reinterpret_cast<const unsigned char*>(text.data()),
                 text.size(), digest, 0);
  static constexpr char kHex[] = "0123456789abcdef";
  std::string out;
  for (const unsigned char byte : digest) {
    out.push_back(kHex[byte >> 4]);
    out.push_back(kHex[byte & 0x0F]);
  }
  return out;
}

std::string Text(const nlohmann::json& object, const char* name) {
  const auto found = object.find(name);
  if (found == object.end() || !found->is_string()) return {};
  return found->get<std::string>();
}

nlohmann::json Accounts(const ConfigService& config) {
  const auto text = config.Value(kAccountsKey);
  auto list = nlohmann::json::parse(text.get<std::string>(), nullptr, false);
  if (!list.is_array()) list = nlohmann::json::array();
  return list;
}

// The access words the existing device UI uses.
Role FromAccess(const std::string& access) {
  if (access == "Admin") return Role::kAdmin;
  if (access == "Engineer") return Role::kEngineer;
  return Role::kViewer;
}

}  // namespace

Role Verify(const ConfigService& config, const std::string& user,
            const std::string& password) {
  if (password.empty()) return Role::kNone;
  if (user == kAdmin) {
    return config.Value(kHashKey) == Hash(password) ? Role::kAdmin
                                                    : Role::kNone;
  }
  for (const auto& account : Accounts(config)) {
    if (Text(account, "id") == user &&
        Text(account, "hash") == Hash(password)) {
      return FromAccess(Text(account, "access"));
    }
  }
  return Role::kNone;
}

nlohmann::json List(const ConfigService& config) {
  auto out = nlohmann::json::array();
  out.push_back({{"id", kAdmin}, {"access", "Admin"}});
  for (const auto& account : Accounts(config)) {
    out.push_back(
        {{"id", Text(account, "id")}, {"access", Text(account, "access")}});
  }
  return out;
}

Result Put(ConfigService* config, const nlohmann::json& account, Role role) {
  if (role != Role::kAdmin) return {403, "admin only"};
  if (!account.is_object()) return {400, "expected object"};
  const std::string id = Text(account, "id");
  const std::string password = Text(account, "password");
  std::string access = Text(account, "access");
  if (id.empty() || id.size() > kMaxName || password.empty()) {
    return {400, "id and password required"};
  }
  // The built-in admin keeps its role; only its password can change.
  if (id == kAdmin) {
    return config->Set({{kHashKey, Hash(password)}}, role);
  }
  if (access != "Admin" && access != "Engineer") access = "Viewer";

  auto accounts = Accounts(*config);
  auto kept = nlohmann::json::array();
  for (const auto& existing : accounts) {
    if (Text(existing, "id") != id) kept.push_back(existing);
  }
  if (kept.size() >= kMaxAccounts) return {409, "too many users"};
  kept.push_back({{"id", id}, {"hash", Hash(password)}, {"access", access}});
  return config->Set({{kAccountsKey, kept.dump()}}, role);
}

Result Remove(ConfigService* config, const std::string& user, Role role) {
  if (role != Role::kAdmin) return {403, "admin only"};
  if (user == kAdmin) return {400, "cannot delete built-in admin"};
  auto kept = nlohmann::json::array();
  const auto accounts = Accounts(*config);
  for (const auto& account : accounts) {
    if (Text(account, "id") != user) kept.push_back(account);
  }
  if (kept.size() == accounts.size()) return {404, "user not found"};
  return config->Set({{kAccountsKey, kept.dump()}}, role);
}

}  // namespace iot::users
