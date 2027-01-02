#include "ota_delivery.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace {

using server::lwm2m::ota_delivery::Delivery;
using server::lwm2m::ota_delivery::Device;
using server::lwm2m::ota_delivery::Job;
using server::lwm2m::ota_delivery::Outcome;
using server::lwm2m::ota_delivery::Request;
using server::lwm2m::ota_delivery::Step;
using std::chrono::seconds;

constexpr std::uint8_t kChanged = 0x44;   // 2.04
constexpr std::uint8_t kRefusal = 0x85;   // 4.05
const std::vector<Job> kJobs = {{"aa", "1", "https://c/p.tar"}};

class OtaDeliveryTest : public testing::Test {
 protected:
  std::vector<Request> Due(int at, const std::vector<Job>& jobs = kJobs,
                           const std::string& location = "/rd/1",
                           std::int64_t heard = 1) {
    std::map<std::string, Device> devices;
    if (!location.empty()) devices["aa"] = {location, heard};
    return delivery.Due(jobs, devices,
                        std::chrono::steady_clock::time_point(seconds(at)));
  }
  // Sends until it gives up; returns the time after that.
  int Exhaust(int at) {
    for (const int wait : {2, 4, 8, 16, 32}) {
      at += wait;
      Due(at);
    }
    return at;
  }
  std::uint16_t next_id{0};
  Delivery delivery{[this] { return ++next_id; }};
};

TEST_F(OtaDeliveryTest, ExecutesOnlyAfterTheWriteIsAcknowledged) {
  const auto write = Due(0);
  ASSERT_EQ(write.size(), 1U);
  EXPECT_EQ(write[0].step, Step::kWrite);
  EXPECT_EQ(write[0].url, "https://c/p.tar");
  EXPECT_EQ(delivery.Answered(write[0].seq, kChanged).kind,
            Outcome::Kind::kNone);
  const auto execute = Due(0);
  ASSERT_EQ(execute.size(), 1U);
  EXPECT_EQ(execute[0].step, Step::kExecute);
  EXPECT_NE(execute[0].msgid, write[0].msgid);
  const auto done = delivery.Answered(execute[0].seq, kChanged);
  EXPECT_EQ(done.kind, Outcome::Kind::kDelivered);
  EXPECT_EQ(done.cid, "1");
  // The job has left the list; the progress is still asked for.
  const auto observe = Due(1, {});
  ASSERT_EQ(observe.size(), 1U);
  EXPECT_EQ(observe[0].step, Step::kObserve);
  delivery.Answered(observe[0].seq, 0x45);
  EXPECT_TRUE(Due(60, {}).empty());
}

TEST_F(OtaDeliveryTest, ResendsTheSameMessageWithBackoff) {
  const auto first = Due(0);
  EXPECT_TRUE(Due(1).empty());
  const auto second = Due(2);
  ASSERT_EQ(second.size(), 1U);
  EXPECT_EQ(second[0].msgid, first[0].msgid);
  EXPECT_EQ(second[0].seq, first[0].seq);
  EXPECT_TRUE(Due(5).empty());  // The wait has doubled.
  EXPECT_EQ(Due(6).size(), 1U);
}

TEST_F(OtaDeliveryTest, IgnoresAnEmptyAcknowledgement) {
  const auto write = Due(0);
  delivery.Answered(write[0].seq, 0);
  EXPECT_EQ(Due(2)[0].step, Step::kWrite);
}

TEST_F(OtaDeliveryTest, WaitsToHearFromTheDeviceAfterTheLastResend) {
  const auto first = Due(0);
  const int at = Exhaust(0);
  EXPECT_TRUE(Due(at + 100).empty());
  const auto again = Due(at + 101, kJobs, "/rd/1", 2);  // A registration update.
  ASSERT_EQ(again.size(), 1U);
  EXPECT_EQ(again[0].msgid, first[0].msgid);
}

TEST_F(OtaDeliveryTest, ClaimsADeviceUntilItStopsAnswering) {
  EXPECT_EQ(delivery.Claims(kJobs).count("aa"), 1U);  // About to be sent.
  Due(0);
  EXPECT_EQ(delivery.Claims(kJobs).count("aa"), 1U);
  Exhaust(0);
  EXPECT_TRUE(delivery.Claims(kJobs).empty());
}

TEST_F(OtaDeliveryTest, SendsNothingWhileTheDeviceIsNotRegistered) {
  EXPECT_TRUE(Due(0, kJobs, "").empty());
  EXPECT_EQ(Due(100).size(), 1U);
}

TEST_F(OtaDeliveryTest, StartsAtTheWriteAgainWhenTheDeviceRegistersAgain) {
  delivery.Answered(Due(0)[0].seq, kChanged);
  Due(0);
  const auto again = Due(1, kJobs, "/rd/2");
  ASSERT_EQ(again.size(), 1U);
  EXPECT_EQ(again[0].step, Step::kWrite);
  // Refusing it now means the lost Execute arrived: it is busy downloading.
  EXPECT_EQ(delivery.Answered(again[0].seq, kRefusal).kind,
            Outcome::Kind::kDelivered);
}

TEST_F(OtaDeliveryTest, ReportsARefusal) {
  const auto done = delivery.Answered(Due(0)[0].seq, kRefusal);
  EXPECT_EQ(done.kind, Outcome::Kind::kRefused);
  EXPECT_EQ(done.code, kRefusal);
}

TEST_F(OtaDeliveryTest, TakesARefusedRepeatOfExecuteAsDelivered) {
  delivery.Answered(Due(0)[0].seq, kChanged);
  Due(0);
  const auto repeat = Due(2);  // The first answer was lost.
  EXPECT_EQ(delivery.Answered(repeat[0].seq, kRefusal).kind,
            Outcome::Kind::kDelivered);
}

TEST_F(OtaDeliveryTest, ForgetsAnAbortedJobAndStartsANewOne) {
  const auto first = Due(0);
  EXPECT_TRUE(Due(10, {}).empty());
  EXPECT_EQ(delivery.Answered(first[0].seq, kChanged).kind,
            Outcome::Kind::kNone);
  const auto next = Due(11, {{"aa", "2", "https://c/q.tar"}});
  ASSERT_EQ(next.size(), 1U);
  EXPECT_EQ(next[0].url, "https://c/q.tar");
}

}  // namespace
