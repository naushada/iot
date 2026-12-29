#include "update_package.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <utility>

#include "nlohmann/json.hpp"

namespace iot::ota {
namespace {

constexpr std::size_t kBlock = 512;
constexpr std::size_t kMaxManifest = 1024;
// Offsets in a ustar header.
constexpr std::size_t kNameSize = 100;
constexpr std::size_t kSizeAt = 124;
constexpr std::size_t kSumAt = 148;
constexpr std::size_t kTypeAt = 156;
constexpr std::size_t kSumSize = 8;
constexpr std::size_t kSizeSize = 12;

// A tar number: octal digits, ended by a space or a zero byte.
bool Octal(std::string_view field, std::size_t* out) {
  std::size_t value = 0;
  bool any = false;
  for (const char c : field) {
    if (c == ' ' && !any) continue;
    if (c == ' ' || c == '\0') break;
    if (c < '0' || c > '7' || value > (SIZE_MAX >> 3)) return false;
    value = value * 8 + static_cast<std::size_t>(c - '0');
    any = true;
  }
  *out = value;
  return any;
}

bool SumMatches(std::string_view header) {
  std::size_t wanted = 0;
  if (!Octal(header.substr(kSumAt, kSumSize), &wanted)) return false;
  std::size_t sum = 0;
  for (std::size_t i = 0; i < header.size(); ++i) {
    const bool own = i >= kSumAt && i < kSumAt + kSumSize;
    sum += own ? ' ' : static_cast<unsigned char>(header[i]);
  }
  return sum == wanted;
}

std::string Hex(const std::array<unsigned char, 32>& digest) {
  std::string out;
  for (const unsigned char byte : digest) {
    char text[3];
    std::snprintf(text, sizeof text, "%02x", byte);
    out += text;
  }
  return out;
}

}  // namespace

const char* ResultText(Result result) {
  switch (result) {
    case Result::kOk:
      return "ok";
    case Result::kBadPackage:
      return "not a complete update package";
    case Result::kWrongHardware:
      return "package is for another board";
    case Result::kTooLarge:
      return "image does not fit this board";
    case Result::kHashMismatch:
      return "package does not match its checksum";
    case Result::kWriteFailed:
      return "could not write the flash";
  }
  return "unknown";
}

PackageInstaller::PackageInstaller(UpdateTarget* target, Hardware hardware,
                                   std::string sha256)
    : target_(target),
      hardware_(std::move(hardware)),
      expected_(std::move(sha256)) {
  std::transform(expected_.begin(), expected_.end(), expected_.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  mbedtls_sha256_init(&hash_);
  mbedtls_sha256_starts(&hash_, 0);
}

PackageInstaller::~PackageInstaller() { mbedtls_sha256_free(&hash_); }

Result PackageInstaller::Feed(std::string_view data) {
  if (result_ != Result::kOk) return result_;
  mbedtls_sha256_update(
      &hash_, reinterpret_cast<const unsigned char*>(data.data()), data.size());
  while (!data.empty() && result_ == Result::kOk) {
    std::size_t used = data.size();
    switch (state_) {
      case State::kHeader:
        used = std::min(data.size(), kBlock - buffer_.size());
        buffer_.append(data.substr(0, used));
        if (buffer_.size() == kBlock) result_ = Header();
        break;
      case State::kData:
        used = std::min(data.size(), remaining_);
        result_ = Data(data.substr(0, used));
        break;
      case State::kPadding:
        used = std::min(data.size(), padding_);
        padding_ -= used;
        if (padding_ == 0) state_ = State::kHeader;
        break;
      case State::kEnd:  // The blocks that fill up the archive.
        break;
    }
    data.remove_prefix(used);
  }
  return result_;
}

Result PackageInstaller::Header() {
  const std::string header = std::move(buffer_);
  buffer_.clear();
  if (header.find_first_not_of('\0') == std::string::npos) {
    state_ = State::kEnd;
    return Result::kOk;
  }
  std::size_t size = 0;
  const char type = header[kTypeAt];
  if (!SumMatches(header) || (type != '0' && type != '\0') ||
      !Octal(std::string_view(header).substr(kSizeAt, kSizeSize), &size) ||
      size == 0) {
    return Result::kBadPackage;
  }
  const std::string name(header.c_str(),
                         std::min(header.find('\0'), kNameSize));
  // The manifest comes first: nothing is written for a package not for us.
  if (name == "manifest.json" && !have_manifest_) {
    if (size > kMaxManifest) return Result::kBadPackage;
    entry_ = Entry::kManifest;
  } else if (name == "firmware.bin" && have_manifest_ && !have_firmware_) {
    entry_ = Entry::kFirmware;
  } else if (name == "www.bin" && have_manifest_ && !have_web_) {
    entry_ = Entry::kWeb;
  } else {
    return Result::kBadPackage;
  }
  if (entry_ != Entry::kManifest) {
    const Part part = entry_ == Entry::kFirmware ? Part::kFirmware : Part::kWeb;
    if (size > target_->Capacity(part)) return Result::kTooLarge;
    if (!target_->Begin(part, size)) return Result::kWriteFailed;
  }
  remaining_ = size;
  padding_ = (kBlock - size % kBlock) % kBlock;
  state_ = State::kData;
  return Result::kOk;
}

Result PackageInstaller::Data(std::string_view data) {
  if (entry_ == Entry::kManifest) {
    buffer_.append(data);
  } else if (!target_->Write(
                 entry_ == Entry::kFirmware ? Part::kFirmware : Part::kWeb,
                 data)) {
    return Result::kWriteFailed;
  } else {
    written_ += data.size();
  }
  remaining_ -= data.size();
  return remaining_ == 0 ? EndEntry() : Result::kOk;
}

Result PackageInstaller::EndEntry() {
  state_ = padding_ == 0 ? State::kHeader : State::kPadding;
  if (entry_ == Entry::kManifest) return Manifest();
  const bool firmware = entry_ == Entry::kFirmware;
  if (!target_->End(firmware ? Part::kFirmware : Part::kWeb)) {
    return Result::kWriteFailed;
  }
  (firmware ? have_firmware_ : have_web_) = true;
  return Result::kOk;
}

Result PackageInstaller::Manifest() {
  const auto manifest = nlohmann::json::parse(buffer_, nullptr, false);
  buffer_.clear();
  if (!manifest.is_object()) return Result::kBadPackage;
  const auto text = [&manifest](const char* key) {
    const auto found = manifest.find(key);
    return found != manifest.end() && found->is_string()
               ? found->get<std::string>()
               : std::string();
  };
  if (text("version").empty()) return Result::kBadPackage;
  if (text("chip") != hardware_.chip || text("board") != hardware_.board) {
    return Result::kWrongHardware;
  }
  version_ = text("version");
  have_manifest_ = true;
  return Result::kOk;
}

Result PackageInstaller::Finish() {
  if (result_ != Result::kOk) return result_;
  if (state_ != State::kEnd || !have_firmware_ || !have_web_) {
    return result_ = Result::kBadPackage;
  }
  std::array<unsigned char, 32> digest{};
  mbedtls_sha256_finish(&hash_, digest.data());
  if (!expected_.empty() && Hex(digest) != expected_) {
    return result_ = Result::kHashMismatch;
  }
  return result_ = target_->Select() ? Result::kOk : Result::kWriteFailed;
}

}  // namespace iot::ota
