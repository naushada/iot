#include "update_service.h"

#include <mutex>
#include <utility>

namespace iot::ota {
namespace {

Answer Refused(int status, const std::string& why, std::size_t expected) {
  return {status, {{"error", why}, {"expected", expected}}};
}

}  // namespace

UpdateService::UpdateService(UpdateTarget* target, Hardware hardware,
                             std::string version,
                             std::function<SlotStatus()> slots)
    : target_(target),
      hardware_(std::move(hardware)),
      version_(std::move(version)),
      slots_(std::move(slots)) {}

bool UpdateService::Active() const {
  return installer_ != nullptr && clock_() - heard_ < kIdleLimit;
}

Answer UpdateService::Info() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  const SlotStatus slots = slots_();
  const std::string stage = installer_ != nullptr && !Active()
                                ? std::string("stalled")
                                : progress_.stage;
  return {200,
          {{"version", version_},
           {"board", hardware_.board},
           {"running", slots.running},
           {"other_version", slots.other_version},
           {"pending", slots.pending},
           {"rolled_back", slots.rolled_back},
           {"installed", installed_},
           {"progress",
            {{"source", progress_.source},
             {"stage", stage},
             {"size", progress_.size},
             {"received", received_},
             {"written", progress_.written},
             {"error", progress_.error}}}}};
}

Answer UpdateService::Chunk(std::size_t offset, bool last,
                            std::string_view data, std::size_t size,
                            const std::string& source, const std::string& id,
                            const std::string& sha256) {
  const std::lock_guard<std::mutex> lock(mutex_);
  // Writing again would overwrite the slot that is about to start.
  if (installed_) {
    return Refused(409, "an update is installed: restart the device", 0);
  }
  const std::string owner = source + "/" + id;
  if (Active() && owner != owner_) {
    return Refused(409, "another update is in progress", 0);
  }
  if (offset == 0) {
    owner_ = owner;
    installer_ = std::make_unique<PackageInstaller>(target_, hardware_, sha256);
    received_ = 0;
    progress_ = {source, "receiving", "", size, 0};
  }
  // Only the upload's owner is told where to resume.
  if (!installer_ || owner != owner_ || offset != received_) {
    return Refused(409, "upload out of step",
                   installer_ && owner == owner_ ? received_ : 0);
  }
  heard_ = clock_();
  Result result = installer_->Feed(data);
  received_ += data.size();
  if (result == Result::kOk && last) result = installer_->Finish();
  progress_.written = installer_->Written();
  if (result != Result::kOk) {
    installer_.reset();
    progress_.stage = "failed";
    progress_.error = ResultText(result);
    return Refused(400, progress_.error, 0);
  }
  Answer answer{200, {{"received", received_}, {"written", progress_.written}}};
  if (last) {
    answer.body["version"] = installer_->Version();
    installed_ = true;
    progress_.stage = "installed";
    installer_.reset();
  }
  return answer;
}

}  // namespace iot::ota
