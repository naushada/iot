#include "ota_expiry.h"

#include <gtest/gtest.h>

#include <chrono>

namespace {

namespace expiry = server::lwm2m::ota_expiry;
using std::chrono::hours;
using std::chrono::system_clock;

const system_clock::time_point kStart{hours(500000)};

nlohmann::json Jobs() {
  return {{{"endpoint", "aa"}, {"cid", 1}}, {{"endpoint", "bb"}, {"cid", 1}}};
}

TEST(OtaExpiryTest, StampsAJobThenKeepsItForSevenDays) {
  const auto first = expiry::Expire(Jobs(), kStart);
  EXPECT_TRUE(first.changed);
  ASSERT_EQ(first.pending.size(), 2U);
  const auto later = expiry::Expire(first.pending, kStart + hours(24 * 7));
  EXPECT_FALSE(later.changed);
  EXPECT_EQ(later.pending.size(), 2U);
}

TEST(OtaExpiryTest, DropsOnlyTheJobsPastTheirLifetime) {
  auto jobs = expiry::Expire(Jobs(), kStart).pending;
  jobs[1]["queued_at"] = jobs[1]["queued_at"].get<std::int64_t>() + 3600;
  const auto swept =
      expiry::Expire(jobs, kStart + hours(24 * 7) + std::chrono::seconds(1));
  EXPECT_TRUE(swept.changed);
  ASSERT_EQ(swept.pending.size(), 1U);
  EXPECT_EQ(swept.pending[0]["endpoint"], "bb");
  ASSERT_EQ(swept.expired.size(), 1U);
  EXPECT_EQ(swept.expired[0], "aa");
}

TEST(OtaExpiryTest, MarksOnlyAnUnfinishedRowOfAnExpiredJob) {
  nlohmann::json status = {{{"serial", "aa"}, {"state", 1}, {"result", 0}},
                           {{"serial", "aa"}, {"state", 0}, {"result", 1}},
                           {{"serial", "bb"}, {"state", 1}, {"result", 0}}};
  expiry::MarkExpired(status, {"aa"});
  EXPECT_EQ(status[0]["result"], expiry::kExpiredResult);
  EXPECT_EQ(status[1]["result"], 1);
  EXPECT_EQ(status[2]["result"], 0);
}

TEST(OtaExpiryTest, TakesNothingFromWhatIsNotAList) {
  EXPECT_FALSE(expiry::Expire("nonsense", kStart).changed);
}

}  // namespace
