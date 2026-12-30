/// @file
/// @brief Takes an update package in pieces and installs it. The core owns it:
/// front ends reach it through the line protocol (docs/02, docs/06).
#ifndef ESP32_CORE_OTA_UPDATE_SERVICE_H_
#define ESP32_CORE_OTA_UPDATE_SERVICE_H_

#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>

#include "nlohmann/json.hpp"
#include "update_package.h"

namespace iot::ota {

/// What the firmware slots hold now.
struct SlotStatus {
  std::string running;        ///< Slot that is running, such as "ota_0".
  std::string other_version;  ///< Version in the other slot; empty if none.
  bool pending{false};        ///< The running image is not yet confirmed.
  bool rolled_back{false};    ///< The last update was undone.
};

/// @brief An answer for the web UI: an HTTP status and a body.
struct Answer {
  int status{200};      ///< HTTP status.
  nlohmann::json body;  ///< Reply body; "error" says why it was refused.
};

/// @brief One upload at a time: while one is under way, others are refused.
/// An upload that sends nothing for kIdleLimit can be replaced. Info() and
/// Chunk() may be called from any thread.
class UpdateService {
 public:
  /// How long a silent upload keeps others out.
  static constexpr std::chrono::seconds kIdleLimit{60};
  /// Reads the time; replaced in tests.
  using Clock = std::function<std::chrono::steady_clock::time_point()>;

  /// @param target Receives the images; outlives this.
  /// @param hardware What a package must be built for.
  /// @param version The running firmware's version.
  /// @param slots Reads the slots' state.
  UpdateService(UpdateTarget* target, Hardware hardware, std::string version,
                std::function<SlotStatus()> slots);

  /// @brief Replaces the time source.
  /// @param clock Returns the current time.
  void SetClock(Clock clock) { clock_ = std::move(clock); }

  /// @brief Describes the firmware.
  /// @return The version, the slots and "progress": source, stage
  /// ("idle", "receiving", "stalled", "installed" or "failed"), size, received,
  /// written and error.
  Answer Info() const;

  /// @brief Takes the next piece. Offset 0 starts a new upload.
  /// @param offset Where the piece belongs in the package.
  /// @param last True for the final piece: the package is checked and the new
  /// slot selected.
  /// @param data The piece.
  /// @param size Whole package size, or 0 if not known.
  /// @param source Who is sending: "upload" or "lwm2m".
  /// @param id Tells one upload from another; the same for all its pieces.
  /// @param sha256 Hex digest the whole package must have, taken from the first
  /// piece; empty if there is none to check against.
  /// @return 200; 409 if another update is under way, or with the offset
  /// expected; or 400 with the reason the package is refused.
  Answer Chunk(std::size_t offset, bool last, std::string_view data,
               std::size_t size = 0, const std::string& source = "upload",
               const std::string& id = std::string(),
               const std::string& sha256 = std::string());

 private:
  struct Progress {
    std::string source;
    std::string stage{"idle"};
    std::string error;
    std::size_t size{0};
    std::size_t written{0};
  };

  UpdateTarget* target_;
  Hardware hardware_;
  std::string version_;
  std::function<SlotStatus()> slots_;
  std::unique_ptr<PackageInstaller> installer_;
  std::size_t received_{0};
  bool installed_{false};
  Progress progress_;
  std::string owner_;  // Source and id of the upload under way.
  std::chrono::steady_clock::time_point heard_;
  Clock clock_{std::chrono::steady_clock::now};

  bool Active() const;

  mutable std::mutex mutex_;
};

}  // namespace iot::ota

#endif  // ESP32_CORE_OTA_UPDATE_SERVICE_H_
