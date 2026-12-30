/// @file
/// @brief An update pushed by the cloud (docs/06-ota.md): downloads the
/// package named by LwM2M Object 5, feeds it to the update service and says
/// how it went, also after the restart.
#ifndef ESP32_CORE_OTA_CLOUD_UPDATE_H_
#define ESP32_CORE_OTA_CLOUD_UPDATE_H_

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <string>

#include "update_service.h"

namespace iot::ota {

/// @brief One HTTP reply being read.
class Source {
 public:
  virtual ~Source() = default;

  /// @brief The status line's code.
  /// @return Such as 200 or 206.
  virtual int Status() const = 0;

  /// @brief How much this reply carries.
  /// @return Content-Length, or 0 if the server did not say.
  virtual std::size_t Length() const = 0;

  /// @brief Waits for more of the body.
  /// @param out Receives the bytes.
  /// @param size Room in out.
  /// @return Bytes read, 0 at the end, -1 if the connection failed.
  virtual int Read(char* out, std::size_t size) = 0;
};

/// @brief Object 5's side of the download. SetUri(), Start() and the readers
/// are called by the LwM2M client's thread, Run() is a thread of its own.
class CloudUpdate {
 public:
  /// Asks for the URL from a byte offset on (a Range request); null if there
  /// is no connection.
  using Fetcher = std::function<std::unique_ptr<Source>(const std::string& url,
                                                        std::size_t offset)>;
  /// @brief What must outlive the restart into the new image.
  struct Memory {
    /// Reads the version an earlier download installed, or empty.
    std::function<std::string()> load;
    /// Stores it.
    std::function<void(const std::string&)> save;
  };

  /// Update State, /5/0/3.
  enum class State { kIdle = 0, kDownloading = 1, kUpdating = 3 };
  /// Update Result, /5/0/5 (docs/06).
  enum class Outcome {
    kNone = 0,
    kSuccess = 1,
    kRolledBack = 2,
    kHashMismatch = 5,
    kDownloadFailed = 8,
    kWrongPackage = 9,
  };

  /// Attempts in a row that bring nothing before the download is given up.
  static constexpr int kAttempts = 8;

  /// @param service Installs the bytes; outlives this.
  /// @param fetcher Makes the requests.
  /// @param memory Keeps the installed version across the restart.
  /// @param running The running firmware's version.
  /// @param installed Called once a package is in place: restart.
  /// @param retry Wait before asking again.
  CloudUpdate(UpdateService* service, Fetcher fetcher, Memory memory,
              const std::string& running, std::function<void()> installed,
              std::chrono::milliseconds retry = std::chrono::seconds(5));

  /// @brief Takes the Package URI, /5/0/1. It carries sha256= in its query.
  /// @param uri http or https.
  /// @return False while a download runs, or for another kind of address.
  bool SetUri(const std::string& uri);

  /// @brief The Update Execute, /5/0/2. Does not block.
  /// @return False without a URI or while a download runs.
  bool Start();

  /// @brief Downloads whenever started, until Stop().
  void Run();

  /// @brief Makes Run() return.
  void Stop();

  /// @brief Resource /5/0/3.
  /// @return The state.
  State GetState() const;

  /// @brief Resource /5/0/5.
  /// @return The result of the last update.
  Outcome GetOutcome() const;

  /// @brief Resource /5/0/27, the cloud's own: how far the download is.
  /// @return "received/total" in bytes, or empty before one has begun.
  std::string Progress() const;

  /// @brief Resource /5/0/26.
  /// @return Why it failed, or empty.
  std::string Reason() const;

 private:
  void Download(const std::string& uri);
  void Fail(Outcome outcome, const std::string& reason);
  void Note(std::size_t received, std::size_t total);

  UpdateService* service_;
  Fetcher fetcher_;
  Memory memory_;
  std::function<void()> installed_;
  std::chrono::milliseconds retry_;

  mutable std::mutex mutex_;
  std::condition_variable wake_;
  std::string uri_;
  std::string reason_;
  std::size_t received_{0};
  std::size_t total_{0};
  State state_{State::kIdle};
  Outcome outcome_{Outcome::kNone};
  bool wanted_{false};
  std::atomic<bool> stop_{false};
};

}  // namespace iot::ota

#endif  // ESP32_CORE_OTA_CLOUD_UPDATE_H_
