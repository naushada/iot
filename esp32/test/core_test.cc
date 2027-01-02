// Unit tests for the portable core, with the repo's own LwM2M server code
// standing in for the cloud.
#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "cloud_update.h"
#include "config_service.h"
#include "data_store.h"
#include "device_client.h"
#include "identity.h"
#include "lwm2m_bootstrap_server.hpp"
#include "lwm2m_coap_builder.hpp"
#include "lwm2m_registration.hpp"
#include "lwm2m_registration_server.hpp"
#include "nlohmann/json.hpp"
#include "relay.h"
#include "runner_config.h"
#include "stats.h"
#include "update_service.h"

namespace {

namespace coap = ::lwm2m::coap;
using std::chrono::milliseconds;
using std::chrono::seconds;

constexpr milliseconds kNoWait{0};
constexpr char kSerial[] = "a1b2c3d4e5f6";

TEST(CoapParse, ReadsOptionsTokenAndPayload) {
  std::ostringstream wire;
  coap::emit_header(wire, 0x1234, "ab", coap::METHOD_POST, coap::TYPE_CON);
  std::uint16_t previous = 0;
  coap::emit_option(wire, coap::OPT_URI_PATH, "rd", previous);
  coap::emit_option(wire, coap::OPT_URI_QUERY, "ep=abcdefghijklmnop", previous);
  wire.put(static_cast<char>(0xFF));
  wire << "body";

  CoAPAdapter parser;
  CoAPAdapter::CoAPMessage message;
  ASSERT_TRUE(parser.parseRequest(wire.str(), message));
  EXPECT_EQ(message.coapheader.msgid, 0x1234);
  EXPECT_EQ(message.tokens.size(), 2U);
  EXPECT_EQ(coap::join_uri(message, parser), "/rd");
  EXPECT_EQ(coap::get_query(message, parser, "ep"), "abcdefghijklmnop");
  EXPECT_EQ(message.payload, "body");
}

TEST(CoapParse, RejectsTruncatedInput) {
  CoAPAdapter parser;
  CoAPAdapter::CoAPMessage message;
  EXPECT_FALSE(parser.parseRequest("", message));
  // Token missing, short option, marker without payload.
  EXPECT_FALSE(
      parser.parseRequest(std::string("\x48\x01\x00\x01", 4), message));
  EXPECT_FALSE(
      parser.parseRequest(std::string("\x40\x01\x00\x01\xB4r", 6), message));
  EXPECT_FALSE(
      parser.parseRequest(std::string("\x40\x01\x00\x01\xFF", 5), message));
}

TEST(Identity, MatchesTheCloudRules) {
  // sha256("abc") begins ba7816bf8f01cfea414140de5dae2223.
  EXPECT_EQ(iot::BsIdentity("abc"), "ba7816bf8f01cfea414140de5dae2223");
  EXPECT_EQ(iot::HexToBytes("00fF").value_or(""), std::string("\x00\xff", 2));
  EXPECT_FALSE(iot::HexToBytes("abc"));
  EXPECT_FALSE(iot::HexToBytes("zz"));
  EXPECT_EQ(iot::ParseCoapsUri("coaps://dm:5683").value_or(iot::Uri{}).port,
            5683);
  EXPECT_EQ(iot::ParseCoapsUri("coaps://dm").value_or(iot::Uri{}).port, 5684);
  EXPECT_FALSE(iot::ParseCoapsUri("coap://dm:5683"));
  EXPECT_FALSE(iot::ParseCoapsUri("coaps://dm:70000"));
  EXPECT_EQ(iot::SerialFromMac({0x84, 0xc7, 0xbb, 0x0c, 0x59, 0x74}),
            "84c7bb0c5974");
}

// Plays both cloud servers, using the real server code under apps/.
class FakeCloud final : public iot::SecureChannel {
 public:
  bool Connect(const std::string& host, std::uint16_t /*port*/,
               const std::string& identity, const std::string& key) override {
    sessions.push_back(host + "|" + identity + "|" + key);
    inbox.clear();
    open = true;
    return true;
  }

  bool Send(const std::string& datagram) override {
    CoAPAdapter::CoAPMessage message;
    if (!parser.parseRequest(datagram, message)) return false;
    const std::string uri = coap::join_uri(message, parser);
    if (uri == "/bs" && message.coapheader.type == coap::TYPE_CON) {
      ++bs_requests;
      for (const auto& frame : bootstrap.handle(message, parser).frames) {
        Answer(frame);
      }
    } else if (uri.rfind("/rd", 0) == 0) {
      const auto out = server.handle(message, parser, "10.0.0.2", 40000);
      if (lose_register > 0) {
        --lose_register;
      } else if (!out.response.empty()) {
        Answer(out.response);
      }
    } else {
      from_device.push_back(datagram);
    }
    return true;
  }

  // Queues a reply, unless it is one of those to be lost on the way.
  void Answer(const std::string& datagram) {
    if (lose > 0) {
      --lose;
      return;
    }
    inbox.push_back(datagram);
  }

  std::optional<std::string> Receive(milliseconds /*timeout*/) override {
    if (inbox.empty()) return std::nullopt;
    auto datagram = inbox.front();
    inbox.pop_front();
    return datagram;
  }

  bool IsOpen() const override { return open; }
  void Close() override { open = false; }

  CoAPAdapter parser;
  lwm2m::bootstrap::Server bootstrap;
  lwm2m::RegistrationServer server{std::make_shared<lwm2m::ClientRegistry>()};
  std::deque<std::string> inbox;
  std::vector<std::string> sessions;
  std::vector<std::string> from_device;
  bool open{false};
  int lose{0};  // Replies still to drop.
  int bs_requests{0};
  int lose_register{0};
};

lwm2m::bootstrap::AccountProvisioning Account(const std::string& serial) {
  lwm2m::bootstrap::AccountProvisioning account;
  account.endpoint = serial;
  lwm2m::bootstrap::SecurityInstance security;
  security.iid = 1;
  security.serverUri = "coaps://dm:5683";
  security.securityMode = 0;
  security.identity = "rpi" + serial + "@cloud.local";
  security.secretKey = "30313233343536373839616263646566";  // Hex.
  security.shortServerId = 101;
  account.security.push_back(security);
  lwm2m::bootstrap::ServerInstance server;
  server.iid = 101;
  server.shortServerId = 101;
  server.lifetime = 90;
  account.server.push_back(server);
  return account;
}

TEST(DeviceClient, BootstrapsRegistersAndAnswersARead) {
  FakeCloud cloud;
  cloud.bootstrap.add_account(Account(kSerial));
  std::vector<std::string> states;
  iot::DeviceClient client(
      {kSerial, "coaps://bs:5684", "k", "", "9.9.9", "10.0.0.2"}, &cloud,
      [&states](const std::string& state) { states.push_back(state); });

  const auto now = std::chrono::steady_clock::now();
  for (int i = 0; i < 20 && client.state() != "registered"; ++i) {
    client.Poll(now, kNoWait);
  }

  EXPECT_EQ(states, (std::vector<std::string>{"bootstrapping", "bootstrapped",
                                              "dm-connecting", "dm-connected",
                                              "registered"}));
  ASSERT_EQ(cloud.sessions.size(), 2U);
  EXPECT_EQ(cloud.sessions[0], "bs|" + iot::BsIdentity(kSerial) + "|k");
  EXPECT_EQ(cloud.sessions[1],
            "dm|rpia1b2c3d4e5f6@cloud.local|0123456789abcdef");

  // The server reads the firmware version, /3/0/3.
  std::ostringstream wire;
  coap::emit_header(wire, 7, "t", coap::METHOD_GET, coap::TYPE_CON);
  std::uint16_t previous = 0;
  for (const char* segment : {"3", "0", "3"}) {
    coap::emit_option(wire, coap::OPT_URI_PATH, segment, previous);
  }
  cloud.inbox.push_back(wire.str());
  client.Poll(now, kNoWait);

  ASSERT_FALSE(cloud.from_device.empty());
  CoAPAdapter::CoAPMessage reply;
  ASSERT_TRUE(cloud.parser.parseRequest(cloud.from_device.back(), reply));
  EXPECT_EQ(reply.coapheader.code, coap::RSP_205_CONTENT);
  EXPECT_EQ(reply.payload, "9.9.9");
}

// Runs the client for `seconds`, one turn for each 100 ms.
void PollFor(iot::DeviceClient* client,
             std::chrono::steady_clock::time_point* now, int seconds) {
  for (int i = 0; i < seconds * 10; ++i) {
    *now += milliseconds(100);
    client->Poll(*now, kNoWait);
  }
}

TEST(DeviceClient, SendsBootstrapRequestAgainWhenTheAnswerIsLost) {
  FakeCloud cloud;
  cloud.bootstrap.add_account(Account(kSerial));
  cloud.lose = 5;  // The reply, the writes and Finish.
  iot::DeviceClient client({kSerial, "coaps://bs:5684", "k", "", "1.0.0", ""},
                           &cloud, {});
  auto now = std::chrono::steady_clock::now();
  PollFor(&client, &now, 1);
  EXPECT_EQ(cloud.bs_requests, 1);
  PollFor(&client, &now, 3);
  EXPECT_EQ(cloud.bs_requests, 2);
  EXPECT_EQ(client.state(), "registered");
}

TEST(DeviceClient, SendsRegisterAgainWhenTheAnswerIsLost) {
  FakeCloud cloud;
  cloud.bootstrap.add_account(Account(kSerial));
  iot::DeviceClient client({kSerial, "coaps://bs:5684", "k", "", "1.0.0", ""},
                           &cloud, {});
  cloud.lose_register = 1;
  auto now = std::chrono::steady_clock::now();
  PollFor(&client, &now, 1);
  EXPECT_NE(client.state(), "registered");
  PollFor(&client, &now, 3);
  EXPECT_EQ(client.state(), "registered");
  EXPECT_EQ(cloud.sessions.size(), 2U);  // No new handshake was needed.
}

constexpr char kToken[] = "0123456789abcdef";

// A relay that is allowed and records what it was asked to do.
struct FakeRelay {
  FakeRelay() {
    relay.SetConnector(
        [this](const iot::RelayTarget& target) { asked.push_back(target); });
    relay.Configure(true, false);
  }
  iot::Relay relay;
  std::vector<iot::RelayTarget> asked;
};

TEST(Relay, NeedsTheSwitchAChangedPasswordAndAConnector) {
  iot::Relay bare;
  bare.Configure(true, false);
  EXPECT_EQ(bare.State(), "off");
  EXPECT_FALSE(bare.Open({"cloud", "ep", kToken}));

  FakeRelay fake;
  EXPECT_EQ(fake.relay.State(), "idle");
  fake.relay.Configure(false, false);
  EXPECT_FALSE(fake.relay.Open({"cloud", "ep", kToken}));
  fake.relay.Configure(true, true);  // The default password.
  EXPECT_EQ(fake.relay.State(), "off");
  EXPECT_FALSE(fake.relay.Open({"cloud", "ep", kToken}));
  EXPECT_TRUE(fake.asked.empty());
}

TEST(Relay, RefusesATokenThatCouldAddAHeader) {
  FakeRelay fake;
  for (const std::string& bad : {std::string(), std::string("ab\r\nX: y"),
                                 std::string("abcg"), std::string(129, 'a')}) {
    EXPECT_FALSE(fake.relay.Open({"cloud", "ep", bad})) << bad;
  }
  EXPECT_FALSE(fake.relay.Open({"", "ep", kToken}));
  EXPECT_TRUE(fake.asked.empty());
}

TEST(Relay, IgnoresARepeatUnlessTheAttemptFailed) {
  using Link = iot::Relay::Link;
  FakeRelay fake;
  EXPECT_TRUE(fake.relay.Open({"cloud", "ep", kToken}));
  EXPECT_EQ(fake.relay.State(), "connecting");
  EXPECT_TRUE(fake.relay.Open({"cloud", "ep", kToken}));
  fake.relay.Report(kToken, Link::kOpen);
  EXPECT_TRUE(fake.relay.Open({"cloud", "ep", kToken}));
  EXPECT_EQ(fake.asked.size(), 1U);
  fake.relay.Report(kToken, Link::kFailed);
  EXPECT_TRUE(fake.relay.Open({"cloud", "ep", kToken}));
  EXPECT_EQ(fake.asked.size(), 2U);
  EXPECT_TRUE(fake.relay.Open({"cloud", "ep", "ff"}));
  fake.relay.Report(kToken, Link::kOpen);  // News of the replaced one.
  EXPECT_EQ(fake.relay.State(), "connecting");
  EXPECT_EQ(fake.asked.size(), 3U);
}

// Executes /33001/0/0 on a registered client and returns the response code.
int ExecuteOpen(FakeCloud* cloud, iot::DeviceClient* client,
                const std::string& token) {
  static std::uint16_t next = 1000;  // Each is a new request.
  std::ostringstream wire;
  coap::emit_header(wire, ++next, "r", coap::METHOD_POST, coap::TYPE_CON);
  std::uint16_t previous = 0;
  for (const char* segment : {"33001", "0", "0"}) {
    coap::emit_option(wire, coap::OPT_URI_PATH, segment, previous);
  }
  wire.put(static_cast<char>(0xFF));
  wire << token;
  cloud->from_device.clear();
  cloud->inbox.push_back(wire.str());
  client->Poll(std::chrono::steady_clock::now(), kNoWait);
  CoAPAdapter::CoAPMessage reply;
  if (cloud->from_device.empty() ||
      !cloud->parser.parseRequest(cloud->from_device.back(), reply)) {
    return 0;
  }
  return reply.coapheader.code;
}

TEST(DeviceClient, OpensTheRelayTowardsItsOwnServer) {
  FakeCloud cloud;
  cloud.bootstrap.add_account(Account(kSerial));
  FakeRelay fake;
  iot::DeviceClient client({kSerial, "coaps://bs:5684", "k", "", "1.0.0", ""},
                           &cloud, {}, &fake.relay);
  const auto now = std::chrono::steady_clock::now();
  for (int i = 0; i < 20 && client.state() != "registered"; ++i) {
    client.Poll(now, kNoWait);
  }

  EXPECT_EQ(ExecuteOpen(&cloud, &client, kToken), coap::RSP_204_CHANGED);
  ASSERT_EQ(fake.asked.size(), 1U);
  EXPECT_EQ(fake.asked[0].host, "dm");  // From coaps://dm:5683.
  EXPECT_EQ(fake.asked[0].endpoint, kSerial);
  EXPECT_EQ(fake.asked[0].token, kToken);

  fake.relay.Configure(false, false);
  EXPECT_NE(ExecuteOpen(&cloud, &client, "aa"), coap::RSP_204_CHANGED);
  EXPECT_EQ(fake.asked.size(), 1U);
}

// A request on a resource of instance 0; returns the response code. Without a
// message id it gets a new one, as the cloud gives each new request.
int Request(FakeCloud* cloud, iot::DeviceClient* client, std::uint8_t method,
            const char* object, const char* resource,
            const std::string& payload, std::uint16_t msgid = 0) {
  static std::uint16_t next = 100;
  std::ostringstream wire;
  coap::emit_header(wire, msgid != 0 ? msgid : ++next, "u", method,
                    coap::TYPE_CON);
  std::uint16_t previous = 0;
  for (const char* segment : {object, "0", resource}) {
    coap::emit_option(wire, coap::OPT_URI_PATH, segment, previous);
  }
  if (!payload.empty()) {
    wire.put(static_cast<char>(0xFF));
    wire << payload;
  }
  cloud->from_device.clear();
  cloud->inbox.push_back(wire.str());
  client->Poll(std::chrono::steady_clock::now(), kNoWait);
  CoAPAdapter::CoAPMessage reply;
  if (cloud->from_device.empty() ||
      !cloud->parser.parseRequest(cloud->from_device.back(), reply)) {
    return 0;
  }
  return reply.coapheader.code;
}

// A download that brings one piece and then loses the connection.
struct FirstPiece final : iot::ota::Source {
  int Status() const override { return 200; }
  std::size_t Length() const override { return 1000; }
  int Read(char* out, std::size_t size) override {
    if (done) return -1;
    done = true;
    const std::size_t count = std::min<std::size_t>(size, 100);
    std::fill(out, out + count, 'x');
    return static_cast<int>(count);
  }
  bool done{false};
};

TEST(DeviceClient, NotifiesTheDownloadsProgress) {
  iot::ota::UpdateService service(nullptr, {"esp32s3", "b"}, "1",
                                  [] { return iot::ota::SlotStatus{}; });
  iot::ota::CloudUpdate update(
      &service,
      [](const std::string&, std::size_t) {
        return std::make_unique<FirstPiece>();
      },
      {[] { return std::string(); }, [](const std::string&) {}}, "1", [] {},
      std::chrono::hours(1));
  FakeCloud cloud;
  cloud.bootstrap.add_account(Account(kSerial));
  iot::DeviceClient client({kSerial, "coaps://bs:5684", "k", "", "1", ""},
                           &cloud, {}, nullptr, &update);
  auto now = std::chrono::steady_clock::now();
  for (int i = 0; i < 20 && client.state() != "registered"; ++i) {
    client.Poll(now, kNoWait);
  }

  // The cloud subscribes, then the download gets under way.
  cloud.from_device.clear();
  std::ostringstream observe;
  coap::emit_header(observe, 21, "\x17\x01\x02\x03", coap::METHOD_GET,
                    coap::TYPE_CON);
  std::uint16_t previous = 0;
  coap::emit_option(observe, 6, "", previous);  // Observe: register.
  for (const char* segment : {"5", "0", "27"}) {
    coap::emit_option(observe, coap::OPT_URI_PATH, segment, previous);
  }
  cloud.inbox.push_back(observe.str());
  client.Poll(now, kNoWait);
  ASSERT_EQ(cloud.from_device.size(), 1U);
  ASSERT_TRUE(
      update.SetUri("https://cloud/p.tar?sha256=" + std::string(64, 'a')));
  ASSERT_TRUE(update.Start());
  std::thread download([&update] { update.Run(); });
  for (int i = 0; i < 500 && update.Progress().empty(); ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  EXPECT_EQ(update.Progress(), "100/1000");
  cloud.from_device.clear();
  client.Poll(now, kNoWait);
  update.Stop();
  download.join();

  ASSERT_EQ(cloud.from_device.size(), 1U);
  EXPECT_NE(cloud.from_device[0].find("100/1000"), std::string::npos);
  EXPECT_NE(cloud.from_device[0].find("\x17\x01\x02\x03"), std::string::npos);
}

TEST(DeviceClient, TakesAFirmwarePushOnObject5) {
  iot::ota::UpdateService service(nullptr, {"esp32s3", "b"}, "1",
                                  [] { return iot::ota::SlotStatus{}; });
  iot::ota::CloudUpdate update(
      &service,
      [](const std::string&, std::size_t) {
        return std::unique_ptr<iot::ota::Source>();
      },
      {[] { return std::string(); }, [](const std::string&) {}}, "1", [] {});
  FakeCloud cloud;
  cloud.bootstrap.add_account(Account(kSerial));
  iot::DeviceClient client({kSerial, "coaps://bs:5684", "k", "", "1", ""},
                           &cloud, {}, nullptr, &update);
  const auto now = std::chrono::steady_clock::now();
  for (int i = 0; i < 20 && client.state() != "registered"; ++i) {
    client.Poll(now, kNoWait);
  }

  EXPECT_NE(Request(&cloud, &client, coap::METHOD_POST, "5", "2", ""),
            coap::RSP_204_CHANGED);  // No package address yet.
  EXPECT_EQ(Request(&cloud, &client, coap::METHOD_PUT, "5", "1",
                    "https://cloud/p.tar?sha256=ab"),
            coap::RSP_204_CHANGED);
  EXPECT_EQ(Request(&cloud, &client, coap::METHOD_POST, "5", "2", "", 7),
            coap::RSP_204_CHANGED);
  EXPECT_EQ(update.GetState(), iot::ota::CloudUpdate::State::kDownloading);

  // The answer was lost and the cloud resends: the same answer, not a refusal
  // for starting twice. A new request to start is refused.
  EXPECT_EQ(Request(&cloud, &client, coap::METHOD_POST, "5", "2", "", 7),
            coap::RSP_204_CHANGED);
  EXPECT_NE(Request(&cloud, &client, coap::METHOD_POST, "5", "2", ""),
            coap::RSP_204_CHANGED);
}

TEST(DeviceClient, CountsEachServersTraffic) {
  iot::StatsClear();
  FakeCloud cloud;
  cloud.bootstrap.add_account(Account(kSerial));
  iot::DeviceClient client({kSerial, "coaps://bs:5684", "k", "", "1.0.0", ""},
                           &cloud, {});
  const auto now = std::chrono::steady_clock::now();
  for (int i = 0; i < 20 && client.state() != "registered"; ++i) {
    client.Poll(now, kNoWait);
  }

  const auto stats = nlohmann::json::parse(iot::StatsJson());
  for (const char* server : {"bs", "dm"}) {
    const std::string prefix = std::string("lwm2m.") + server + ".";
    EXPECT_EQ(stats.value(prefix + "attempts", 0), 1) << server;
    EXPECT_EQ(stats.value(prefix + "ok", 0), 1) << server;
    EXPECT_GT(stats.value(prefix + "tx", 0), 0) << server;
    EXPECT_GT(stats.value(prefix + "rx", 0), 0) << server;
    // "2026-01-01T00:00:00Z"
    EXPECT_EQ(stats.value(prefix + "tx.last", "").size(), 20U) << server;
    EXPECT_EQ(stats.value(prefix + "rx.last", "").size(), 20U) << server;
  }
  EXPECT_FALSE(stats.contains("lwm2m.bs.timeouts"));
}

// The empty messages (pings) sent in a minute of a registered session.
int PingsInAMinute(std::chrono::seconds keepalive) {
  FakeCloud cloud;
  cloud.bootstrap.add_account(Account(kSerial));
  iot::DeviceConfig config{kSerial, "coaps://bs:5684", "k", "", "1.0.0", ""};
  config.keepalive = keepalive;
  iot::DeviceClient client(config, &cloud, {});
  auto now = std::chrono::steady_clock::now();
  for (int i = 0; i < 20 && client.state() != "registered"; ++i) {
    client.Poll(now, kNoWait);
  }
  cloud.from_device.clear();
  for (int i = 0; i < 59; ++i) {  // Ends before the registration update.
    now += seconds(1);
    client.Poll(now, kNoWait);
  }
  int pings = 0;
  for (const auto& datagram : cloud.from_device) {
    if (datagram.size() == 4 && datagram[1] == 0) ++pings;
  }
  return pings;
}

TEST(DeviceClient, PingsAsOftenAsConfiguredOrNotAtAll) {
  EXPECT_EQ(PingsInAMinute(seconds(20)), 2);
  EXPECT_EQ(PingsInAMinute(seconds(10)), 5);
  EXPECT_EQ(PingsInAMinute(seconds(0)), 0);
}

TEST(RunnerConfig, ReadsAndBoundsTheKeepalive) {
  const auto path = std::filesystem::temp_directory_path() / "iot-runner-test";
  std::filesystem::remove_all(path);
  std::filesystem::create_directories(path);
  iot::DataStore store;
  iot::ConfigService config(&store, path.string() + "/config.lua");
  iot::SetRunnerValidators(&config);
  ASSERT_TRUE(config.Load(SCHEMA_PATH));
  const auto keepalive = [&config] {
    const auto none = [](const std::string&, std::uint16_t) {
      return std::string();
    };
    return iot::RunnerConfigFrom(config, "1", none).device.keepalive;
  };
  const auto set = [&config](int value) {
    return config.Set({{"iot.nat.keepalive", value}}, iot::Role::kAdmin).status;
  };
  EXPECT_EQ(keepalive(), seconds(0));
  EXPECT_EQ(set(-1), 400);
  EXPECT_EQ(set(3601), 400);
  EXPECT_EQ(set(20), 202);
  EXPECT_EQ(keepalive(), seconds(20));
}

TEST(DeviceClient, CountsABootstrapTimeout) {
  iot::StatsClear();
  FakeCloud cloud;
  iot::DeviceClient client({"unknown", "coaps://bs:5684", "k", "", "1.0.0", ""},
                           &cloud, {});
  const auto now = std::chrono::steady_clock::now();
  client.Poll(now, kNoWait);
  client.Poll(now + seconds(31), kNoWait);
  const auto stats = nlohmann::json::parse(iot::StatsJson());
  EXPECT_EQ(stats.value("lwm2m.bs.timeouts", 0), 1);
  EXPECT_FALSE(stats.contains("lwm2m.dm.attempts"));
}

TEST(DeviceClient, RetriesWhenTheEndpointIsNotProvisioned) {
  FakeCloud cloud;
  iot::DeviceClient client({"unknown", "coaps://bs:5684", "k", "", "1.0.0", ""},
                           &cloud, {});
  const auto now = std::chrono::steady_clock::now();
  client.Poll(now, kNoWait);
  client.Poll(now, kNoWait);
  client.Poll(now + seconds(31), kNoWait);
  EXPECT_EQ(client.state(), "failed");
  client.Poll(now + seconds(32), kNoWait);  // Still waiting.
  EXPECT_EQ(cloud.sessions.size(), 1U);
  client.Poll(now + seconds(60), kNoWait);  // Tries again.
  EXPECT_EQ(cloud.sessions.size(), 2U);
}

}  // namespace
