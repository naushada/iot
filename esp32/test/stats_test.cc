// Counters and last-error notes (core/store/stats.h).
#include "stats.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

namespace {

class StatsTest : public testing::Test {
 protected:
  void SetUp() override { iot::StatsClear(); }
};

TEST_F(StatsTest, CountersAddUp) {
  iot::StatAdd("dtls.handshake.fail");
  iot::StatAdd("dtls.handshake.fail");
  iot::StatAdd("dtls.handshake.ok", 5);
  const std::string json = iot::StatsJson();
  EXPECT_NE(json.find("\"dtls.handshake.fail\":2"), std::string::npos);
  EXPECT_NE(json.find("\"dtls.handshake.ok\":5"), std::string::npos);
}

TEST_F(StatsTest, ReadingsAndNotesReplaceTheOldValue) {
  iot::StatSet("heap.free", 120000);
  iot::StatSet("heap.free", 118000);
  iot::StatNote("wifi.last_reason", "signal lost");
  iot::StatNote("wifi.last_reason", "wrong password or handshake failed");
  const std::string json = iot::StatsJson();
  EXPECT_NE(json.find("\"heap.free\":118000"), std::string::npos);
  EXPECT_NE(json.find("\"wifi.last_reason\":\"wrong password or handshake "
                      "failed\""),
            std::string::npos);
  EXPECT_EQ(json.find("signal lost"), std::string::npos);
}

TEST_F(StatsTest, ALongNoteIsCut) {
  iot::StatNote("x.last", std::string(500, 'a'));
  const std::string json = iot::StatsJson();
  EXPECT_LT(json.size(), 160U);  // 120 characters plus the key and quotes.
}

TEST_F(StatsTest, TheTableCannotGrowWithoutLimit) {
  for (int i = 0; i < 500; ++i) iot::StatAdd("name." + std::to_string(i));
  const std::string json = iot::StatsJson();
  EXPECT_LE(std::count(json.begin(), json.end(), ':'), 96);
  iot::StatAdd("name.0");  // Existing names still count.
  EXPECT_NE(iot::StatsJson().find("\"name.0\":2"), std::string::npos);
}

}  // namespace
