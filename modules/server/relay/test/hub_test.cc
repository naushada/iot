#include "relay/hub.h"

#include <gtest/gtest.h>

#include <chrono>
#include <map>
#include <string>
#include <vector>

#include "relay/frame.h"
#include "relay/http.h"

namespace {

using iot::relay::Frame;
using iot::relay::Hub;
using iot::relay::Now;
using iot::relay::Parse;
using iot::relay::Request;
using std::chrono::minutes;
using std::chrono::seconds;

Now At(seconds offset) {
  return {iot::relay::Clock::time_point(seconds(1800000000)) + offset,
          iot::relay::Sessions::TimePoint(offset)};
}

struct FakeIo final : iot::relay::HubIo {
  void Answer(std::uint64_t browser, const std::string& response) override {
    answers[browser] = response;
  }
  void ToBoard(const std::string& endpoint,
               const std::string& message) override {
    const auto frame = iot::relay::DecodeFrame(message, 65536);
    ASSERT_TRUE(frame);
    sent.push_back({endpoint, *frame});
  }
  void CloseBoard(const std::string& endpoint) override {
    closed.push_back(endpoint);
  }
  void Store(const std::string& wanted_json) override { stored = wanted_json; }

  std::string Status(std::uint64_t browser) const {
    const auto found = answers.find(browser);
    return found == answers.end() ? "" : found->second.substr(9, 3);
  }

  std::map<std::uint64_t, std::string> answers;
  std::vector<std::pair<std::string, Frame>> sent;
  std::vector<std::string> closed;
  std::string stored;
};

Request For(const std::string& endpoint, const std::string& action = {}) {
  Request out{"GET", "/index.html", {{"x-relay-endpoint", endpoint}}, ""};
  if (!action.empty()) out.headers.emplace_back("x-relay-action", action);
  return out;
}

class HubTest : public testing::Test {
 protected:
  // A browser asks for the board, then the board connects with the token.
  void Connect(const std::string& endpoint, seconds at) {
    hub.Browser(1000, For(endpoint), At(at));
    ASSERT_TRUE(
        hub.BoardConnect(endpoint, "t" + std::to_string(tokens), At(at)));
  }

  FakeIo io;
  int tokens{0};
  Hub hub{&io, [this] { return "t" + std::to_string(++tokens); }};
};

TEST_F(HubTest, AsksForABoardThenPassesRequestsAndAnswers) {
  hub.Browser(1, For("aa"), At(seconds(0)));
  EXPECT_EQ(io.Status(1), "503");
  EXPECT_NE(io.answers[1].find("X-Relay-State: waiting"), std::string::npos);
  EXPECT_NE(io.stored.find("\"token\":\"t1\""), std::string::npos);
  EXPECT_FALSE(hub.BoardConnect("aa", "wrong", At(seconds(1))));
  ASSERT_TRUE(hub.BoardConnect("aa", "t1", At(seconds(1))));
  EXPECT_EQ(io.stored, "[]");

  hub.Browser(2, For("aa"), At(seconds(2)));
  ASSERT_EQ(io.sent.size(), 1U);
  EXPECT_EQ(io.sent[0].first, "aa");
  EXPECT_EQ(io.sent[0].second.http,
            "GET /index.html HTTP/1.1\r\ncontent-length: 0\r\n\r\n");
  EXPECT_TRUE(hub.BoardMessage(
      "aa",
      iot::relay::EncodeFrame({io.sent[0].second.id, "HTTP/1.1 200 OK"})));
  EXPECT_EQ(io.answers[2], "HTTP/1.1 200 OK");
}

TEST_F(HubTest, ABoardCannotAnswerAnotherBoardsRequest) {
  Connect("aa", seconds(0));
  Connect("bb", seconds(0));
  hub.Browser(1, For("aa"), At(seconds(1)));
  const auto id = io.sent.back().second.id;
  EXPECT_TRUE(hub.BoardMessage("bb", iot::relay::EncodeFrame({id, "forged"})));
  EXPECT_EQ(io.answers.count(1), 0U);
  EXPECT_FALSE(hub.BoardMessage("bb", "x"));  // Not a frame.
}

TEST_F(HubTest, FailsRequestsWhenTheBoardLeavesOrIsSilent) {
  Connect("aa", seconds(0));
  hub.Browser(1, For("aa"), At(seconds(1)));
  hub.Tick(At(seconds(70)));
  EXPECT_EQ(io.Status(1), "");
  hub.Tick(At(seconds(71)));
  EXPECT_EQ(io.Status(1), "504");
  hub.Browser(2, For("aa"), At(seconds(72)));
  hub.BoardClosed("aa");
  EXPECT_EQ(io.Status(2), "502");
}

TEST_F(HubTest, WaitsWhileTheBoardIsStillSendingButNotForEver) {
  Connect("aa", seconds(0));
  Connect("bb", seconds(0));
  hub.Browser(1, For("aa"), At(seconds(0)));
  hub.Browser(2, For("bb"), At(seconds(0)));
  // Part of a reply from "aa" arrives every minute.
  for (int i = 1; i <= 9; ++i) {
    hub.BoardReceiving("aa", At(minutes(i)));
    hub.Tick(At(minutes(i) + seconds(5)));
  }
  EXPECT_EQ(io.Status(1), "");
  EXPECT_EQ(io.Status(2), "504");  // Another board's reply does not count.
  hub.BoardReceiving("aa", At(minutes(9) + seconds(50)));
  hub.Tick(At(minutes(10)));
  EXPECT_EQ(io.Status(1), "504");
}

TEST_F(HubTest, WaitsAsLongAsItIsTold) {
  hub.SetLimits(seconds(5), seconds(1));  // A cap below the wait is raised.
  Connect("aa", seconds(0));
  hub.Browser(1, For("aa"), At(seconds(0)));
  hub.BoardReceiving("aa", At(seconds(4)));
  hub.Tick(At(seconds(4)));
  EXPECT_EQ(io.Status(1), "");
  hub.Tick(At(seconds(5)));
  EXPECT_EQ(io.Status(1), "504");
}

TEST_F(HubTest, LimitsWhatOneBoardMayHaveUnanswered) {
  Connect("aa", seconds(0));
  for (std::uint64_t i = 1; i <= iot::relay::kMaxPending; ++i) {
    hub.Browser(i, For("aa"), At(seconds(1)));
  }
  hub.Browser(100, For("aa"), At(seconds(1)));
  EXPECT_EQ(io.Status(100), "503");
  hub.BrowserGone(1);
  hub.Browser(101, For("aa"), At(seconds(1)));
  EXPECT_EQ(io.Status(101), "");  // Sent on.
}

TEST_F(HubTest, ClosesABoardNobodyUses) {
  Connect("aa", seconds(0));
  hub.Browser(1, For("aa"), At(seconds(10)));
  hub.Tick(At(minutes(5)));
  EXPECT_TRUE(io.closed.empty());
  hub.Tick(At(minutes(5) + seconds(10)));
  EXPECT_EQ(io.closed, std::vector<std::string>{"aa"});
}

TEST_F(HubTest, ANewConnectionReplacesTheOldOne) {
  Connect("aa", seconds(0));
  hub.BoardClosed("aa");
  Connect("aa", seconds(1));
  EXPECT_TRUE(io.closed.empty());
}

TEST_F(HubTest, CancelsAndExpiresTheWait) {
  hub.Browser(1, For("aa"), At(seconds(0)));
  hub.Browser(2, For("aa", "cancel"), At(seconds(1)));
  EXPECT_EQ(io.Status(2), "200");
  EXPECT_EQ(io.stored, "[]");
  hub.Browser(3, For("bb"), At(seconds(1)));
  hub.Tick(At(minutes(6)));
  EXPECT_EQ(io.stored, "[]");
  EXPECT_FALSE(hub.BoardConnect("bb", "t2", At(minutes(6))));
}

TEST_F(HubTest, RefusesABadName) {
  for (const char* name : {"", "a b", "a/b", "a\"b"}) {
    hub.Browser(1, For(name), At(seconds(0)));
    EXPECT_EQ(io.Status(1), "400") << name;
  }
}

Parse Parsed(const std::string& input, Request* out, std::size_t* used) {
  return iot::relay::ParseRequest(input, 8, out, used);
}

TEST(Http, ReadsOneRequestAndSaysHowLongItWas) {
  Request request;
  std::size_t used = 0;
  const std::string one =
      "POST /a?b=1 HTTP/1.1\r\nHost: x\r\nContent-Length: 2\r\n\r\nhi";
  for (std::size_t size = 0; size < one.size(); ++size) {
    EXPECT_EQ(Parsed(one.substr(0, size), &request, &used), Parse::kMore);
  }
  ASSERT_EQ(Parsed(one + "next", &request, &used), Parse::kDone);
  EXPECT_EQ(used, one.size());
  EXPECT_EQ(request.method, "POST");
  EXPECT_EQ(request.target, "/a?b=1");
  EXPECT_EQ(request.Header("host"), "x");
  EXPECT_EQ(request.body, "hi");
}

TEST(Http, RefusesWhatItWillNotForward) {
  Request request;
  std::size_t used = 0;
  for (const char* bad :
       {"GET\r\n\r\n", "GET / FTP/1.0\r\n\r\n", "GET / HTTP/1.1\r\nbad\r\n\r\n",
        "GET / HTTP/1.1\r\nA: 1\nB: 2\r\n\r\n",
        "GET / HTTP/1.1\r\nContent-Length: 9\r\n\r\n",
        "GET / HTTP/1.1\r\nContent-Length: -1\r\n\r\n",
        "GET / HTTP/1.1\r\nContent-Length: 1\r\nContent-Length: 2\r\n\r\nab",
        "GET / HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n"}) {
    EXPECT_EQ(Parsed(bad, &request, &used), Parse::kBad) << bad;
  }
  EXPECT_EQ(Parsed(std::string(9000, 'a'), &request, &used), Parse::kBad);
}

TEST(Http, DoesNotForwardTheRelaysOwnHeaders) {
  const Request request{
      "GET",
      "/",
      {{"x-relay-endpoint", "aa"}, {"connection", "close"}, {"cookie", "a=1"}},
      ""};
  EXPECT_EQ(iot::relay::Forwarded(request),
            "GET / HTTP/1.1\r\ncookie: a=1\r\ncontent-length: 0\r\n\r\n");
}

}  // namespace
