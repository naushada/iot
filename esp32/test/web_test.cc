// The web API against the real protocol server and config, joined in memory.
#include <gtest/gtest.h>

#include <chrono>
#include <cstdio>
#include <deque>
#include <optional>
#include <string>

#include "api.h"
#include "config_service.h"
#include "data_store.h"
#include "firewall_service.h"
#include "line.h"
#include "server.h"

namespace {

using std::chrono::seconds;

class WebTest : public testing::Test {
 protected:
  WebTest()
      : saved_(testing::TempDir() + "web_test_config.lua"),
        config_(&store_, saved_),
        firewall_(&config_, &store_, {{iot::Proto::kTcp, 8080}}),
        server_(
            &config_, &store_,
            [this](const std::string& line) {
              EXPECT_LT(line.size(), iot::line::kMaxLine);
              lines_.push_back(line);
            },
            [this](const std::string& action) { action_ = action; }),
        link_([this](const std::string& line) { server_.Handle(line); },
              [this](std::chrono::milliseconds /*timeout*/) { return Next(); }),
        api_(&link_, [this] { return "t" + std::to_string(++tokens_); }) {
    static_cast<void>(std::remove(saved_.c_str()));
    EXPECT_TRUE(config_.Load(SCHEMA_PATH));
  }

  std::optional<std::string> Next() {
    if (lines_.empty()) return std::nullopt;
    auto line = lines_.front();
    lines_.pop_front();
    return line;
  }

  nlohmann::json Call(const std::string& method, const std::string& path,
                      const std::string& body, const std::string& cookie,
                      int expected = 200) {
    iot::web::Request request{method, path, {}, cookie, body};
    const auto outcome = api_.Handle(request, now_);
    EXPECT_TRUE(outcome.response.has_value());
    const auto response = outcome.response.value_or(iot::web::Response{});
    EXPECT_EQ(response.status, expected) << path << " " << response.body;
    return nlohmann::json::parse(response.body, nullptr, false);
  }

  std::string Login(const std::string& user, const std::string& password) {
    iot::web::Request request{
        "POST",
        "/api/v1/auth/login",
        {},
        "",
        nlohmann::json{{"id", user}, {"password", password}}.dump()};
    const auto response =
        api_.Handle(request, now_).response.value_or(iot::web::Response{});
    EXPECT_EQ(response.status, 200);
    return response.set_cookie.substr(0, response.set_cookie.find(';'));
  }

  static std::string Pairs(const std::string& key,
                           const nlohmann::json& value) {
    return nlohmann::json{{"pairs", {{{"key", key}, {"value", value}}}}}.dump();
  }

  std::string saved_;
  iot::DataStore store_;
  iot::ConfigService config_;
  iot::FirewallService firewall_;
  std::deque<std::string> lines_;
  std::string action_;
  iot::ProtocolServer server_;
  iot::web::CoreLink link_;
  int tokens_{0};
  iot::web::Api api_;
  std::chrono::steady_clock::time_point now_ = std::chrono::steady_clock::now();
  std::chrono::system_clock::time_point now_wall_ =
      std::chrono::system_clock::now();
};

TEST_F(WebTest, EveryConfigKeyHasAStateMirror) {
  const auto state = config_.Keys(true);
  for (const auto& key : config_.Keys(false)) {
    EXPECT_NE(std::find(state.begin(), state.end(), key), state.end()) << key;
  }
}

TEST_F(WebTest, NothingWorksWithoutALogin) {
  Call("GET", "/api/v1/status", "", "", 401);
  Call("POST", "/api/v1/db/set", Pairs("iot.serial", "x"), "iot-session=no",
       401);
  Call("POST", "/api/v1/auth/login", R"({"id":"admin","password":"no"})", "",
       401);
}

TEST_F(WebTest, SettingsAreStoredAndSecretsAreNeverReturned) {
  const auto cookie = Login("admin", "admin");
  Call("POST", "/api/v1/db/set", Pairs("iot.bs.uri", "coaps://bs:5684"),
       cookie);
  Call("POST", "/api/v1/db/set", Pairs("iot.bs.psk.key", "00112233"), cookie);
  const auto got =
      Call("POST", "/api/v1/db/get",
           R"({"keys":["iot.bs.uri","iot.bs.psk.key","no.such.key"]})", cookie);
  EXPECT_EQ(got["data"]["iot.bs.uri"], "coaps://bs:5684");
  EXPECT_TRUE(got["data"]["iot.bs.psk.key"].is_null());
  EXPECT_TRUE(got["data"]["no.such.key"].is_null());

  iot::ConfigService reloaded(&store_, saved_);
  ASSERT_TRUE(reloaded.Load(SCHEMA_PATH));
  EXPECT_EQ(reloaded.Value("iot.bs.psk.key"), "00112233");
}

TEST_F(WebTest, FirewallRulesSaveReadBackAndBadListsAreRefused) {
  const auto cookie = Login("admin", "admin");
  const std::string rules = R"([{"action":"drop","proto":"tcp","dport":23}])";
  Call("POST", "/api/v1/db/set", Pairs("net.custom.rules", rules), cookie);
  firewall_.Refresh(now_wall_);
  const auto got = Call("POST", "/api/v1/db/get",
                        R"({"keys":["net.custom.rules","net.state"]})", cookie);
  EXPECT_EQ(got["data"]["net.custom.rules"], rules);
  EXPECT_EQ(got["data"]["net.state"], "ready");

  const auto refused =
      Call("POST", "/api/v1/db/set",
           Pairs("net.custom.rules",
                 R"([{"action":"drop","proto":"tcp","dport":8080}])"),
           cookie, 400);
  EXPECT_FALSE(refused["err"].is_null());
  const auto kept = Call("POST", "/api/v1/db/get",
                         R"({"keys":["net.custom.rules"]})", cookie);
  EXPECT_EQ(kept["data"]["net.custom.rules"], rules);
}

TEST_F(WebTest, RolesLimitWhatAUserCanDo) {
  const auto admin = Login("admin", "admin");
  Call("POST", "/api/v1/users",
       R"({"id":"eve","password":"e","access":"Engineer"})", admin, 200);
  Call("POST", "/api/v1/users",
       R"({"id":"vic","password":"v","access":"Viewer"})", admin, 200);
  const auto engineer = Login("eve", "e");
  const auto viewer = Login("vic", "v");

  Call("POST", "/api/v1/db/set", Pairs("iot.serial", "abc"), engineer);
  Call("POST", "/api/v1/db/set", Pairs("iot.serial", "def"), viewer, 403);
  Call("POST", "/api/v1/db/set", Pairs("auth.users.admin.password.hash", "00"),
       engineer, 403);
  Call("POST", "/api/v1/users", R"({"id":"x","password":"x"})", engineer, 403);
  Call("POST", "/api/v1/system/factory-reset", "", engineer, 403);
  Call("POST", "/api/v1/system/factory-reset", "", admin);
  EXPECT_EQ(action_, "factory-reset");
}

TEST_F(WebTest, AnAdminChangesTheBuiltInPassword) {
  const auto admin = Login("admin", "admin");
  Call("POST", "/api/v1/users",
       R"({"id":"eve","password":"e","access":"Engineer"})", admin, 200);
  Call("POST", "/api/v1/users", R"({"id":"admin","password":"x"})",
       Login("eve", "e"), 403);

  Call("POST", "/api/v1/users", R"({"id":"admin","password":"s3cret"})", admin,
       200);
  Call("POST", "/api/v1/auth/login", R"({"id":"admin","password":"admin"})", "",
       401);
  Login("admin", "s3cret");
}

TEST_F(WebTest, LongPollAnswersWhenStateChanges) {
  const auto cookie = Login("admin", "admin");
  store_.Set("iot.conn.state", "idle");
  iot::web::Request request{
      "GET", "/api/v1/status", {{"timeout", "30"}}, cookie, ""};
  const auto outcome = api_.Handle(request, now_);
  ASSERT_FALSE(outcome.response.has_value());
  EXPECT_FALSE(api_.Resume(outcome.held, now_).has_value());

  store_.Set("iot.conn.state", "registered");
  server_.Flush();
  while (const auto line = Next()) link_.Receive(*line);
  const auto response = api_.Resume(outcome.held, now_);
  ASSERT_TRUE(response.has_value());
  const auto body = nlohmann::json::parse(
      response.value_or(iot::web::Response{}).body, nullptr, false);
  EXPECT_EQ(body["lwm2m"]["conn_state"], "registered");

  api_.Tick(now_ + seconds(61));  // No browser left: the watch is dropped.
  lines_.clear();
  store_.Set("iot.conn.state", "failed");
  server_.Flush();
  EXPECT_TRUE(lines_.empty());
}

TEST_F(WebTest, LongValuesAreSplitAndRejoined) {
  const auto cookie = Login("admin", "admin");
  const std::string text(2000, '"');  // Escaping doubles it.
  Call("POST", "/api/v1/db/set", Pairs("iot.bs.psk.identity", text), cookie);
  const auto got = Call("POST", "/api/v1/db/get",
                        R"({"keys":["iot.bs.psk.identity"]})", cookie);
  EXPECT_EQ(got["data"]["iot.bs.psk.identity"], text);
}

}  // namespace
