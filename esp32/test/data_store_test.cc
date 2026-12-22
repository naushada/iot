// Batch publishing in the in-process store.
#include "data_store.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

namespace {

TEST(DataStoreBatch, KeepsTheTypeOfEachValue) {
  iot::DataStore store;
  store.Set({{"text", "running"},
             {"copy", std::string("abc")},
             {"number", -61},
             {"wide", std::int64_t{1} << 40},
             {"ratio", 0.5},
             {"flag", true}});
  EXPECT_EQ(store.Get("text").value_or(iot::Entry{}).value,
            nlohmann::json("running"));
  EXPECT_EQ(store.Get("copy").value_or(iot::Entry{}).value,
            nlohmann::json("abc"));
  EXPECT_EQ(store.Get("number").value_or(iot::Entry{}).value,
            nlohmann::json(-61));
  EXPECT_EQ(store.Get("wide").value_or(iot::Entry{}).value,
            nlohmann::json(std::int64_t{1} << 40));
  EXPECT_EQ(store.Get("ratio").value_or(iot::Entry{}).value,
            nlohmann::json(0.5));
  EXPECT_EQ(store.Get("flag").value_or(iot::Entry{}).value,
            nlohmann::json(true));
  EXPECT_EQ(store.Get("text").value_or(iot::Entry{}).updated,
            store.Get("flag").value_or(iot::Entry{}).updated);
}

TEST(DataStoreBatch, TellsSubscribersOfChangesAfterAllAreWritten) {
  iot::DataStore store;
  std::vector<std::string> heard;
  store.Subscribe([&](const std::string& key) {
    EXPECT_TRUE(store.Get("b").has_value());
    heard.push_back(key);
  });
  store.Set({{"b", 1}, {"a", 1}});
  EXPECT_EQ(heard, (std::vector<std::string>{"a", "b"}));
  heard.clear();
  store.Set({{"a", 1}, {"b", 2}});
  EXPECT_EQ(heard, (std::vector<std::string>{"b"}));
}

TEST(DataStoreBatch, ClearsAnError) {
  iot::DataStore store;
  store.Set("a", 1, "sensor lost");
  store.Set({{"a", 1}});
  EXPECT_EQ(store.Get("a").value_or(iot::Entry{}).error, "");
}

}  // namespace
