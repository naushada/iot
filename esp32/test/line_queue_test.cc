/// @file
/// @brief The line channel's queue: a slow reader loses nothing (#589).
#include "line_queue.h"

#include <gtest/gtest.h>

#include <chrono>
#include <map>
#include <string>
#include <vector>

#include "line.h"

namespace {

using iot::line::Encode;
using iot::line::Joiner;
using iot::line::Queue;

void PushEvent(Queue* queue, const std::string& path, const std::string& body) {
  for (const auto& text : Encode("* EVENT " + path, "*", body)) {
    queue->Push(text);
  }
}

// Every whole message in the queue, parts joined.
std::vector<std::string> Drain(Queue* queue) {
  std::vector<std::string> out;
  Joiner joiner;
  while (const auto text = queue->Pop(std::chrono::milliseconds(0))) {
    if (const auto whole = joiner.Feed(*text)) out.push_back(*whole);
  }
  return out;
}

// A JSON string of the given length.
std::string Value(std::size_t length, char fill) {
  return "\"" + std::string(length, fill) + "\"";
}

TEST(LineQueue, ABurstPastTheOldLimitKeepsEveryValue) {
  Queue queue;
  for (int i = 0; i < 200; ++i) {
    PushEvent(&queue, "/v1/state/key." + std::to_string(i), Value(300, 'a'));
  }
  queue.Push("1 200 {\"count\":200}");
  const auto messages = Drain(&queue);
  ASSERT_EQ(messages.size(), 201U);
  EXPECT_EQ(messages.front(), "* EVENT /v1/state/key.0 " + Value(300, 'a'));
  EXPECT_EQ(messages.back(), "1 200 {\"count\":200}");
}

TEST(LineQueue, LongValuesArriveWhole) {
  Queue queue;
  for (int i = 0; i < 4; ++i) {
    PushEvent(&queue, "/v1/config/cert." + std::to_string(i),
              Value(12000, 'c'));
  }
  const auto messages = Drain(&queue);
  ASSERT_EQ(messages.size(), 4U);
  for (int i = 0; i < 4; ++i) {
    EXPECT_EQ(messages[i], "* EVENT /v1/config/cert." + std::to_string(i) +
                               " " + Value(12000, 'c'));
  }
}

TEST(LineQueue, ANewerValueReplacesTheWaitingOne) {
  Queue queue;
  PushEvent(&queue, "/v1/state/a", Value(2000, '1'));
  PushEvent(&queue, "/v1/state/b", "1");
  PushEvent(&queue, "/v1/state/a", "2");
  queue.Push("7 200");
  EXPECT_EQ(Drain(&queue),
            (std::vector<std::string>{"* EVENT /v1/state/a 2",
                                      "* EVENT /v1/state/b 1", "7 200"}));
}

TEST(LineQueue, AReplyKeepsTheValuesThatCameBeforeIt) {
  Queue queue;
  PushEvent(&queue, "/v1/state/a", "1");
  queue.Push("7 200");
  PushEvent(&queue, "/v1/state/a", "2");
  PushEvent(&queue, "/v1/state/a", "3");
  EXPECT_EQ(Drain(&queue),
            (std::vector<std::string>{"* EVENT /v1/state/a 1", "7 200",
                                      "* EVENT /v1/state/a 3"}));
}

TEST(LineQueue, AValueBeingReadIsNotReplaced) {
  Queue queue;
  PushEvent(&queue, "/v1/state/a", Value(2000, '1'));
  Joiner joiner;
  const auto first = queue.Pop(std::chrono::milliseconds(0));
  ASSERT_TRUE(first);
  EXPECT_FALSE(joiner.Feed(first.value_or("")));
  PushEvent(&queue, "/v1/state/a", "2");
  std::vector<std::string> messages;
  while (const auto text = queue.Pop(std::chrono::milliseconds(0))) {
    if (const auto whole = joiner.Feed(*text)) messages.push_back(*whole);
  }
  EXPECT_EQ(messages,
            (std::vector<std::string>{"* EVENT /v1/state/a " + Value(2000, '1'),
                                      "* EVENT /v1/state/a 2"}));
}

TEST(LineQueue, AHalfSentValueIsNotHandedOut) {
  Queue queue;
  const auto lines = Encode("* EVENT /v1/state/a", "*", Value(2000, '1'));
  queue.Push(lines.front());
  EXPECT_FALSE(queue.Pop(std::chrono::milliseconds(0)));
  for (std::size_t i = 1; i < lines.size(); ++i) queue.Push(lines[i]);
  EXPECT_EQ(Drain(&queue).size(), 1U);
}

TEST(LineQueue, OnlyOldRequestsPastTheLimitAreDroppedAndWhole) {
  Queue queue;
  PushEvent(&queue, "/v1/state/a", "1");
  for (int i = 1; i <= 8; ++i) {
    for (const auto& text :
         Encode(std::to_string(i) + " PUT /v1/config/k admin",
                std::to_string(i), Value(12000, 'r'))) {
      queue.Push(text);
    }
  }
  const auto messages = Drain(&queue);
  EXPECT_GT(queue.Dropped(), 0U);
  ASSERT_EQ(messages.size(), 9U - queue.Dropped());
  EXPECT_EQ(messages.front(), "* EVENT /v1/state/a 1");
  EXPECT_EQ(messages.back(), "8 PUT /v1/config/k admin " + Value(12000, 'r'));
}

}  // namespace
