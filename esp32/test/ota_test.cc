#include <gtest/gtest.h>
#include <mbedtls/sha256.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "update_package.h"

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
