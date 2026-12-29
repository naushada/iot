/// @file
/// @brief Installs an update package (docs/06-ota.md) as it arrives: a tar of
/// manifest.json, firmware.bin and www.bin, written to the spare slot and
/// selected only if the whole package checks out.
#ifndef ESP32_CORE_OTA_UPDATE_PACKAGE_H_
#define ESP32_CORE_OTA_UPDATE_PACKAGE_H_

#include <mbedtls/sha256.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace iot::ota {

/// The images a package carries.
enum class Part { kFirmware, kWeb };

/// What became of a package.
enum class Result {
  kOk,             ///< So far, or installed.
  kBadPackage,     ///< Not a tar, a file missing or unexpected, or cut short.
  kWrongHardware,  ///< Built for another chip or board.
  kTooLarge,       ///< An image does not fit its partition.
  kHashMismatch,   ///< The package is not the one that was announced.
  kWriteFailed,    ///< The flash refused.
};

/// @brief Says what a result means, for a person.
/// @param result The result.
/// @return A short sentence.
const char* ResultText(Result result);

/// @brief Where the images go: the spare slot. Nothing it is given may affect
/// the running firmware before Select().
class UpdateTarget {
 public:
  virtual ~UpdateTarget() = default;

  /// @brief How much an image may take.
  /// @param part Which image.
  /// @return Bytes.
  virtual std::size_t Capacity(Part part) const = 0;

  /// @brief Makes room for an image.
  /// @param part Which image.
  /// @param size Its size in bytes, within Capacity().
  /// @return False if the flash refused.
  virtual bool Begin(Part part, std::size_t size) = 0;

  /// @brief Appends to the image begun last.
  /// @param part Which image.
  /// @param data The next bytes.
  /// @return False if the flash refused.
  virtual bool Write(Part part, std::string_view data) = 0;

  /// @brief Closes an image once all its bytes are written.
  /// @param part Which image.
  /// @return False if the flash refused or the image is not valid.
  virtual bool End(Part part) = 0;

  /// @brief Makes the spare slot the one to start next.
  /// @return False if it could not be selected.
  virtual bool Select() = 0;
};

/// The device a package must be built for.
struct Hardware {
  std::string chip;   ///< Such as "esp32s3".
  std::string board;  ///< Such as "esp32s3-n16r8".
};

/// @brief Installs one package. Feed it the bytes in any sizes, then call
/// Finish(). The first failure is kept and everything after it is ignored.
class PackageInstaller {
 public:
  /// @param target Receives the images; outlives this.
  /// @param hardware What the manifest must name.
  /// @param sha256 Hex digest of the whole package, or empty if there is none
  /// to check against.
  PackageInstaller(UpdateTarget* target, Hardware hardware,
                   std::string sha256 = "");
  ~PackageInstaller();
  PackageInstaller(const PackageInstaller&) = delete;
  PackageInstaller& operator=(const PackageInstaller&) = delete;

  /// @brief Takes the next bytes of the package.
  /// @param data The bytes.
  /// @return kOk, or why the package is refused.
  Result Feed(std::string_view data);

  /// @brief Checks that the package is whole and selects the new slot.
  /// @return kOk if the new slot starts next.
  Result Finish();

  /// @return The version the manifest names; empty until it has been read.
  const std::string& Version() const { return version_; }

  /// @return Image bytes written to the slot so far.
  std::size_t Written() const { return written_; }

 private:
  enum class State { kHeader, kData, kPadding, kEnd };
  enum class Entry { kManifest, kFirmware, kWeb };

  Result Header();
  Result Data(std::string_view data);
  Result EndEntry();
  Result Manifest();

  UpdateTarget* target_;
  Hardware hardware_;
  std::string expected_;
  mbedtls_sha256_context hash_{};
  Result result_{Result::kOk};
  State state_{State::kHeader};
  Entry entry_{Entry::kManifest};
  std::string buffer_;  // The header, or the manifest, being collected.
  std::size_t remaining_{0};
  std::size_t written_{0};
  std::size_t padding_{0};
  std::string version_;
  bool have_manifest_{false};
  bool have_firmware_{false};
  bool have_web_{false};
};

}  // namespace iot::ota

#endif  // ESP32_CORE_OTA_UPDATE_PACKAGE_H_
