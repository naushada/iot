#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "dns_message.h"
#include "responder.h"

namespace {

using iot::mdns::Answer;
using iot::mdns::DecodeQuery;
using iot::mdns::HostLabel;
using iot::mdns::Identity;
using iot::mdns::Type;

constexpr std::uint32_t kAddress = 0x0A140001;  // 10.20.0.1

const Identity device_identity{"iot-dev1", {{"_http._tcp", 80}}};

std::vector<std::uint8_t> Ask(const std::string& name, Type type,
                              std::uint16_t id = 0) {
  std::vector<std::uint8_t> out = {static_cast<std::uint8_t>(id >> 8),
                                   static_cast<std::uint8_t>(id),
                                   0,
                                   0,
                                   0,
                                   1,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0,
                                   0};
  const auto encoded = iot::mdns::EncodeName(name);
  out.insert(out.end(), encoded.begin(), encoded.end());
  out.insert(out.end(), {0, static_cast<std::uint8_t>(type), 0, 1});
  return out;
}

int Count(const std::vector<std::uint8_t>& reply, int section) {
  return (reply[4 + 2 * section] << 8) | reply[5 + 2 * section];
}

bool Holds(const std::vector<std::uint8_t>& reply,
           const std::vector<std::uint8_t>& part) {
  return std::string(reply.begin(), reply.end())
             .find(std::string(part.begin(), part.end())) != std::string::npos;
}

TEST(Mdns, HostLabel) {
  EXPECT_EQ(HostLabel("", "ESP32-DEVKIT-01", "aa"), "iot-esp32-devkit-01");
  EXPECT_EQ(HostLabel("", "", "5a0d94"), "iot-5a0d94");
  EXPECT_EQ(HostLabel("", "A b_.c!", "x"), "iot-a-b-c");
  EXPECT_EQ(HostLabel("", std::string(100, 'a'), "x").size(), 63U);
  EXPECT_EQ(HostLabel("kitchen", "ESP32-DEVKIT-01", "aa"), "kitchen");
}

TEST(Mdns, HostNameRules) {
  for (const char* good : {"", "a", "kitchen-2"}) {
    EXPECT_TRUE(iot::mdns::HostNameError(good).empty()) << good;
  }
  for (const char* bad : {"Kitchen", "a b", "a.local", "-a", "a-"}) {
    EXPECT_FALSE(iot::mdns::HostNameError(bad).empty()) << bad;
  }
  EXPECT_FALSE(iot::mdns::HostNameError(std::string(64, 'a')).empty());
}

TEST(Mdns, AnswersItsNameInAnyCase) {
  const auto reply =
      Answer(device_identity, kAddress, Ask("IOT-Dev1.local", Type::kA), false);
  ASSERT_FALSE(reply.empty());
  EXPECT_EQ(Count(reply, 1), 1);
  // The A record's length and address.
  EXPECT_TRUE(Holds(reply, {0, 4, 10, 20, 0, 1}));
}

TEST(Mdns, SaysThereIsNoIpv6Address) {
  const auto reply = Answer(device_identity, kAddress,
                            Ask("iot-dev1.local", Type::kAaaa), false);
  ASSERT_FALSE(reply.empty());
  EXPECT_EQ(Count(reply, 1), 1);
  // NSEC type, and the bitmap naming A alone.
  EXPECT_TRUE(Holds(reply, {0, 47, 0x80, 1}));
  EXPECT_TRUE(Holds(reply, {0, 1, 0x40}));
  EXPECT_EQ(Count(reply, 3), 1);  // The A record comes along.
}

TEST(Mdns, AnswersServiceBrowsing) {
  const auto reply = Answer(device_identity, kAddress,
                            Ask("_http._tcp.local", Type::kPtr), false);
  ASSERT_FALSE(reply.empty());
  EXPECT_EQ(Count(reply, 1), 1);
  EXPECT_EQ(Count(reply, 3), 3);
  EXPECT_TRUE(Answer(device_identity, kAddress,
                     Ask("_https._tcp.local", Type::kPtr), false)
                  .empty());
}

TEST(Mdns, LegacyAskerGetsItsIdAndQuestion) {
  const auto reply = Answer(device_identity, kAddress,
                            Ask("iot-dev1.local", Type::kA, 0x1234), true);
  ASSERT_FALSE(reply.empty());
  EXPECT_EQ(reply[0], 0x12);
  EXPECT_EQ(reply[1], 0x34);
  EXPECT_EQ(Count(reply, 0), 1);
  // Class IN without the flush bit, then a 10 s life.
  EXPECT_TRUE(Holds(reply, {0, 1, 0, 1, 0, 0, 0, 10}));
}

TEST(Mdns, SilentOnOthersAndOnRubbish) {
  EXPECT_TRUE(
      Answer(device_identity, kAddress, Ask("other.local", Type::kA), false)
          .empty());
  auto response = Ask("iot-dev1.local", Type::kA);
  response[2] = 0x84;
  EXPECT_FALSE(DecodeQuery(response));
  EXPECT_FALSE(DecodeQuery(std::vector<std::uint8_t>{1, 2, 3}));
  // A name that points at itself.
  EXPECT_FALSE(DecodeQuery(std::vector<std::uint8_t>{
      0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0xC0, 12, 0, 1, 0, 1}));
  auto cut = Ask("iot-dev1.local", Type::kA);
  cut.resize(cut.size() - 3);
  EXPECT_FALSE(DecodeQuery(cut));
}

TEST(Mdns, DescribesWhatItGetsAndSends) {
  const auto query = Ask("iot-dev1.local", Type::kA);
  EXPECT_EQ(iot::mdns::Questions(query), "A iot-dev1.local");
  std::string sent;
  Answer(device_identity, kAddress, query, false, &sent);
  EXPECT_EQ(sent, "A iot-dev1.local 10.20.0.1, NSEC iot-dev1.local (only A)");
  iot::mdns::Announcement(device_identity, kAddress, false, &sent);
  EXPECT_NE(sent.find("PTR _http._tcp.local iot-dev1._http._tcp.local"),
            std::string::npos);
  EXPECT_NE(sent.find("port 80"), std::string::npos);
}

TEST(Mdns, GoodbyeHasNoLife) {
  const auto bye = iot::mdns::Announcement(device_identity, kAddress, true);
  EXPECT_EQ(Count(bye, 1), 5);
  EXPECT_FALSE(Holds(bye, {0, 0, 0, 120}));
}

}  // namespace
