#include <gtest/gtest.h>

#include <string>

#include "relay_route.h"

namespace {

using http_server::relay::Choose;
using Kind = http_server::relay::Route::Kind;

const char* const kEndpoints =
    R"([{"endpoint":"vpn","dev_tun_ip":"10.9.0.6"},
        {"endpoint":"down","dev_tun_ip":""},
        {"endpoint":"esp"}])";

TEST(RelayRoute, ATunnelThatIsUpWins) {
  const auto route = Choose(kEndpoints, "[]", "vpn");
  EXPECT_EQ(route.kind, Kind::kTunnel);
  EXPECT_EQ(route.tunnel_ip, "10.9.0.6");
}

TEST(RelayRoute, TheRelayIsOnUnlessSwitchedOff) {
  EXPECT_EQ(Choose(kEndpoints, "[]", "esp").kind, Kind::kRelay);
  EXPECT_EQ(Choose(kEndpoints, "[]", "down").kind, Kind::kRelay);
  EXPECT_EQ(Choose(kEndpoints, R"(["esp"])", "esp").kind, Kind::kUnreachable);
  EXPECT_EQ(Choose(kEndpoints, "damaged", "esp").kind, Kind::kUnreachable);
}

TEST(RelayRoute, OnlyTheCallersDevicesExist) {
  EXPECT_EQ(Choose(kEndpoints, "[]", "other").kind, Kind::kUnknown);
  EXPECT_EQ(Choose("[]", "[]", "esp").kind, Kind::kUnknown);
  EXPECT_EQ(Choose("damaged", "[]", "esp").kind, Kind::kUnknown);
}

TEST(RelayRoute, WaitingPageCancelsOnTheDeviceHost) {
  const auto page = http_server::relay::WaitingPage();
  EXPECT_NE(page.find("action=\"/__relay/cancel\""), std::string::npos);
}

TEST(RelayRoute, CancelledPageOffersAnotherTry) {
  const auto page = http_server::relay::CancelledPage();
  EXPECT_NE(page.find("href=\"/\""), std::string::npos);
}

}  // namespace
