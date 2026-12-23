#include "ui_access.h"

#include <gtest/gtest.h>

namespace {

TEST(UiAccess, LanOnlyNeedsTheRouter) {
  EXPECT_TRUE(iot::UiLanOnly("lan", true));
  EXPECT_FALSE(iot::UiLanOnly("lan", false));
  EXPECT_FALSE(iot::UiLanOnly("all", true));
  EXPECT_TRUE(iot::UiLanOnly("", true));
}

TEST(UiAccess, OnlyTwoValues) {
  EXPECT_TRUE(iot::UiAccessError("lan").empty());
  EXPECT_TRUE(iot::UiAccessError("all").empty());
  EXPECT_FALSE(iot::UiAccessError("wan").empty());
}

TEST(UiAccess, SameNetwork) {
  EXPECT_TRUE(iot::SameNetwork(0x0A140002, 0x0A140001, 0xFFFFFF00));
  EXPECT_FALSE(iot::SameNetwork(0xC0A80107, 0x0A140001, 0xFFFFFF00));
  EXPECT_FALSE(iot::SameNetwork(0x0A140002, 0x0A140001, 0));
}

}  // namespace
