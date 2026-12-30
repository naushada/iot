/// @file
/// @brief The flash's figures: their form, and the path from the browser.
#include "storage.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdio>
#include <deque>
#include <optional>
#include <string>

#include "api.h"
#include "config_service.h"
#include "core_link.h"
#include "data_store.h"
#include "server.h"

namespace {

iot::storage::Storage Flash() {
  return {1000,
          {{"ota_0", "firmware", 100, 400, 250, true, "1.2.3"},
           {"www_1", "web", 500, 200, std::nullopt, false, ""}}};
}

TEST(Storage, LeavesOutWhatIsNotKnown) {
  const auto json = iot::storage::ToJson(Flash());
  EXPECT_EQ(json["flash"], 1000);
  const auto& slot = json["partitions"][0];
  EXPECT_EQ(slot["name"], "ota_0");
  EXPECT_EQ(slot["used"], 250);
  EXPECT_EQ(slot["version"], "1.2.3");
  EXPECT_TRUE(slot["running"]);
  const auto& web = json["partitions"][1];
  EXPECT_FALSE(web.contains("used"));
  EXPECT_FALSE(web.contains("version"));
}

// The whole path: browser request, web API, line protocol, core.
TEST(Storage, IsReadByASignedInUser) {
  iot::DataStore store;
  const std::string saved = testing::TempDir() + "storage_config.lua";
  static_cast<void>(std::remove(saved.c_str()));
  iot::ConfigService config(&store, saved);
  ASSERT_TRUE(config.Load(SCHEMA_PATH));
  std::deque<std::string> lines;
  iot::ProtocolServer server(
      &config, &store,
      [&lines](const std::string& line) { lines.push_back(line); },
      [](const std::string& /*action*/) {});
  iot::web::CoreLink link(
      [&server](const std::string& line) { server.Handle(line); },
      [&lines](std::chrono::milliseconds /*timeout*/) {
        std::optional<std::string> line;
        if (!lines.empty()) {
          line = lines.front();
          lines.pop_front();
        }
        return line;
      });
  EXPECT_EQ(link.Call("GET", "/v1/storage", "viewer").status, 404);
  server.SetStorage(Flash);
  EXPECT_EQ(link.Call("GET", "/v1/storage", "").status, 403);

  iot::web::Api api(&link, [] { return std::string("token"); });
  const auto now = std::chrono::steady_clock::now();
  const auto send = [&api, now](const iot::web::Request& request) {
    return api.Handle(request, now).response.value_or(iot::web::Response{});
  };
  const iot::web::Request read{"GET", "/api/v1/storage", {}, "", ""};
  EXPECT_EQ(send(read).status, 401);
  iot::web::Request login{"POST", "/api/v1/auth/login", {}, "", ""};
  login.body = R"({"id":"admin","password":"admin"})";
  const auto session = send(login).set_cookie;
  iot::web::Request signed_in = read;
  signed_in.cookie = session.substr(0, session.find(';'));
  const auto reply = send(signed_in);
  EXPECT_EQ(reply.status, 200);
  EXPECT_NE(reply.body.find("\"ota_0\""), std::string::npos) << reply.body;
}

}  // namespace
