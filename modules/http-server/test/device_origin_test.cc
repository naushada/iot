#include <gtest/gtest.h>

#include <chrono>
#include <string>

#include "device_origin.h"

namespace {

using http_server::origin::ForeignOrigin;
using http_server::origin::Grant;
using http_server::origin::Handoff;
using http_server::origin::HostLabel;
using http_server::origin::HostName;
using http_server::origin::HostPort;
using http_server::origin::IsDeviceHost;
using http_server::origin::Label;
using std::chrono::seconds;

const Handoff::TimePoint kNow{std::chrono::hours(1000)};

Grant GrantFor(const std::string& label) {
  return {label, "esp", "acme", "console"};
}

TEST(DeviceOrigin, HostNamesAreCompared) {
  EXPECT_EQ(HostName("D-1.Example.ORG.:8443"), "d-1.example.org");
  EXPECT_EQ(HostPort("example.org:8443"), ":8443");
  EXPECT_EQ(HostPort("example.org"), "");
  EXPECT_EQ(HostPort("[::1]"), "");
  EXPECT_EQ(HostLabel("d-1.example.org:8443", "example.org"), "d-1");
}

TEST(DeviceOrigin, EveryNameUnderTheDomainIsADeviceHost) {
  EXPECT_TRUE(IsDeviceHost("d-1.example.org", "example.org"));
  EXPECT_TRUE(IsDeviceHost("a.b.example.org.:443", "example.org"));
  EXPECT_FALSE(IsDeviceHost("example.org", "example.org"));
  EXPECT_FALSE(IsDeviceHost("badexample.org", "example.org"));
  EXPECT_FALSE(IsDeviceHost("10.0.0.1", "example.org"));
  EXPECT_FALSE(IsDeviceHost("d-1.example.org", ""));
}

TEST(DeviceOrigin, TheLabelNamesTheDevice) {
  EXPECT_EQ(Label("0123456789ab"), "iot-0123456789ab");
  EXPECT_EQ(Label("rpi-10000000abcd"), "iot-rpi-10000000abcd");
}

TEST(DeviceOrigin, ANameAHostCannotHoldStaysUnique) {
  const auto colon = Label("urn:dev:42");
  EXPECT_EQ(colon.rfind("iot-urn-dev-42--", 0), 0u) << colon;
  EXPECT_NE(colon, Label("urn.dev.42"));
  EXPECT_NE(Label("AB12"), Label("ab12"));
  // A plain name cannot be made to look like a suffixed one.
  EXPECT_NE(Label(colon.substr(4)), colon);

  for (const std::string endpoint :
       {std::string(200, 'a'), std::string("::::"), std::string()}) {
    const auto label = Label(endpoint);
    EXPECT_LE(label.size(), 63u);
    EXPECT_NE(label.back(), '-');
    EXPECT_EQ(label.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-"),
              std::string::npos)
        << label;
  }
  EXPECT_NE(Label(std::string(200, 'a')), Label(std::string(201, 'a')));
}

TEST(DeviceOrigin, AnotherOriginIsForeign) {
  EXPECT_FALSE(ForeignOrigin({{"host", "example.org"}}));
  EXPECT_FALSE(ForeignOrigin(
      {{"host", "example.org"}, {"origin", "https://example.org"}}));
  EXPECT_FALSE(ForeignOrigin(
      {{"host", "example.org:443"}, {"origin", "https://EXAMPLE.org"}}));
  EXPECT_TRUE(ForeignOrigin(
      {{"host", "example.org"}, {"origin", "https://d-1.example.org"}}));
  EXPECT_TRUE(ForeignOrigin(
      {{"host", "example.org"}, {"origin", "https://example.org:8443"}}));
  EXPECT_TRUE(ForeignOrigin({{"host", "example.org"}, {"origin", "null"}}));
  EXPECT_TRUE(ForeignOrigin({{"origin", "https://example.org"}}));
}

TEST(DeviceOrigin, ACodeOpensOneSessionOnItsOwnHost) {
  Handoff handoff;
  const auto code = handoff.Mint(GrantFor("d-1"), "/a?b=1", kNow);
  const auto opened = handoff.Redeem(code, "d-1", kNow + seconds(1));
  ASSERT_TRUE(opened);
  EXPECT_EQ(opened->path, "/a?b=1");
  EXPECT_NE(opened->token, code);
  EXPECT_FALSE(handoff.Redeem(code, "d-1", kNow + seconds(2)));

  const auto grant = handoff.Find(opened->token, "d-1", kNow + seconds(2));
  ASSERT_TRUE(grant);
  EXPECT_EQ(grant->endpoint, "esp");
  EXPECT_EQ(grant->tenant, "acme");
  EXPECT_FALSE(handoff.Find(opened->token, "d-2", kNow + seconds(2)));
  EXPECT_FALSE(handoff.Find(code, "d-1", kNow + seconds(2)));
}

TEST(DeviceOrigin, ACodeForAnotherHostOrTooOldIsRefused) {
  Handoff handoff;
  const auto wrong = handoff.Mint(GrantFor("d-1"), "/", kNow);
  EXPECT_FALSE(handoff.Redeem(wrong, "d-2", kNow));
  EXPECT_FALSE(handoff.Redeem(wrong, "d-1", kNow));  // spent by the attempt

  const auto old = handoff.Mint(GrantFor("d-1"), "/", kNow);
  EXPECT_FALSE(handoff.Redeem(old, "d-1", kNow + Handoff::kCodeLife));
}

TEST(DeviceOrigin, ASessionExpires) {
  Handoff handoff;
  const auto opened =
      handoff.Redeem(handoff.Mint(GrantFor("d-1"), "/", kNow), "d-1", kNow);
  ASSERT_TRUE(opened);
  EXPECT_FALSE(
      handoff.Find(opened->token, "d-1", kNow + Handoff::kSessionLife));
}

TEST(DeviceOrigin, OnlyALocalPathIsFollowed) {
  Handoff handoff;
  for (const std::string path :
       {"//evil.example", "https://evil.example", "/\\evil.example",
        "/a\r\nSet-Cookie: x=1", ""}) {
    const auto opened = handoff.Redeem(
        handoff.Mint(GrantFor("d-1"), path, kNow), "d-1", kNow);
    ASSERT_TRUE(opened);
    EXPECT_EQ(opened->path, "/") << path;
  }
}

}  // namespace
