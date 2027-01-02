#include "outbox.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <string>

namespace {

using server::lwm2m::outbox::kMaxResends;
using server::lwm2m::outbox::Outbox;
using std::chrono::seconds;

Outbox::Time At(int s) { return Outbox::Time{} + seconds(s); }

// A CON GET header with the message id, and a body to tell frames apart.
std::string Frame(std::uint16_t id, const std::string& body) {
  std::string frame{'\x40', '\x01', static_cast<char>(id >> 8),
                    static_cast<char>(id & 0xFF)};
  return frame + body;
}

TEST(OutboxTest, SendsOneAtATimeAndTheNextOnAcknowledgement) {
  Outbox box;
  box.Push("aa", {"10.0.0.1", 5000}, Frame(1, "one"), "a");
  box.Push("aa", {"10.0.0.1", 5000}, Frame(2, "two"), "b");
  auto sent = box.Due(At(0));
  ASSERT_EQ(sent.size(), 1U);
  EXPECT_EQ(sent[0].frame, Frame(1, "one"));
  EXPECT_EQ(sent[0].peer.port, 5000);
  EXPECT_TRUE(box.Due(At(1)).empty());
  EXPECT_TRUE(box.Acknowledged(9, At(1)).empty());
  sent = box.Acknowledged(1, At(1));
  ASSERT_EQ(sent.size(), 1U);
  EXPECT_EQ(sent[0].frame, Frame(2, "two"));
  EXPECT_TRUE(box.Acknowledged(2, At(2)).empty());
  EXPECT_TRUE(box.Due(At(100)).empty());
}

TEST(OutboxTest, HoldsBackTheNextRequestButNotTheOneInFlight) {
  Outbox box;
  box.Push("aa", {}, Frame(1, "one"), "a");
  box.Push("aa", {}, Frame(2, "two"), "b");
  ASSERT_EQ(box.Due(At(0)).size(), 1U);
  box.Hold({"aa"});
  EXPECT_EQ(box.Busy().count("aa"), 1U);
  EXPECT_EQ(box.Due(At(2)).size(), 1U);  // Resent.
  EXPECT_TRUE(box.Acknowledged(1, At(3)).empty());
  EXPECT_TRUE(box.Busy().empty());
  EXPECT_TRUE(box.Due(At(4)).empty());
  box.Hold({});
  const auto sent = box.Due(At(5));
  ASSERT_EQ(sent.size(), 1U);
  EXPECT_EQ(sent[0].frame, Frame(2, "two"));
}

TEST(OutboxTest, ResendsWithBackoffThenDropsAndMovesOn) {
  Outbox box;
  box.Push("aa", {}, Frame(1, "one"), "a");
  box.Push("aa", {}, Frame(2, "two"), "b");
  ASSERT_EQ(box.Due(At(0)).size(), 1U);
  int at = 0;
  for (int i = 0; i < kMaxResends; ++i) {
    at += 2 << i;  // 2, 4, 8, 16 seconds after the send before.
    EXPECT_TRUE(box.Due(At(at - 1)).empty());
    const auto sent = box.Due(At(at));
    ASSERT_EQ(sent.size(), 1U);
    EXPECT_EQ(sent[0].frame, Frame(1, "one"));
  }
  const auto sent = box.Due(At(at + 32));
  ASSERT_EQ(sent.size(), 1U);
  EXPECT_EQ(sent[0].frame, Frame(2, "two"));
}

TEST(OutboxTest, ANewerRequestReplacesAWaitingOneNotTheOneSent) {
  Outbox box;
  box.Push("aa", {}, Frame(1, "read"), "read");
  ASSERT_EQ(box.Due(At(0)).size(), 1U);
  box.Push("aa", {}, Frame(2, "read"), "read");
  box.Push("aa", {}, Frame(3, "write"), "write");
  box.Push("aa", {}, Frame(4, "read"), "read");
  auto sent = box.Acknowledged(1, At(1));
  ASSERT_EQ(sent.size(), 1U);
  EXPECT_EQ(sent[0].frame, Frame(4, "read"));
  sent = box.Acknowledged(4, At(1));
  ASSERT_EQ(sent.size(), 1U);
  EXPECT_EQ(sent[0].frame, Frame(3, "write"));
}

TEST(OutboxTest, AnUrgentRequestGoesAheadOfThoseNotSent) {
  Outbox box;
  box.Push("aa", {}, Frame(1, "a"), "a");
  box.Push("aa", {}, Frame(2, "b"), "b");
  ASSERT_EQ(box.Due(At(0)).size(), 1U);
  box.Push("aa", {}, Frame(3, "now"), "c", true);
  const auto sent = box.Acknowledged(1, At(1));
  ASSERT_EQ(sent.size(), 1U);
  EXPECT_EQ(sent[0].frame, Frame(3, "now"));
}

TEST(OutboxTest, DevicesDoNotWaitForEachOtherAndGoneOnesAreForgotten) {
  Outbox box;
  box.Push("aa", {}, Frame(1, "a"), "a");
  box.Push("bb", {}, Frame(2, "b"), "a");
  EXPECT_EQ(box.Due(At(0)).size(), 2U);
  box.Keep({"bb"});
  const auto sent = box.Due(At(2));
  ASSERT_EQ(sent.size(), 1U);
  EXPECT_EQ(sent[0].frame, Frame(2, "b"));
}

}  // namespace
