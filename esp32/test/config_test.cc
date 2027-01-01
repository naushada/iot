/// @file
/// @brief Settings kept across updates and rollbacks (docs/03-config.md).
#include <cstdio>
#include <set>
#include <string>

#include "config_service.h"
#include "data_store.h"
#include "gtest/gtest.h"
#include "lua_file.h"

namespace {

using nlohmann::json;

// Keys of the last release that were dropped on purpose.
const std::set<std::string> kRetired = {};  // NOLINT

class Config : public testing::Test {
 protected:
  Config()
      : schema_(testing::TempDir() + "config_test_schema.lua"),
        saved_(testing::TempDir() + "config_test_saved.lua") {
    std::remove(saved_.c_str());
  }

  void WriteFile(const std::string& path, const std::string& text) {
    std::FILE* file = std::fopen(path.c_str(), "w");
    ASSERT_NE(file, nullptr);
    std::fputs(text.c_str(), file);
    ASSERT_EQ(std::fclose(file), 0);
  }

  // One firmware's schema; `keys` is the body of its config table.
  void Schema(const std::string& keys) {
    WriteFile(schema_, "return { config = {" + keys + "}, state = {} }");
  }

  json Saved() { return iot::lua_file::Read(saved_).value_or(json()); }

  std::string schema_;
  std::string saved_;
  iot::DataStore store_;
};

TEST_F(Config, KeepsWhatItDoesNotUse) {
  Schema(R"(["a"] = { type = "string", default = "" },
            ["n"] = { type = "integer", default = 1 })");
  // "new.key" is a newer firmware's, "n" has a type this one does not take.
  WriteFile(saved_,
            R"(return { ["new.key"] = "x", ["n"] = "many", ["b"] = true })");
  iot::ConfigService config(&store_, saved_);
  ASSERT_TRUE(config.Load(schema_));
  EXPECT_EQ(config.Value("n"), 1);

  ASSERT_EQ(config.Set({{"a", "1"}}, iot::Role::kAdmin).status, 202);
  EXPECT_EQ(Saved(),
            (json{{"a", "1"}, {"new.key", "x"}, {"n", "many"}, {"b", true}}));

  // Setting the key replaces what was kept for it; resetting removes it.
  ASSERT_EQ(config.Set({{"n", 5}}, iot::Role::kAdmin).status, 202);
  EXPECT_EQ(Saved()["n"], 5);
  ASSERT_EQ(config.Reset("n", iot::Role::kAdmin).status, 204);
  EXPECT_FALSE(Saved().contains("n"));

  config.FactoryReset();
  EXPECT_TRUE(Saved().empty());
}

TEST_F(Config, DoesNotKeepWhatItCannotWrite) {
  Schema(R"(["a"] = { type = "string", default = "" })");
  WriteFile(saved_, R"(return { ["t"] = { x = 1 } })");
  iot::ConfigService config(&store_, saved_);
  ASSERT_TRUE(config.Load(schema_));
  ASSERT_EQ(config.Set({{"a", "1"}}, iot::Role::kAdmin).status, 202);
  EXPECT_EQ(Saved(), (json{{"a", "1"}}));
}

TEST_F(Config, CopiesARenamedKey) {
  Schema(R"(["new"] = { type = "string", default = "", was = "old" },
            ["other"] = { type = "string", default = "" })");
  WriteFile(saved_, R"(return { ["old"] = "secret" })");
  {
    iot::ConfigService config(&store_, saved_);
    ASSERT_TRUE(config.Load(schema_));
    EXPECT_EQ(config.Value("new"), "secret");
    ASSERT_EQ(config.Set({{"other", "1"}}, iot::Role::kAdmin).status, 202);
    EXPECT_EQ(Saved()["old"], "secret");  // For a rollback.
    ASSERT_EQ(config.Set({{"new", "changed"}}, iot::Role::kAdmin).status, 202);
  }
  iot::ConfigService config(&store_, saved_);
  ASSERT_TRUE(config.Load(schema_));
  EXPECT_EQ(config.Value("new"), "changed");  // Its own value wins.

  ASSERT_EQ(config.Reset("new", iot::Role::kAdmin).status, 204);
  iot::ConfigService again(&store_, saved_);
  ASSERT_TRUE(again.Load(schema_));
  EXPECT_EQ(again.Value("new"), "");
}

TEST(ReleasedKeys, AreStillReadable) {
  const auto released = iot::lua_file::Read(RELEASED_SCHEMA_PATH);
  const auto current = iot::lua_file::Read(SCHEMA_PATH);
  if (!released || !current) FAIL() << "cannot read a schema";
  const json& keys = current->at("config");
  for (const auto& [key, entry] : released->at("config").items()) {
    if (kRetired.count(key) != 0) continue;
    std::string name = key;
    for (const auto& [candidate, now] : keys.items()) {
      if (now.value("was", std::string()) == key) name = candidate;
    }
    ASSERT_TRUE(keys.contains(name))
        << key << " is gone: rename it with `was`, or list it as retired";
    EXPECT_EQ(keys[name].value("type", std::string("string")),
              entry.value("type", std::string("string")))
        << name << " changed type: add a new key instead";
  }
}

}  // namespace
