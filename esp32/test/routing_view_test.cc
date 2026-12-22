// The JSON form of the interface and route rows.
#include "routing_view.h"

#include <gtest/gtest.h>

#include <string>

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

}  // namespace
