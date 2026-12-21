// The firewall rule parser, the matcher and the service that applies the list.
#include "firewall.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include "config_service.h"
#include "data_store.h"
#include "firewall_service.h"

namespace {

using iot::Action;
using iot::Packet;
using iot::Proto;
using iot::Verdict;

std::vector<iot::ProtectedPort> ProtectedPorts() {
  return {{Proto::kTcp, 8080}, {Proto::kUdp, 5684}};
}

iot::ParseResult Parse(const std::string& text) {
  return iot::ParseRules(text, ProtectedPorts());
}

TEST(FirewallParse, AcceptsTheDocumentedExample) {
  const auto result = Parse(
      R"([{"action":"drop","proto":"tcp","dport":23},
          {"action":"forward","proto":"tcp","dport":8443,
           "to_ip":"192.168.4.10","to_port":443}])");
  ASSERT_TRUE(result.Ok()) << result.error;
  ASSERT_EQ(result.rules.size(), 2U);
  EXPECT_EQ(result.rules[0].action, Action::kDrop);
  EXPECT_EQ(result.rules[1].to_ip, "192.168.4.10");
  EXPECT_EQ(result.rules[1].to_port, 443);
}

TEST(FirewallParse, EmptyListIsFine) { EXPECT_TRUE(Parse("[]").Ok()); }

TEST(FirewallParse, ForwardPortDefaultsToTheMatchedPort) {
  const auto result = Parse(
      R"([{"action":"forward","proto":"udp","dport":99,"to_ip":"10.0.0.2"}])");
  ASSERT_TRUE(result.Ok()) << result.error;
  EXPECT_EQ(result.rules[0].to_port, 99);
}

TEST(FirewallParse, RefusesMalformedLists) {
  for (const char* text :
       {"", "{}", "not json", "[1]", R"([{"proto":"tcp","dport":1}])",
        R"([{"action":"nuke","proto":"tcp","dport":1}])",
        R"([{"action":"drop","proto":"icmp","dport":1}])",
        R"([{"action":"drop","proto":"tcp","dport":0}])",
        R"([{"action":"drop","proto":"tcp","dport":70000}])",
        R"([{"action":"drop","proto":"tcp","dport":"23"}])",
        R"([{"action":"drop","proto":"tcp","sport":-1}])",
        R"([{"action":"forward","proto":"tcp","to_ip":"10.0.0.2"}])",
        R"([{"action":"forward","proto":"tcp","dport":9}])",
        R"([{"action":"forward","proto":"tcp","dport":9,"to_ip":"300.1.1.1"}])",
        R"([{"action":"forward","proto":"tcp","dport":9,"to_ip":"1.2.3"}])",
        R"([{"action":"forward","proto":"tcp","dport":9,"to_ip":"1.2.3.4.5"}])",
        R"([{"action":"forward","proto":"tcp","dport":9,"to_ip":"a.b.c.d"}])",
        R"([{"action":"forward","proto":"tcp","dport":9,"to_ip":"1.2.3.4",
                "to_port":0}])"}) {
    EXPECT_FALSE(Parse(text).Ok()) << text;
  }
}

TEST(FirewallParse, NamesTheBadRule) {
  const auto result =
      Parse(R"([{"action":"drop","proto":"tcp","dport":1},{"action":"x"}])");
  EXPECT_NE(result.error.find("rule 2"), std::string::npos) << result.error;
}

TEST(FirewallParse, RefusesMoreThanTheLimit) {
  std::string text = "[";
  for (std::size_t i = 0; i <= iot::kMaxRules; ++i) {
    text += std::string(i ? "," : "") +
            R"({"action":"drop","proto":"tcp","dport":)" +
            std::to_string(1000 + i) + "}";
  }
  EXPECT_FALSE(Parse(text + "]").Ok());
  text = "[";
  for (std::size_t i = 0; i < iot::kMaxRules; ++i) {
    text += std::string(i ? "," : "") +
            R"({"action":"drop","proto":"tcp","dport":)" +
            std::to_string(1000 + i) + "}";
  }
  EXPECT_TRUE(Parse(text + "]").Ok());
}

TEST(FirewallParse, ProtectedFlowsCannotBeCut) {
  // Management port, either direction.
  EXPECT_FALSE(Parse(R"([{"action":"drop","proto":"tcp","dport":8080}])").Ok());
  EXPECT_FALSE(Parse(R"([{"action":"drop","proto":"udp","sport":5684}])").Ok());
  // A drop with no port would cut everything of that protocol.
  EXPECT_FALSE(Parse(R"([{"action":"drop","proto":"udp"}])").Ok());
  // Another protocol on the same number is not protected.
  EXPECT_TRUE(Parse(R"([{"action":"drop","proto":"udp","dport":8080}])").Ok());
  // Accept is always safe; forwarding a protected port is not.
  EXPECT_TRUE(
      Parse(R"([{"action":"accept","proto":"tcp","dport":8080}])").Ok());
  EXPECT_FALSE(
      Parse(
          R"([{"action":"forward","proto":"tcp","dport":8080,"to_ip":"1.2.3.4"}])")
          .Ok());
}

TEST(FirewallParse, RefusesTwoForwardsOfOnePort) {
  EXPECT_FALSE(
      Parse(
          R"([{"action":"forward","proto":"tcp","dport":9,"to_ip":"1.2.3.4"},
          {"action":"forward","proto":"tcp","dport":9,"to_ip":"1.2.3.5"}])")
          .Ok());
}

TEST(FirewallEvaluate, NoRulesAccepts) {
  EXPECT_EQ(iot::Evaluate({}, {Proto::kTcp, 1, 2}), Verdict::kAccept);
}

TEST(FirewallEvaluate, MatchesProtocolAndPorts) {
  const auto rules = Parse(
                         R"([{"action":"drop","proto":"tcp","dport":23},
          {"action":"drop","proto":"udp","sport":53,"dport":9000}])")
                         .rules;
  EXPECT_EQ(iot::Evaluate(rules, {Proto::kTcp, 4000, 23}), Verdict::kDrop);
  EXPECT_EQ(iot::Evaluate(rules, {Proto::kUdp, 4000, 23}), Verdict::kAccept);
  EXPECT_EQ(iot::Evaluate(rules, {Proto::kTcp, 4000, 24}), Verdict::kAccept);
  EXPECT_EQ(iot::Evaluate(rules, {Proto::kUdp, 53, 9000}), Verdict::kDrop);
  EXPECT_EQ(iot::Evaluate(rules, {Proto::kUdp, 54, 9000}), Verdict::kAccept);
  EXPECT_EQ(iot::Evaluate(rules, {Proto::kUdp, 53, 9001}), Verdict::kAccept);
}

TEST(FirewallEvaluate, FirstMatchWins) {
  const auto accept_first =
      Parse(
          R"([{"action":"accept","proto":"tcp","dport":22},
          {"action":"drop","proto":"tcp","dport":22}])")
          .rules;
  EXPECT_EQ(iot::Evaluate(accept_first, {Proto::kTcp, 1, 22}),
            Verdict::kAccept);
  const auto drop_first = Parse(
                              R"([{"action":"drop","proto":"tcp","dport":22},
          {"action":"accept","proto":"tcp","dport":22}])")
                              .rules;
  EXPECT_EQ(iot::Evaluate(drop_first, {Proto::kTcp, 1, 22}), Verdict::kDrop);
}

TEST(FirewallEvaluate, ForwardRulesDoNotFilter) {
  const auto rules =
      Parse(
          R"([{"action":"forward","proto":"tcp","dport":9,"to_ip":"1.2.3.4"}])")
          .rules;
  EXPECT_EQ(iot::Evaluate(rules, {Proto::kTcp, 1, 9}), Verdict::kAccept);
  ASSERT_EQ(iot::PortMaps(rules).size(), 1U);
  EXPECT_EQ(iot::PortMaps(rules)[0].to_ip, "1.2.3.4");
}

class FirewallServiceTest : public testing::Test {
 protected:
  FirewallServiceTest()
      : saved_(testing::TempDir() + "firewall_test_config.lua"),
        config_(&store_, saved_),
        firewall_(&config_, &store_, ProtectedPorts()) {
    static_cast<void>(std::remove(saved_.c_str()));
    EXPECT_TRUE(config_.Load(SCHEMA_PATH));
  }

  nlohmann::json Published(const std::string& key) {
    const auto entry = store_.Get(key);
    EXPECT_TRUE(entry.has_value()) << key;
    return entry.has_value() ? entry->value : nlohmann::json();
  }

  iot::Result SetRules(const std::string& text) {
    return config_.Set({{"net.custom.rules", text}}, iot::Role::kEngineer);
  }

  std::string saved_;
  iot::DataStore store_;
  iot::ConfigService config_;
  iot::FirewallService firewall_;
  std::chrono::system_clock::time_point now_{std::chrono::seconds(1000)};
};

TEST_F(FirewallServiceTest, StartsOpenAndPublishesState) {
  firewall_.Refresh(now_);
  EXPECT_EQ(firewall_.Filter({Proto::kTcp, 1, 23}), Verdict::kAccept);
  EXPECT_EQ(Published("net.state"), "ready");
  EXPECT_EQ(Published("net.rules.applied.count"), 1);
  EXPECT_EQ(Published("net.last.apply.unix"), 1000);
}

TEST_F(FirewallServiceTest, AppliesASavedListAndCountsEachChange) {
  firewall_.Refresh(now_);
  ASSERT_EQ(SetRules(R"([{"action":"drop","proto":"tcp","dport":23}])").status,
            202);
  firewall_.Refresh(now_ + std::chrono::seconds(5));
  EXPECT_EQ(firewall_.Filter({Proto::kTcp, 1, 23}), Verdict::kDrop);
  EXPECT_EQ(Published("net.rules.applied.count"), 2);
  EXPECT_EQ(Published("net.last.apply.unix"), 1005);
  EXPECT_EQ(Published("net.custom.rules"),
            R"([{"action":"drop","proto":"tcp","dport":23}])");

  firewall_.Refresh(now_ + std::chrono::seconds(9));  // Unchanged.
  EXPECT_EQ(Published("net.rules.applied.count"), 2);
}

TEST_F(FirewallServiceTest, RefusesABadListAndKeepsTheOldOne) {
  ASSERT_EQ(SetRules(R"([{"action":"drop","proto":"tcp","dport":23}])").status,
            202);
  firewall_.Refresh(now_);
  const auto bad =
      SetRules(R"([{"action":"drop","proto":"tcp","dport":8080}])");
  EXPECT_EQ(bad.status, 400);
  EXPECT_FALSE(bad.error.empty());
  EXPECT_EQ(SetRules("garbage").status, 400);
  firewall_.Refresh(now_);
  EXPECT_EQ(firewall_.Filter({Proto::kTcp, 1, 23}), Verdict::kDrop);
  EXPECT_EQ(config_.Value("net.custom.rules"),
            R"([{"action":"drop","proto":"tcp","dport":23}])");
}

TEST_F(FirewallServiceTest, ASavedListThatIsNoLongerValidFallsBackToOpen) {
  ASSERT_EQ(
      SetRules(R"([{"action":"drop","proto":"tcp","dport":8080}])").status,
      400);
  // Rules saved before 8080 became protected: load must not apply them.
  FILE* file = std::fopen(saved_.c_str(), "w");
  ASSERT_NE(file, nullptr);
  std::fputs(R"(return {["net.custom.rules"]="[{\"action\":\"drop\",)"
             R"(\"proto\":\"tcp\",\"dport\":8080}]"})",
             file);
  std::fclose(file);
  iot::DataStore store;
  iot::ConfigService control(&store, saved_);  // No validator: it loads.
  ASSERT_TRUE(control.Load(SCHEMA_PATH));
  ASSERT_NE(control.Value("net.custom.rules"), "[]");
  iot::ConfigService config(&store, saved_);
  iot::FirewallService firewall(&config, &store, ProtectedPorts());
  ASSERT_TRUE(config.Load(SCHEMA_PATH));
  EXPECT_EQ(config.Value("net.custom.rules"), "[]");
}

TEST_F(FirewallServiceTest, FactoryResetOpensTheFilter) {
  ASSERT_EQ(SetRules(R"([{"action":"drop","proto":"tcp","dport":23}])").status,
            202);
  firewall_.Refresh(now_);
  config_.FactoryReset();
  firewall_.Refresh(now_);
  EXPECT_EQ(firewall_.Filter({Proto::kTcp, 1, 23}), Verdict::kAccept);
}

TEST_F(FirewallServiceTest, ViewersCannotChangeRules) {
  EXPECT_EQ(
      config_.Set({{"net.custom.rules", "[]"}}, iot::Role::kViewer).status,
      403);
}

TEST_F(FirewallServiceTest, ExposesForwardsAsPortMaps) {
  ASSERT_EQ(SetRules(R"([{"action":"forward","proto":"tcp","dport":8443,
                          "to_ip":"192.168.4.10","to_port":443}])")
                .status,
            202);
  firewall_.Refresh(now_);
  const auto maps = firewall_.Forwards();
  ASSERT_EQ(maps.size(), 1U);
  EXPECT_EQ(maps[0].to_port, 443);
}

}  // namespace
