#include "relay_command.h"

#include <gtest/gtest.h>

#include <chrono>
#include <map>
#include <string>

namespace {

using server::lwm2m::relay_command::Commander;
using std::chrono::seconds;

const char kWanted[] =
    R"([{"endpoint":"aa","token":"t1","expires":1800000300}])";
const std::map<std::string, std::string> kOnline = {{"aa", "/rd/1"}};

class RelayCommandTest : public testing::Test {
 protected:
  auto Due(int at, const std::string& wanted = kWanted,
           const std::map<std::string, std::string>& online = kOnline) {
    return commander.Due(
        wanted, online,
        std::chrono::system_clock::time_point(seconds(1800000000 + at)),
        std::chrono::steady_clock::time_point(seconds(at)));
  }
  Commander commander;
};

TEST_F(RelayCommandTest, SendsTheTokenToARegisteredBoard) {
  const auto due = Due(0);
  ASSERT_EQ(due.size(), 1U);
  EXPECT_EQ(due[0].endpoint, "aa");
  EXPECT_EQ(due[0].token, "t1");
  EXPECT_TRUE(Due(1).empty());
}

TEST_F(RelayCommandTest, RetriesUntilAnswered) {
  Due(0);
  EXPECT_TRUE(Due(4).empty());
  EXPECT_EQ(Due(5).size(), 1U);
  EXPECT_EQ(Due(10).size(), 1U);
}

TEST_F(RelayCommandTest, WaitsLongerOnceAnswered) {
  const auto first = Due(0);
  Due(5);
  EXPECT_EQ(commander.Answered(first[0].seq), "aa");  // The late first answer.
  EXPECT_TRUE(Due(34).empty());
  EXPECT_EQ(Due(35).size(), 1U);  // Still waited for: the board never came.
  EXPECT_EQ(commander.Answered(999), "");
}

TEST_F(RelayCommandTest, SendsOnTheNextRegistration) {
  EXPECT_TRUE(Due(0, kWanted, {}).empty());
  EXPECT_EQ(Due(60).size(), 1U);
  // Registered anew, for example after a reboot: at once, not in 5 s.
  EXPECT_EQ(Due(61, kWanted, {{"aa", "/rd/2"}}).size(), 1U);
}

TEST_F(RelayCommandTest, NeverSendsAfterExpiry) {
  EXPECT_TRUE(Due(300).empty());
  EXPECT_TRUE(Due(0, kWanted, {}).empty());
  EXPECT_TRUE(Due(301).empty());
}

TEST_F(RelayCommandTest, SendsANewTokenAtOnce) {
  const auto first = Due(0);
  const auto next =
      Due(1, R"([{"endpoint":"aa","token":"t2","expires":1800000300}])");
  ASSERT_EQ(next.size(), 1U);
  EXPECT_EQ(next[0].token, "t2");
  EXPECT_EQ(commander.Answered(first[0].seq), "");  // For the old token.
}

TEST_F(RelayCommandTest, ForgetsABoardThatIsNoLongerWaitedFor) {
  const auto first = Due(0);
  EXPECT_TRUE(Due(1, "[]").empty());
  EXPECT_EQ(commander.Answered(first[0].seq), "");
}

TEST_F(RelayCommandTest, IgnoresADamagedValue) {
  for (const char* bad :
       {"", "{}", "[1]",
        R"([{"endpoint":"aa","token":1,"expires":2000000000}])",
        R"([{"endpoint":"aa","token":"t"}])"}) {
    EXPECT_TRUE(Due(0, bad).empty()) << bad;
  }
}

}  // namespace
