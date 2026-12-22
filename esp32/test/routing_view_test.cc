// The JSON form of the interface and route rows.
#include "routing_view.h"

#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "nlohmann/json.hpp"

namespace {

TEST(RoutingView, WritesAnInterface) {
  const nlohmann::json json =
      iot::IfaceEntry{"wlan0", true, "192.168.1.11/24", "aa:bb:cc:dd:ee:ff"};
  EXPECT_EQ(json, nlohmann::json::parse(
                      R"({"name":"wlan0","state":"UP",
                          "ip":"192.168.1.11/24","mac":"aa:bb:cc:dd:ee:ff"})"));
  const auto back = json.get<iot::IfaceEntry>();
  EXPECT_EQ(nlohmann::json(back), json);
}

TEST(RoutingView, LeavesOutEmptyRouteFields) {
  const nlohmann::json json =
      iot::RouteEntry{"default", "192.168.1.1", "wlan0", "dhcp", "", ""};
  EXPECT_EQ(json, nlohmann::json::parse(
                      R"({"dst":"default","gateway":"192.168.1.1",
                          "dev":"wlan0","proto":"dhcp"})"));
  EXPECT_EQ(nlohmann::json(json.get<iot::RouteEntry>()), json);
}

TEST(RoutingView, EscapesText) {
  const nlohmann::json json = iot::IfaceEntry{"a\"b", false, "", ""};
  EXPECT_EQ(nlohmann::json::parse(json.dump())["name"], "a\"b");
  EXPECT_EQ(json["state"], "DOWN");
}

std::vector<iot::Netif> Netifs(const std::string& uplink) {
  return {
      {"ap0", true, "192.168.4.1", "192.168.4.1/24", "192.168.4.0/24", "aa"},
      {uplink, false, "10.0.0.2", "10.0.0.2/24", "10.0.0.0/24", "bb"},
      {"eth9", false, "", "", "", "cc"}};
}

TEST(RoutingView, ListsUplinksBeforeTheLanAndShowsDownOnes) {
  const nlohmann::json rows = iot::IfaceRows(Netifs("eth0"));
  EXPECT_EQ(rows, nlohmann::json::parse(R"([
      {"name":"eth0","state":"UP","ip":"10.0.0.2/24","mac":"bb"},
      {"name":"eth9","state":"DOWN","ip":"","mac":""},
      {"name":"ap0","state":"UP","ip":"192.168.4.1/24","mac":"aa"}])"));
}

TEST(RoutingView, RoutesThroughTheActiveUplinkWhateverTheBearer) {
  const std::pair<const char*, const char*> bearers[] = {
      {"wlan0", "dhcp"}, {"eth0", "dhcp"}, {"wwan0", "static"}};
  for (const auto& [name, proto] : bearers) {
    const auto routes = iot::RouteRows(Netifs(name), name, "10.0.0.1");
    ASSERT_EQ(routes.size(), 3U) << name;
    EXPECT_EQ(routes[0].dst, "default");
    EXPECT_EQ(routes[0].gateway, "10.0.0.1");
    EXPECT_EQ(routes[0].dev, name);
    EXPECT_EQ(routes[0].proto, proto);
    EXPECT_EQ(routes[1].dst, "10.0.0.0/24");
    EXPECT_EQ(routes[1].prefsrc, "10.0.0.2");
    EXPECT_EQ(routes[2].dev, "ap0");
  }
}

TEST(RoutingView, KeepsOnlyTheLanRouteWithoutAnUplink) {
  const auto routes = iot::RouteRows(Netifs("eth0"), "", "");
  ASSERT_EQ(routes.size(), 1U);
  EXPECT_EQ(routes[0].dev, "ap0");
}

}  // namespace
