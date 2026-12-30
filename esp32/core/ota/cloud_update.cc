#include "cloud_update.h"

#include <chrono>
#include <cstddef>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "log.h"

namespace iot::ota {
namespace {

// Large enough to keep flash writes busy, small enough to show progress.
constexpr std::size_t kPiece = std::size_t{8} * 1024;

// The value of a query parameter, taken as it stands.
std::string Query(const std::string& uri, const std::string& name) {
  auto at = uri.find('?');
  while (at != std::string::npos) {
    const auto start = at + 1;
    at = uri.find('&', start);
    const std::string pair = uri.substr(start, at - start);
    if (pair.rfind(name + "=", 0) == 0) return pair.substr(name.size() + 1);
  }
  return {};
}

}  // namespace

CloudUpdate::CloudUpdate(UpdateService* service, Fetcher fetcher, Memory memory,
                         const std::string& running,
                         std::function<void()> installed,
                         std::chrono::milliseconds retry)
    : service_(service),
      fetcher_(std::move(fetcher)),
      memory_(std::move(memory)),
      installed_(std::move(installed)),
      retry_(retry) {
  // Something was installed before this start: did it survive?
  const std::string wanted = memory_.load();
  if (wanted.empty()) return;
  if (wanted == running) {
    outcome_ = Outcome::kSuccess;
  } else {
    outcome_ = Outcome::kRolledBack;
    reason_ = "version " + wanted + " did not stay: rolled back";
  }
}

bool CloudUpdate::SetUri(const std::string& uri) {
  const std::lock_guard<std::mutex> lock(mutex_);
  if (wanted_ || state_ != State::kIdle) return false;
  if (uri.rfind("http://", 0) != 0 && uri.rfind("https://", 0) != 0) {
    return false;
  }
  uri_ = uri;
  outcome_ = Outcome::kNone;
  reason_.clear();
  received_ = 0;
  total_ = 0;
  return true;
}

bool CloudUpdate::Start() {
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    if (uri_.empty() || wanted_ || state_ != State::kIdle) return false;
    wanted_ = true;
    state_ = State::kDownloading;
  }
  wake_.notify_one();
  return true;
}

void CloudUpdate::Stop() {
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    stop_ = true;
  }
  wake_.notify_one();
}

void CloudUpdate::Run() {
  while (!stop_) {
    std::string uri;
    {
      std::unique_lock<std::mutex> lock(mutex_);
      wake_.wait(lock, [this] { return stop_ || wanted_; });
      if (stop_) return;
      wanted_ = false;
      uri = uri_;
    }
    Download(uri);
  }
}

CloudUpdate::State CloudUpdate::GetState() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return state_;
}

CloudUpdate::Outcome CloudUpdate::GetOutcome() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return outcome_;
}

std::string CloudUpdate::Progress() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  if (total_ == 0) return {};
  return std::to_string(received_) + "/" + std::to_string(total_);
}

void CloudUpdate::Note(std::size_t received, std::size_t total) {
  const std::lock_guard<std::mutex> lock(mutex_);
  received_ = received;
  total_ = total;
}

std::string CloudUpdate::Reason() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return reason_;
}

void CloudUpdate::Fail(Outcome outcome, const std::string& reason) {
  Log("update: " + reason);
  const std::lock_guard<std::mutex> lock(mutex_);
  state_ = State::kIdle;
  outcome_ = outcome;
  reason_ = reason;
}

void CloudUpdate::Download(const std::string& uri) {
  const std::string sha256 = Query(uri, "sha256");
  // The plain link carries the package; only the hash, which came over DTLS,
  // vouches for it.
  if (sha256.size() != 64) {
    return Fail(Outcome::kDownloadFailed, "the address has no sha256");
  }
  std::vector<char> piece(kPiece);
  std::size_t received = 0;
  std::size_t total = 0;
  int attempts = 0;
  while (!stop_) {
    const std::size_t before = received;
    const std::unique_ptr<Source> source = fetcher_(uri, received);
    if (source) {
      const int status = source->Status();
      if (status == 200) received = 0;  // It ignores Range: start over.
      if (status == 200 || (status == 206 && received > 0)) {
        total = received + source->Length();
      } else if (status >= 400 && status < 500) {
        return Fail(Outcome::kDownloadFailed,
                    "the server answered " + std::to_string(status));
      } else {
        total = 0;
      }
      while (total > received) {
        const int count = source->Read(piece.data(), piece.size());
        if (count <= 0) break;
        const auto size = static_cast<std::size_t>(count);
        const Answer answer = service_->Chunk(
            received, received + size >= total, {piece.data(), size}, total,
            "lwm2m", sha256, sha256);
        if (answer.status != 200) {
          const std::string why = answer.body.value("error", "refused");
          const Outcome outcome = why == ResultText(Result::kHashMismatch)
                                      ? Outcome::kHashMismatch
                                      : Outcome::kWrongPackage;
          return Fail(outcome, why);
        }
        received += size;
        Note(received, total);
        if (received >= total) {
          memory_.save(answer.body.value("version", ""));
          {
            const std::lock_guard<std::mutex> lock(mutex_);
            state_ = State::kUpdating;
          }
          Log("update: installed; restarting");
          installed_();
          return;
        }
      }
    }
    attempts = received > before ? 0 : attempts + 1;
    if (attempts >= kAttempts) break;
    std::unique_lock<std::mutex> lock(mutex_);
    wake_.wait_for(lock, retry_, [this] { return stop_.load(); });
  }
  Fail(Outcome::kDownloadFailed, "the download kept failing");
}

}  // namespace iot::ota
