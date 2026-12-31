// The board's relay connection, with the cloud's own WebSocket framing
// (modules/server/relay) standing in for iot-relayd.
#include "relay_client.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "api.h"
#include "core_link.h"
#include "http_server.h"
#include "relay.h"
#include "relay/frame.h"
#include "relay/websocket.h"
#include "relay_bridge.h"
#include "websocket_client.h"

namespace {

using std::chrono::milliseconds;
namespace cloud = iot::relay::ws;

constexpr char kToken[] = "0123456789abcdef";

// What both ends of one connection have written.
struct Wire {
  std::mutex mutex;
  std::string up;    // From the board.
  std::string down;  // From the cloud.
  bool closed{false};
  milliseconds slow{0};  // How long a large write takes: a weak link.

  void Send(const std::string& bytes) {
    const std::lock_guard<std::mutex> lock(mutex);
    down += bytes;
  }
  std::string Sent() {
    const std::lock_guard<std::mutex> lock(mutex);
    return up;
  }
};

class WireStream final : public iot::posix_port::Stream {
 public:
  explicit WireStream(std::shared_ptr<Wire> wire) : wire_(std::move(wire)) {}
  int Read(char* out, std::size_t size) override {
    const std::lock_guard<std::mutex> lock(wire_->mutex);
    const std::size_t count = std::min(size, wire_->down.size());
    if (count == 0) return wire_->closed ? -1 : 0;
    wire_->down.copy(out, count);
    wire_->down.erase(0, count);
    return static_cast<int>(count);
  }
  bool Write(const char* data, std::size_t size) override {
    if (size > 1000) std::this_thread::sleep_for(wire_->slow);
    const std::lock_guard<std::mutex> lock(wire_->mutex);
    wire_->up.append(data, size);
    return true;
  }

 private:
  std::shared_ptr<Wire> wire_;
};

template <typename Check>
bool Eventually(Check check) {
  for (int i = 0; i < 500; ++i) {
    if (check()) return true;
    std::this_thread::sleep_for(milliseconds(10));
  }
  return false;
}

// A relay client on its own thread, dialling an in-memory cloud.
struct Board {
  explicit Board(iot::posix_port::RelayClient::Limits limits = {})
      : client(
            &relay, &bridge,
            [this](const std::string& host) {
              dialled = host;
              return std::make_unique<WireStream>(wire);
            },
            limits) {
    relay.SetConnector(
        [this](const iot::RelayTarget& target) { client.Connect(target); });
    relay.Configure(true, false);
    thread = std::thread([this] { client.Run(); });
  }
  ~Board() {
    client.Stop();
    thread.join();
  }
  Board(const Board&) = delete;
  Board& operator=(const Board&) = delete;

  // Opens the relay and answers the upgrade as iot-relayd does.
  std::string Open() {
    relay.Open({"cloud.example", "ep1", kToken});
    EXPECT_TRUE(Eventually(
        [this] { return wire->Sent().find("\r\n\r\n") != std::string::npos; }));
    const std::string request = wire->Sent();
    const std::string name = "Sec-WebSocket-Key: ";
    const auto start = request.find(name) + name.size();
    const std::string key =
        request.substr(start, request.find("\r\n", start) - start);
    {
      const std::lock_guard<std::mutex> lock(wire->mutex);
      wire->up.clear();
    }
    wire->Send(
        "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
        "Sec-WebSocket-Accept: " +
        cloud::AcceptKey(key) + "\r\n\r\n");
    return request;
  }

  // The next frame from the board, unmasked by the cloud's decoder.
  std::optional<cloud::Message> Next() {
    std::optional<cloud::Message> out;
    Eventually([this, &out] {
      {
        const std::lock_guard<std::mutex> lock(wire->mutex);
        decoder.Feed(wire->up);
        wire->up.clear();
      }
      out = decoder.Next();
      return out.has_value() || decoder.failed();
    });
    return out;
  }

  void Request(std::uint32_t id, const std::string& http) {
    wire->Send(cloud::Encode(cloud::Opcode::kBinary,
                             iot::relay::EncodeFrame({id, http})));
  }

  std::shared_ptr<Wire> wire = std::make_shared<Wire>();
  cloud::Decoder decoder{std::size_t{2} * 1024 * 1024};
  std::string dialled;
  iot::Relay relay;
  iot::posix_port::RelayBridge bridge;
  iot::posix_port::RelayClient client;
  std::thread thread;
};

// Serves what the bridge holds, as the web task's pump does.
void Serve(iot::posix_port::RelayBridge* bridge,
           iot::posix_port::HttpServer* server) {
  while (auto request = bridge->Next()) server->Inject(std::move(request));
}

TEST(WebSocketClient, FramesAreUnderstoodByTheCloud) {
  cloud::Decoder decoder(1U << 20);
  for (const std::size_t size : {0U, 125U, 126U, 70000U}) {
    decoder.Feed(
        iot::ws::Encode(iot::ws::Opcode::kBinary, std::string(size, 'x')));
    const auto message = decoder.Next();
    EXPECT_EQ(message.value_or(cloud::Message{}).payload,
              std::string(size, 'x'))
        << size;
  }
  iot::ws::Decoder back(100);
  back.Feed(cloud::Encode(cloud::Opcode::kBinary, std::string(101, 'y')));
  EXPECT_FALSE(back.Next());
  EXPECT_TRUE(back.Failed());
}

TEST(WebSocketClient, RefusesHeadersThatWouldAddALine) {
  EXPECT_TRUE(
      iot::ws::UpgradeRequest("h", "/p", "k", {{"X", "a\r\nY: z"}}).empty());
  EXPECT_TRUE(iot::ws::UpgradeRequest("h x", "/p", "k", {}).empty());
  EXPECT_FALSE(iot::ws::Accepted(
      "HTTP/1.1 101 x\r\nSec-WebSocket-Accept: wrong\r\n\r\n", "k"));
}

TEST(RelayClient, ConnectsWithItsNameAndTokenAndAnswersPings) {
  Board board;
  const std::string request = board.Open();
  EXPECT_EQ(board.dialled, "cloud.example");
  EXPECT_EQ(request.rfind("GET /relay/v1 HTTP/1.1\r\n", 0), 0U);
  EXPECT_NE(request.find("X-Relay-Endpoint: ep1\r\n"), std::string::npos);
  EXPECT_NE(request.find(std::string("Authorization: Bearer ") + kToken),
            std::string::npos);
  ASSERT_TRUE(Eventually([&] { return board.relay.State() == "open"; }));

  board.wire->Send(cloud::Encode(cloud::Opcode::kPing, "hi"));
  const auto pong = board.Next();
  const cloud::Message got = pong.value_or(cloud::Message{});
  EXPECT_EQ(got.opcode, cloud::Opcode::kPong);
  EXPECT_EQ(got.payload, "hi");

  board.wire->Send(cloud::Encode(cloud::Opcode::kClose, ""));
  EXPECT_TRUE(Eventually([&] { return board.relay.State() == "idle"; }));
  EXPECT_FALSE(board.bridge.IsOpen());
}

TEST(RelayClient, FailsOnAWrongAnswerOrSilence) {
  Board refused;
  refused.wire->Send("HTTP/1.1 403 Forbidden\r\n\r\n");
  refused.relay.Open({"cloud.example", "ep1", kToken});
  EXPECT_TRUE(Eventually([&] { return refused.relay.State() == "failed"; }));

  Board quiet({milliseconds(2000), milliseconds(100)});
  quiet.Open();
  EXPECT_TRUE(Eventually([&] { return quiet.relay.State() == "failed"; }));
}

TEST(RelayClient, StaysOpenAfterAReplySlowerThanTheSilenceLimit) {
  Board board({milliseconds(2000), milliseconds(300)});
  board.wire->slow = milliseconds(600);
  board.Open();
  ASSERT_TRUE(Eventually([&] { return board.bridge.IsOpen(); }));
  board.Request(1, "GET / HTTP/1.1\r\n\r\n");
  std::unique_ptr<iot::posix_port::Stream> request;
  ASSERT_TRUE(Eventually([&] {
    request = board.bridge.Next();
    return request != nullptr;
  }));
  const std::string reply(4000, 'x');
  ASSERT_TRUE(request->Write(reply.data(), reply.size()));
  request.reset();  // Destroying it hands the reply over.
  ASSERT_TRUE(board.Next().has_value());
  std::this_thread::sleep_for(milliseconds(100));
  EXPECT_EQ(board.relay.State(), "open");
}

TEST(RelayClient, ClosesWhenTheRelayIsSwitchedOff) {
  Board board;
  board.Open();
  ASSERT_TRUE(Eventually([&] { return board.bridge.IsOpen(); }));
  board.relay.Configure(false, false);
  const auto close = board.Next();
  EXPECT_EQ(close.value_or(cloud::Message{}).opcode, cloud::Opcode::kClose);
  EXPECT_TRUE(Eventually([&] { return !board.bridge.IsOpen(); }));
}

TEST(RelayClient, ServesFilesAndLongPollsAtOnceButNoFirmwareUpload) {
  const auto www = std::filesystem::temp_directory_path() / "iot-relay-www";
  std::filesystem::remove_all(www);
  std::filesystem::create_directories(www);
  {
    std::ofstream(www / "index.html") << "<h1>device</h1>";
  }
  // A core that signs anyone in and says yes to the rest.
  std::vector<std::string> replies;
  iot::web::CoreLink link(
      [&replies](const std::string& line) {
        const std::string id = line.substr(0, line.find(' '));
        replies.push_back(id + " 200 {\"role\":\"Admin\"}");
      },
      [&replies](milliseconds) -> std::optional<std::string> {
        if (replies.empty()) return std::nullopt;
        std::string out = replies.front();
        replies.erase(replies.begin());
        return out;
      });
  iot::web::Api api(&link, [] { return std::string("session1"); });
  iot::posix_port::HttpServer server(&api, www.string());

  Board board;
  board.Open();
  ASSERT_TRUE(Eventually([&] { return board.bridge.IsOpen(); }));
  const auto answer = [&](std::uint32_t id) {
    std::optional<iot::relay::Frame> frame;
    EXPECT_TRUE(Eventually([&] {
      Serve(&board.bridge, &server);
      std::this_thread::sleep_for(milliseconds(5));
      {
        const std::lock_guard<std::mutex> lock(board.wire->mutex);
        board.decoder.Feed(board.wire->up);
        board.wire->up.clear();
      }
      const auto message = board.decoder.Next();
      if (message) {
        frame = iot::relay::DecodeFrame(message->payload, 1U << 20);
      }
      return frame.has_value();
    }));
    EXPECT_EQ(frame.value_or(iot::relay::Frame{}).id, id);
    return frame.value_or(iot::relay::Frame{}).http;
  };

  board.Request(7, "GET / HTTP/1.1\r\nHost: x\r\n\r\n");
  EXPECT_NE(answer(7).find("<h1>device</h1>"), std::string::npos);

  const std::string body = R"({"id":"admin","password":"p"})";
  board.Request(8, "POST /api/v1/auth/login HTTP/1.1\r\nContent-Length: " +
                       std::to_string(body.size()) + "\r\n\r\n" + body);
  const std::string login = answer(8);
  EXPECT_NE(login.find("; Secure"), std::string::npos) << login;

  // A long-poll is held; the request after it is answered first.
  const std::string cookie =
      "Cookie: " + login.substr(login.find("Set-Cookie: ") + 12,
                                login.find(';', login.find("Set-Cookie: ")) -
                                    login.find("Set-Cookie: ") - 12);
  board.Request(
      9, "GET /api/v1/db/get?key=iot.version&timeout=30 HTTP/1.1\r\n" + cookie +
             "\r\n\r\n");
  board.Request(10, "GET / HTTP/1.1\r\nHost: x\r\n\r\n");
  EXPECT_NE(answer(10).find("<h1>device</h1>"), std::string::npos);

  board.Request(11, "POST /api/v1/update?offset=0 HTTP/1.1\r\n" + cookie +
                        "\r\nContent-Length: 2\r\n\r\nab");
  EXPECT_NE(answer(11).find("403"), std::string::npos);
  std::filesystem::remove_all(www);
}

TEST(RelayBridge, BoundsTheWaitingRequestsAndDropsAClosedSessions) {
  iot::posix_port::RelayBridge bridge;
  bridge.Add(1, "x");  // Not open: ignored.
  EXPECT_FALSE(bridge.Next());
  bridge.SetOpen(true);
  for (std::uint32_t id = 0; id <= bridge.kMaxWaiting; ++id) {
    bridge.Add(id, "x");
  }
  const auto refused = bridge.Take();
  EXPECT_NE(refused.value_or(iot::posix_port::RelayBridge::Response{})
                .http.find("503"),
            std::string::npos);

  auto stream = bridge.Next();
  ASSERT_TRUE(stream);
  bridge.SetOpen(false);
  bridge.SetOpen(true);
  stream.reset();  // Belongs to the session that ended.
  EXPECT_FALSE(bridge.Take());
}

}  // namespace
