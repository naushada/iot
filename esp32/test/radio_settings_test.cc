#include "radio_settings.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <string>

#include "config_service.h"
#include "data_store.h"

namespace {

TEST(Radio, Settings) {
  const auto path = std::filesystem::temp_directory_path() / "iot-radio-test";
  std::filesystem::remove_all(path);
  std::filesystem::create_directories(path);
  iot::DataStore store;
  iot::ConfigService config(&store, path.string() + "/config.lua");
  iot::SetRadioValidators(&config);
  ASSERT_TRUE(config.Load(SCHEMA_PATH));
  EXPECT_EQ(iot::ReadRadioSettings(config).tx_power_dbm, 20);
  EXPECT_EQ(iot::ReadRadioSettings(config).country, "01");
  EXPECT_EQ(iot::ReadRadioSettings(config).ap_channel, 0);
  const auto set = [&config](const char* key, int value) {
    return config.Set({{key, value}}, iot::Role::kAdmin).status;
  };
  EXPECT_EQ(set("wifi.tx.power", 1), 400);
  EXPECT_EQ(set("wifi.tx.power", 21), 400);
  EXPECT_EQ(set("wifi.ap.channel", -1), 400);
  EXPECT_EQ(set("wifi.ap.channel", 14), 400);
  const auto country = [&config](const char* code) {
    return config.Set({{"wifi.country", code}}, iot::Role::kAdmin).status;
  };
  EXPECT_EQ(country("XX"), 400);
  EXPECT_EQ(country("IN"), 202);
  EXPECT_EQ(iot::ReadRadioSettings(config).country, "IN");
  EXPECT_EQ(iot::MaxApChannel("01"), 11);
  EXPECT_EQ(iot::MaxApChannel("US"), 11);
  EXPECT_EQ(iot::MaxApChannel("IN"), 13);
  EXPECT_EQ(set("wifi.tx.power", 8), 202);
  EXPECT_EQ(set("wifi.ap.channel", 6), 202);
  EXPECT_EQ(iot::ReadRadioSettings(config).tx_power_dbm, 8);
  EXPECT_EQ(iot::ReadRadioSettings(config).ap_channel, 6);
}

}  // namespace
