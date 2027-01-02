#include "ui_access.h"

#include <gtest/gtest.h>

namespace {

TEST(UiAccess, RouterModeDecidesWhichSideIsServed) {
  using iot::UiReach;
  EXPECT_EQ(iot::UiReachFor("lan", true, true), UiReach::kAccessPoint);
  EXPECT_EQ(iot::UiReachFor("wan", true, true), UiReach::kWan);
  EXPECT_EQ(iot::UiReachFor("all", true, true), UiReach::kEveryone);
  EXPECT_EQ(iot::UiReachFor("", true, true), UiReach::kAccessPoint);
  EXPECT_EQ(iot::UiReachFor("lan", false, true), UiReach::kEveryone);
  EXPECT_EQ(iot::UiReachFor("wan", false, true), UiReach::kEveryone);
}

TEST(UiAccess, WanOnlyOpensTheAccessPointWhileThereIsNoUplink) {
  EXPECT_EQ(iot::UiReachFor("wan", true, false), iot::UiReach::kEveryone);
  EXPECT_EQ(iot::UiReachFor("lan", true, false), iot::UiReach::kAccessPoint);
}

TEST(UiAccess, EachSideRefusesTheOther) {
  EXPECT_TRUE(iot::UiAllows(iot::UiReach::kAccessPoint, true));
  EXPECT_FALSE(iot::UiAllows(iot::UiReach::kAccessPoint, false));
  EXPECT_FALSE(iot::UiAllows(iot::UiReach::kWan, true));
  EXPECT_TRUE(iot::UiAllows(iot::UiReach::kWan, false));
  EXPECT_TRUE(iot::UiAllows(iot::UiReach::kEveryone, true));
}

TEST(UiAccess, TakesTheThreeValuesOnly) {
  for (const char* value : {"lan", "wan", "all"}) {
    EXPECT_TRUE(iot::UiAccessError(value).empty()) << value;
  }
  EXPECT_FALSE(iot::UiAccessError("both").empty());
}

TEST(UiAccess, SameNetwork) {
  EXPECT_TRUE(iot::SameNetwork(0x0A140002, 0x0A140001, 0xFFFFFF00));
  EXPECT_FALSE(iot::SameNetwork(0xC0A80107, 0x0A140001, 0xFFFFFF00));
  EXPECT_FALSE(iot::SameNetwork(0x0A140002, 0x0A140001, 0));
}

}  // namespace
