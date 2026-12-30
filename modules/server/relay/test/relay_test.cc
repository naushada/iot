#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

#include "relay/frame.h"
#include "relay/sessions.h"
#include "relay/wanted.h"
#include "relay/websocket.h"

namespace {

using iot::relay::Clock;
using iot::relay::Wanted;
namespace ws = iot::relay::ws;
using std::chrono::minutes;
using std::chrono::seconds;

const Clock::time_point kNow{seconds(1800000000)};

Wanted Numbered() {
  return Wanted([n = 0]() mutable { return "token" + std::to_string(++n); });
}

// A frame as a client sends it, masked.
std::string FromClient(ws::Opcode opcode, const std::string& payload,
                       bool fin = true) {
  std::string out = ws::Encode(opcode, payload);
  const std::size_t header = out.size() - payload.size();
  if (!fin) out[0] = static_cast<char>(out[0] & 0x7F);
  out[1] = static_cast<char>(out[1] | 0x80);
  const std::string mask = "\x11\x22\x33\x44";
  for (std::size_t i = header; i < out.size(); ++i) {
    out[i] = static_cast<char>(out[i] ^ mask[(i - header) % 4]);
  }
  out.insert(header, mask);
  return out;
}

TEST(Wanted, ATokenWorksOnceForItsOwnBoard) {
  auto wanted = Numbered();
  ASSERT_TRUE(wanted.Request("aa", kNow));
  ASSERT_TRUE(wanted.Request("bb", kNow));
  EXPECT_FALSE(wanted.Redeem("aa", "token2", kNow));  // The other board's.
  EXPECT_FALSE(wanted.Redeem("aa", "token", kNow));
  EXPECT_FALSE(wanted.Redeem("cc", "token1", kNow));
  EXPECT_TRUE(wanted.Redeem("aa", "token1", kNow));
  EXPECT_FALSE(wanted.Redeem("aa", "token1", kNow));
  EXPECT_FALSE(wanted.Find("aa"));
}

TEST(Wanted, ExpiresFiveMinutesAfterTheLastRequest) {
  auto wanted = Numbered();
  wanted.Request("aa", kNow);
  wanted.Request("aa", kNow + minutes(4));  // Same token, waits longer.
  EXPECT_FALSE(wanted.Expire(kNow + minutes(8)));
  EXPECT_EQ(wanted.Find("aa").value().token, "token1");
  EXPECT_FALSE(wanted.Redeem("aa", "token1", kNow + minutes(9)));
  EXPECT_TRUE(wanted.Expire(kNow + minutes(9)));
  EXPECT_FALSE(wanted.Find("aa"));
  wanted.Request("aa", kNow + minutes(10));
  EXPECT_EQ(wanted.Find("aa").value().token, "token2");
}

TEST(Wanted, CanBeCancelled) {
  auto wanted = Numbered();
  wanted.Request("aa", kNow);
  EXPECT_TRUE(wanted.Cancel("aa"));
  EXPECT_FALSE(wanted.Cancel("aa"));
  EXPECT_FALSE(wanted.Redeem("aa", "token1", kNow));
}

TEST(Wanted, RefusesWithoutANameOrAToken) {
  auto wanted = Numbered();
  EXPECT_FALSE(wanted.Request("", kNow));
  Wanted broken([] { return std::string(); });
  EXPECT_FALSE(broken.Request("aa", kNow));
  EXPECT_EQ(broken.ToJson(), "[]");
}

TEST(Wanted, SurvivesARestartThroughTheStoredValue) {
  auto wanted = Numbered();
  wanted.Request("aa", kNow);
  Wanted again;
  again.Load(wanted.ToJson(), kNow + minutes(1));
  EXPECT_TRUE(again.Redeem("aa", "token1", kNow + minutes(1)));
  again.Load(wanted.ToJson(), kNow + minutes(6));
  EXPECT_FALSE(again.Find("aa"));
}

TEST(Wanted, IgnoresADamagedStoredValue) {
  EXPECT_TRUE(iot::relay::ParseWanted("", kNow).empty());
  EXPECT_TRUE(iot::relay::ParseWanted("{}", kNow).empty());
  EXPECT_TRUE(iot::relay::ParseWanted(
                  R"([1,{},{"endpoint":"a","token":5,"expires":1900000000},
                      {"endpoint":"a","token":"t","expires":"soon"},
                      {"endpoint":"","token":"t","expires":1900000000}])",
                  kNow)
                  .empty());
}

TEST(Wanted, MakesLongDistinctTokens) {
  const auto token = iot::relay::RandomToken();
  EXPECT_EQ(token.size(), 64U);
  EXPECT_NE(token, iot::relay::RandomToken());
}

TEST(Sessions, IdleAfterFiveMinutesWithoutABrowser) {
  iot::relay::Sessions sessions;
  const iot::relay::Sessions::TimePoint start{};
  sessions.Opened("aa", start);
  sessions.Opened("bb", start);
  sessions.Used("bb", start + minutes(3));
  sessions.Used("cc", start);  // Not connected.
  EXPECT_FALSE(sessions.IsOpen("cc"));
  EXPECT_TRUE(sessions.Idle(start + minutes(4)).empty());
  EXPECT_EQ(sessions.Idle(start + minutes(5)), std::vector<std::string>{"aa"});
  sessions.Closed("aa");
  EXPECT_FALSE(sessions.IsOpen("aa"));
  EXPECT_EQ(sessions.Idle(start + minutes(8)), std::vector<std::string>{"bb"});
}

TEST(Frame, CarriesTheIdInNetworkOrder) {
  const auto bytes = iot::relay::EncodeFrame({0x01020304, "GET"});
  EXPECT_EQ(bytes, std::string("\x01\x02\x03\x04GET", 7));
  const auto frame = iot::relay::DecodeFrame(bytes, 3);
  ASSERT_TRUE(frame);
  EXPECT_EQ(frame->id, 0x01020304U);
  EXPECT_EQ(frame->http, "GET");
  EXPECT_FALSE(iot::relay::DecodeFrame(bytes, 2));
  EXPECT_FALSE(iot::relay::DecodeFrame("\x01\x02\x03\x04", 10));
}

TEST(WebSocket, ComputesTheAcceptKeyOfTheRfc) {
  EXPECT_EQ(ws::AcceptKey("dGhlIHNhbXBsZSBub25jZQ=="),
            "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");
}

TEST(WebSocket, ReadsAndWritesTheRfcExamples) {
  EXPECT_EQ(ws::Encode(ws::Opcode::kText, "Hello"), "\x81\x05Hello");
  ws::Decoder decoder(100);
  decoder.Feed("\x81\x85\x37\xfa\x21\x3d\x7f\x9f\x4d\x51\x58");
  const auto message = decoder.Next();
  ASSERT_TRUE(message);
  EXPECT_EQ(message->opcode, ws::Opcode::kText);
  EXPECT_EQ(message->payload, "Hello");
  EXPECT_FALSE(decoder.Next());
  EXPECT_FALSE(decoder.failed());
}

TEST(WebSocket, HandlesEveryLengthFormByteByByte) {
  for (const std::size_t size : {0U, 125U, 126U, 65535U, 65536U}) {
    const std::string payload(size, 'x');
    const auto wire = FromClient(ws::Opcode::kBinary, payload);
    ws::Decoder decoder(65536);
    // Byte by byte through the header, then the rest at once.
    std::size_t at = 0;
    for (; at < wire.size() && at < 20; ++at) {
      decoder.Feed(wire.substr(at, 1));
      if (at + 1 < wire.size()) {
        ASSERT_FALSE(decoder.Next()) << size;
      }
    }
    decoder.Feed(wire.substr(at));
    const auto message = decoder.Next();
    ASSERT_TRUE(message) << size;
    EXPECT_EQ(message->payload, payload) << size;
  }
}

TEST(WebSocket, ReassemblesFragmentsAroundAPing) {
  ws::Decoder decoder(100);
  decoder.Feed(FromClient(ws::Opcode::kBinary, "Hel", false) +
               FromClient(ws::Opcode::kPing, "?") +
               FromClient(ws::Opcode::kContinuation, "lo"));
  const auto ping = decoder.Next();
  ASSERT_TRUE(ping);
  EXPECT_EQ(ping->opcode, ws::Opcode::kPing);
  const auto message = decoder.Next();
  ASSERT_TRUE(message);
  EXPECT_EQ(message->opcode, ws::Opcode::kBinary);
  EXPECT_EQ(message->payload, "Hello");
}

TEST(WebSocket, ClosesOnAProtocolError) {
  const std::vector<std::string> bad = {
      ws::Encode(ws::Opcode::kText, "unmasked"),
      FromClient(ws::Opcode::kContinuation, "nothing started"),
      FromClient(ws::Opcode::kBinary, "a", false) +
          FromClient(ws::Opcode::kBinary, "b"),
      FromClient(ws::Opcode::kPing, "fragmented", false),
      FromClient(ws::Opcode::kPing, std::string(126, 'p')),
      FromClient(static_cast<ws::Opcode>(0x3), "reserved opcode"),
      FromClient(ws::Opcode::kBinary, std::string(11, 'x')),
      FromClient(ws::Opcode::kBinary, std::string(6, 'x'), false) +
          FromClient(ws::Opcode::kContinuation, std::string(5, 'x')),
  };
  for (std::size_t i = 0; i < bad.size(); ++i) {
    ws::Decoder decoder(10);
    decoder.Feed(bad[i]);
    EXPECT_FALSE(decoder.Next()) << i;
    EXPECT_TRUE(decoder.failed()) << i;
  }
}

TEST(WebSocket, RefusesAHugeLengthFromTheHeaderAlone) {
  ws::Decoder decoder(100);
  decoder.Feed(std::string("\x82\xff\xff\xff\xff\xff\xff\xff\xff\xff", 10));
  EXPECT_FALSE(decoder.Next());
  EXPECT_TRUE(decoder.failed());
}

}  // namespace
