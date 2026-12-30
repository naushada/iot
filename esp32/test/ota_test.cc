#include <gtest/gtest.h>
#include <mbedtls/sha256.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "api.h"
#include "cloud_update.h"
#include "config_service.h"
#include "core_link.h"
#include "data_store.h"
#include "server.h"
#include "update_package.h"
#include "update_service.h"

namespace {

using iot::ota::Part;
using iot::ota::Result;

struct FakeSlot : iot::ota::UpdateTarget {
  std::map<Part, std::string> images;
  std::map<Part, bool> ended;
  bool selected{false};
  bool fail_write{false};
  std::size_t capacity{4096};

  std::size_t Capacity(Part) const override { return capacity; }
  bool Begin(Part part, std::size_t) override {
    images[part].clear();
    return true;
  }
  bool Write(Part part, std::string_view data) override {
    images[part] += data;
    return !fail_write;
  }
  bool End(Part part) override { return ended[part] = true; }
  bool Select() override { return selected = true; }
};

std::string Member(const std::string& name, const std::string& data) {
  std::string header(512, '\0');
  header.replace(0, name.size(), name);
  char number[16];
  std::snprintf(number, sizeof number, "%011zo", data.size());
  header.replace(124, 11, number);
  header[156] = '0';
  header.replace(148, 8, 8, ' ');
  unsigned sum = 0;
  for (const char c : header) sum += static_cast<unsigned char>(c);
  std::snprintf(number, sizeof number, "%06o", sum);
  header.replace(148, 7, number, 7);
  return header + data + std::string((512 - data.size() % 512) % 512, '\0');
}

constexpr char kManifest[] =
    R"({"chip":"esp32s3","board":"b","version":"1.2.0"})";
// The two empty blocks that close a tar.
constexpr std::size_t kEndSize = 1024;

std::string End() { return std::string(kEndSize, '\0'); }

std::string Package(const std::string& manifest = kManifest) {
  return Member("manifest.json", manifest) +
         Member("firmware.bin", std::string(1300, 'f')) +
         Member("www.bin", std::string(512, 'w')) + End();
}

std::string Sha(const std::string& data) {
  unsigned char digest[32];
  mbedtls_sha256(reinterpret_cast<const unsigned char*>(data.data()),
                 data.size(), digest, 0);
  std::string out;
  for (const unsigned char byte : digest) {
    char text[3];
    std::snprintf(text, sizeof text, "%02X", byte);
    out += text;
  }
  return out;
}

Result Install(FakeSlot* slot, const std::string& package,
               std::size_t step = 700, const std::string& sha = "") {
  iot::ota::PackageInstaller installer(slot, {"esp32s3", "b"}, sha);
  for (std::size_t at = 0; at < package.size(); at += step) {
    installer.Feed(std::string_view(package).substr(at, step));
  }
  return installer.Finish();
}

TEST(Ota, InstallsInPiecesOfAnySize) {
  for (const std::size_t step : {1U, 511U, 512U, 513U, 100000U}) {
    FakeSlot slot;
    const std::string package = Package();
    EXPECT_EQ(Install(&slot, package, step, Sha(package)), Result::kOk) << step;
    EXPECT_EQ(slot.images[Part::kFirmware], std::string(1300, 'f'));
    EXPECT_EQ(slot.images[Part::kWeb], std::string(512, 'w'));
    EXPECT_TRUE(slot.ended[Part::kFirmware] && slot.ended[Part::kWeb]);
    EXPECT_TRUE(slot.selected);
  }
}

TEST(Ota, SelectsNothingUnlessEverythingChecksOut) {
  const std::string good = Package();
  std::string damaged = good;
  damaged[0] = 'x';  // The header no longer matches its own sum.
  const std::vector<std::pair<std::string, Result>> cases = {
      {good.substr(0, good.size() - kEndSize), Result::kBadPackage},
      {good.substr(0, 1500), Result::kBadPackage},
      {damaged, Result::kBadPackage},
      {"not a tar", Result::kBadPackage},
      {Member("manifest.json", kManifest) + Member("firmware.bin", "f") + End(),
       Result::kBadPackage},
      {Member("firmware.bin", "f") + End(), Result::kBadPackage},
      {Member("manifest.json", kManifest) + Member("other", "o") + End(),
       Result::kBadPackage},
      {Package("{}"), Result::kBadPackage},
      {Package(R"({"chip":"esp32","board":"b","version":"1"})"),
       Result::kWrongHardware},
      {Package(R"({"chip":"esp32s3","board":"c","version":"1"})"),
       Result::kWrongHardware},
  };
  for (std::size_t i = 0; i < cases.size(); ++i) {
    FakeSlot slot;
    EXPECT_EQ(Install(&slot, cases[i].first), cases[i].second) << i;
    EXPECT_FALSE(slot.selected) << i;
  }
}

TEST(Ota, WritesNothingForAnotherBoard) {
  FakeSlot slot;
  Install(&slot, Package(R"({"chip":"esp32","board":"b","version":"1"})"));
  EXPECT_TRUE(slot.images.empty());
}

TEST(Ota, RefusesAWrongHashTooBigAnImageAndAFailingFlash) {
  FakeSlot hash;
  EXPECT_EQ(Install(&hash, Package(), 700, Sha("other")),
            Result::kHashMismatch);
  EXPECT_FALSE(hash.selected);
  FakeSlot small;
  small.capacity = 1000;
  EXPECT_EQ(Install(&small, Package()), Result::kTooLarge);
  FakeSlot broken;
  broken.fail_write = true;
  EXPECT_EQ(Install(&broken, Package()), Result::kWriteFailed);
  EXPECT_FALSE(broken.selected);
}

TEST(Ota, UploadInPieces) {
  FakeSlot slot;
  iot::ota::UpdateService updates(&slot, {"esp32s3", "b"}, "1.0.0", [] {
    return iot::ota::SlotStatus{"ota_0", "", false, false};
  });
  const std::string package = Package();
  const std::string_view all = package;
  EXPECT_EQ(updates.Chunk(512, false, all.substr(512, 10)).status, 409);
  EXPECT_EQ(updates.Chunk(0, false, all.substr(0, 1000)).status, 200);
  const auto skipped = updates.Chunk(2000, false, all.substr(2000, 10));
  EXPECT_EQ(skipped.status, 409);
  EXPECT_EQ(skipped.body["expected"], 1000);
  const auto done = updates.Chunk(1000, true, all.substr(1000));
  EXPECT_EQ(done.status, 200);
  EXPECT_EQ(done.body["version"], "1.2.0");
  const auto progress = updates.Info().body["progress"];
  EXPECT_EQ(progress["stage"], "installed");
  EXPECT_EQ(progress["received"], package.size());
  EXPECT_EQ(progress["written"], done.body["written"]);
  EXPECT_GT(progress["written"], 0);
  EXPECT_TRUE(slot.selected);
  EXPECT_EQ(updates.Info().body["installed"], true);
  // Nothing more until the restart.
  EXPECT_EQ(updates.Chunk(0, false, all.substr(0, 10)).status, 409);
}

TEST(Ota, UploadRefused) {
  FakeSlot slot;
  iot::ota::UpdateService updates(&slot, {"esp32", "b"}, "1.0.0",
                                  [] { return iot::ota::SlotStatus{}; });
  const auto answer = updates.Chunk(0, true, Package());
  EXPECT_EQ(answer.status, 400);
  EXPECT_EQ(answer.body["error"], "package is for another board");
  EXPECT_FALSE(slot.selected);
}

// The whole path: browser request, web API, line protocol, core, slot.
TEST(Ota, ThroughTheLineProtocol) {
  iot::DataStore store;
  const std::string saved = testing::TempDir() + "ota_config.lua";
  static_cast<void>(std::remove(saved.c_str()));
  iot::ConfigService config(&store, saved);
  ASSERT_TRUE(config.Load(SCHEMA_PATH));
  std::deque<std::string> lines;
  iot::ProtocolServer server(
      &config, &store,
      [&lines](const std::string& line) { lines.push_back(line); },
      [](const std::string& /*action*/) {});
  FakeSlot slot;
  iot::ota::UpdateService updates(&slot, {"esp32s3", "b"}, "1.0.0", [] {
    return iot::ota::SlotStatus{"ota_0", "", false, false};
  });
  server.SetUpdater(&updates);
  iot::web::CoreLink link(
      [&server](const std::string& line) { server.Handle(line); },
      [&lines](std::chrono::milliseconds /*timeout*/) {
        std::optional<std::string> line;
        if (!lines.empty()) {
          line = lines.front();
          lines.pop_front();
        }
        return line;
      });
  iot::web::Api api(&link, [] { return std::string("token"); });

  const auto now = std::chrono::steady_clock::now();
  const auto send = [&api, now](const iot::web::Request& request) {
    return api.Handle(request, now).response.value_or(iot::web::Response{});
  };
  iot::web::Request login{"POST", "/api/v1/auth/login", {}, "", ""};
  login.body = R"({"id":"admin","password":"admin"})";
  const auto session = send(login).set_cookie;
  const std::string cookie = session.substr(0, session.find(';'));

  const std::string package = Package();
  iot::web::Request upload{"POST",
                           "/api/v1/update",
                           {{"offset", "0"}, {"last", "1"}},
                           cookie,
                           package};
  EXPECT_EQ(send(upload).status, 403);  // Not HTTPS.
  upload.secure = true;
  const auto unchanged = send(upload);
  EXPECT_EQ(unchanged.status, 403);
  EXPECT_NE(unchanged.body.find("default admin password"), std::string::npos);
  // Any front end gets the same answer from the core.
  EXPECT_EQ(link.Call("POST", "/v1/update", "engineer").status, 403);
  EXPECT_FALSE(slot.selected);

  // SHA-256 of "s3cret".
  ASSERT_EQ(config
                .Set({{"auth.users.admin.password.hash",
                       "1ec1c26b50d5d3c58d9583181af8076655fe00756bf7285940ba367"
                       "0f99fcba0"}},
                     iot::Role::kAdmin)
                .status,
            202);
  const auto done = send(upload);
  EXPECT_EQ(done.status, 200) << done.body;
  EXPECT_TRUE(slot.selected);
  EXPECT_EQ(slot.images[Part::kFirmware], std::string(1300, 'f'));
  EXPECT_GT(link.Call("GET", "/v1/update", "viewer").body["updated_at"], 0);
}

TEST(Ota, OneUpdateAtATime) {
  FakeSlot slot;
  iot::ota::UpdateService updates(&slot, {"esp32s3", "b"}, "1.0.0",
                                  [] { return iot::ota::SlotStatus{}; });
  std::chrono::steady_clock::time_point now{};
  updates.SetClock([&now] { return now; });
  const std::string package = Package();
  const std::string_view all = package;
  const auto send = [&](const std::string& source, const std::string& id,
                        std::size_t offset) {
    return updates.Chunk(offset, false, all.substr(offset, 1000), all.size(),
                         source, id);
  };
  EXPECT_EQ(send("upload", "a", 0).status, 200);
  for (const auto& other : {send("upload", "b", 0), send("upload", "b", 1000),
                            send("lwm2m", "a", 0)}) {
    EXPECT_EQ(other.status, 409);
    EXPECT_EQ(other.body["error"], "another update is in progress");
    EXPECT_EQ(other.body["expected"], 0);
  }
  EXPECT_EQ(send("upload", "a", 1000).status, 200);  // Not disturbed.

  now += iot::ota::UpdateService::kIdleLimit;
  EXPECT_EQ(updates.Info().body["progress"]["stage"], "stalled");
  EXPECT_EQ(send("lwm2m", "uri", 0).status, 200);
  EXPECT_EQ(send("upload", "a", 2000).status, 409);
}

// Checks a package built by esp32/build.sh: IOT_OTA_PACKAGE names it.
TEST(Ota, BuiltPackage) {
  const char* path = std::getenv("IOT_OTA_PACKAGE");
  if (path == nullptr) GTEST_SKIP() << "IOT_OTA_PACKAGE not set";
  std::ifstream file(path, std::ios::binary);
  const std::string package{std::istreambuf_iterator<char>(file),
                            std::istreambuf_iterator<char>()};
  FakeSlot slot;
  slot.capacity = 4U << 20;
  iot::ota::PackageInstaller installer(&slot, {"esp32s3", "esp32s3-n16r8"});
  installer.Feed(package);
  EXPECT_EQ(installer.Finish(), Result::kOk);
  EXPECT_TRUE(slot.selected);
  EXPECT_FALSE(installer.Version().empty());
}

}  // namespace

namespace {

// A server with one package: it can drop the connection and ignore Range.
struct FakeServer {
  struct Reply final : iot::ota::Source {
    Reply(int status, std::string body, std::size_t length)
        : status(status), body(std::move(body)), length(length) {}
    int Status() const override { return status; }
    std::size_t Length() const override { return length; }
    int Read(char* out, std::size_t size) override {
      const std::size_t count = std::min(size, body.size() - at);
      body.copy(out, count, at);
      at += count;
      // A dropped connection ends the body early.
      return count == 0 && body.size() < length ? -1 : static_cast<int>(count);
    }
    int status;
    std::string body;
    std::size_t length;
    std::size_t at{0};
  };

  iot::ota::CloudUpdate::Fetcher Fetcher() {
    return [this](const std::string&,
                  std::size_t offset) -> std::unique_ptr<iot::ota::Source> {
      offsets.push_back(offset);
      if (status >= 400) return std::make_unique<Reply>(status, "", 0);
      const std::size_t from = ranges ? offset : 0;
      std::string part = package.substr(from);
      const std::size_t length = part.size();
      if (drop_after > 0) part = part.substr(0, drop_after);
      return std::make_unique<Reply>(from > 0 ? 206 : 200, part, length);
    };
  }

  std::string package = Package();
  std::size_t drop_after{0};
  bool ranges{true};
  int status{200};
  std::vector<std::size_t> offsets;
};

// Runs one cloud update to its end.
struct CloudRun {
  explicit CloudRun(FakeServer* server, const std::string& running = "1.0.0")
      : update(
            &service, server->Fetcher(),
            {[this] { return saved; },
             [this](const std::string& version) { saved = version; }},
            running, [this] { restarted = true; },
            std::chrono::milliseconds(1)) {}

  iot::ota::CloudUpdate::Outcome Push(const std::string& uri) {
    using State = iot::ota::CloudUpdate::State;
    EXPECT_TRUE(update.SetUri(uri));
    EXPECT_TRUE(update.Start());
    std::thread thread([this] { update.Run(); });
    for (int i = 0; i < 500 && update.GetState() == State::kDownloading; ++i) {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    update.Stop();
    thread.join();
    return update.GetOutcome();
  }

  FakeSlot slot;
  iot::ota::UpdateService service{
      &slot, {"esp32s3", "b"}, "1.0.0", [] { return iot::ota::SlotStatus{}; }};
  std::string saved;
  bool restarted{false};
  iot::ota::CloudUpdate update;
};

std::string Uri(const std::string& package) {
  return "https://cloud/firmware/p.tar?sha256=" + Sha(package) + "&version=2";
}

TEST(CloudUpdate, InstallsAcrossDroppedConnections) {
  for (const bool ranges : {true, false}) {
    FakeServer server;
    server.ranges = ranges;
    // Without Range every attempt starts over, so it must reach the end.
    server.drop_after = ranges ? 1000 : 0;
    CloudRun run(&server);
    run.Push(Uri(server.package));
    EXPECT_TRUE(run.restarted) << ranges;
    EXPECT_TRUE(run.slot.selected);
    EXPECT_FALSE(run.saved.empty());
    EXPECT_EQ(server.offsets.size() > 1, ranges);
  }
}

TEST(CloudUpdate, SaysWhyItFailed) {
  using Outcome = iot::ota::CloudUpdate::Outcome;
  FakeServer wrong;
  CloudRun hash(&wrong);
  EXPECT_EQ(hash.Push(Uri("other")), Outcome::kHashMismatch);
  EXPECT_FALSE(hash.slot.selected);
  EXPECT_FALSE(hash.update.Reason().empty());

  FakeServer missing;
  missing.status = 404;
  CloudRun gone(&missing);
  EXPECT_EQ(gone.Push(Uri(missing.package)), Outcome::kDownloadFailed);
  EXPECT_EQ(missing.offsets.size(), 1U);

  FakeServer any;
  CloudRun unsigned_one(&any);
  EXPECT_EQ(unsigned_one.Push("https://cloud/p.tar"), Outcome::kDownloadFailed);
  EXPECT_TRUE(any.offsets.empty());
  EXPECT_FALSE(unsigned_one.update.SetUri("ftp://cloud/p.tar"));
}

TEST(CloudUpdate, ReportsAfterTheRestart) {
  using Outcome = iot::ota::CloudUpdate::Outcome;
  FakeServer server;
  const auto outcome = [&server](const std::string& saved,
                                 const std::string& running) {
    FakeSlot slot;
    iot::ota::UpdateService service(&slot, {"esp32s3", "b"}, running,
                                    [] { return iot::ota::SlotStatus{}; });
    iot::ota::CloudUpdate update(
        &service, server.Fetcher(),
        {[saved] { return saved; }, [](const std::string&) {}}, running, [] {});
    return update.GetOutcome();
  };
  EXPECT_EQ(outcome("", "1"), Outcome::kNone);
  EXPECT_EQ(outcome("2", "2"), Outcome::kSuccess);
  EXPECT_EQ(outcome("2", "1"), Outcome::kRolledBack);
}

}  // namespace
