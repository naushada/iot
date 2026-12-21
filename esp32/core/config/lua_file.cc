#include "lua_file.h"

#include <sys/stat.h>

#include <cstddef>
#include <cstdio>
#include <optional>
#include <string>

extern "C" {
#include <lauxlib.h>
#include <lua.h>
}

namespace iot::lua_file {
namespace {

constexpr int kMaxDepth = 4;

// Converts the value on top of the stack.
nlohmann::json ToJson(lua_State* lua, int depth) {
  switch (lua_type(lua, -1)) {
    case LUA_TBOOLEAN:
      return lua_toboolean(lua, -1) != 0;
    case LUA_TNUMBER:
      return static_cast<std::int64_t>(lua_tointeger(lua, -1));
    case LUA_TSTRING: {
      std::size_t length = 0;
      const char* text = lua_tolstring(lua, -1, &length);
      return std::string(text, length);
    }
    case LUA_TTABLE: {
      auto object = nlohmann::json::object();
      if (depth >= kMaxDepth) return object;
      lua_pushnil(lua);
      while (lua_next(lua, -2) != 0) {
        if (lua_type(lua, -2) == LUA_TSTRING) {
          const std::string key = lua_tostring(lua, -2);
          object[key] = ToJson(lua, depth + 1);
        }
        lua_pop(lua, 1);
      }
      return object;
    }
    default:
      return nullptr;
  }
}

std::string Quote(const std::string& text) {
  std::string out = "\"";
  for (const char c : text) {
    const auto byte = static_cast<unsigned char>(c);
    if (c == '"' || c == '\\') {
      out += '\\';
      out += c;
    } else if (byte < 0x20 || byte == 0x7F) {
      char escape[5];
      static_cast<void>(std::snprintf(escape, sizeof escape, "\\%03u", byte));
      out += escape;
    } else {
      out += c;
    }
  }
  return out + '"';
}

}  // namespace

namespace {

std::optional<nlohmann::json> ReadOne(const std::string& path) {
  lua_State* lua = luaL_newstate();
  if (lua == nullptr) return std::nullopt;
  std::optional<nlohmann::json> out;
  // "t": text only, never precompiled chunks.
  if (luaL_loadfilex(lua, path.c_str(), "t") == LUA_OK &&
      lua_pcall(lua, 0, 1, 0) == LUA_OK && lua_istable(lua, -1)) {
    out = ToJson(lua, 0);
  }
  lua_close(lua);
  return out;
}

}  // namespace

std::optional<nlohmann::json> Read(const std::string& path) {
  if (auto table = ReadOne(path)) return table;
  // Power was lost between removing the old file and renaming the new one
  // (see WriteTable): the finished copy is still there.
  return ReadOne(path + ".tmp");
}

bool WriteTable(const std::string& path, const nlohmann::json& table) {
  std::string text = "return {\n";
  for (const auto& [key, value] : table.items()) {
    text += "  [" + Quote(key) + "] = ";
    text += value.is_string() ? Quote(value.get<std::string>()) : value.dump();
    text += ",\n";
  }
  text += "}\n";

  const std::string temporary = path + ".tmp";
#ifdef ESP_PLATFORM
  // The flash file system has no permissions and no umask.
  std::FILE* file = std::fopen(temporary.c_str(), "w");
#else
  const auto old_mask = umask(077);  // Config holds secrets: owner only.
  std::FILE* file = std::fopen(temporary.c_str(), "w");
  umask(old_mask);
#endif
  if (file == nullptr) return false;
  const bool written = std::fputs(text.c_str(), file) >= 0;
  const bool closed = std::fclose(file) == 0;
  if (!written || !closed) return false;
#ifdef ESP_PLATFORM
  // The flash file system cannot rename onto an existing file.
  std::remove(path.c_str());
#endif
  return std::rename(temporary.c_str(), path.c_str()) == 0;
}

}  // namespace iot::lua_file
