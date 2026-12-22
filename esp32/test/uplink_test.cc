#include "uplink.h"

#include <gtest/gtest.h>

namespace iot {
namespace {

TEST(UplinkTest, NoneWhileNoLinkIsUsable) {
  EXPECT_TRUE(PickUplink({}).name.empty());
  EXPECT_TRUE(
      PickUplink({{"wlan0", true, "", 100}, {"wwan0", false, "10.0.0.2", 20}})
          .name.empty());
}

TEST(UplinkTest, CellularAloneIsAnUplink) {
  const auto link =
      PickUplink({{"wlan0", false, "", 100}, {"wwan0", true, "10.0.0.2", 20}});
  EXPECT_EQ(link.name, "wwan0");
  EXPECT_EQ(link.address, "10.0.0.2");
}

TEST(UplinkTest, HighestPriorityWins) {
  EXPECT_EQ(PickUplink({{"wwan0", true, "10.0.0.2", 20},
                        {"wlan0", true, "192.168.1.11", 100}})
                .name,
            "wlan0");
}

}  // namespace
}  // namespace iot
