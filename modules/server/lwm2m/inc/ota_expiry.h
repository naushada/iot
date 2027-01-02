/// @file
/// @brief Gives up on update commands that were never delivered: a job left in
/// cloud.update.pending longer than its lifetime is dropped, so a device that
/// comes back much later does not install what nobody remembers asking for.
#ifndef MODULES_SERVER_LWM2M_INC_OTA_EXPIRY_H_
#define MODULES_SERVER_LWM2M_INC_OTA_EXPIRY_H_

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace server::lwm2m::ota_expiry {

/// How long a job may wait to be delivered.
inline constexpr std::chrono::hours kJobLifetime{24 * 7};
/// Result code of an expired job in cloud.update.status.
inline constexpr int kExpiredResult = 12;

/// @brief What a sweep of the pending jobs found.
struct Sweep {
  nlohmann::json pending = nlohmann::json::array();  ///< The jobs to keep.
  std::vector<std::string> expired;  ///< Endpoints whose job was dropped.
  bool changed{false};               ///< True if pending is to be written back.
};

/// @brief Drops the jobs older than their lifetime. A job with no queued_at
/// (from an earlier release) is stamped and its lifetime starts now.
/// @param pending cloud.update.pending.
/// @param now Wall-clock time: the stamp has to survive a restart.
/// @return The jobs to keep and those dropped.
inline Sweep Expire(const nlohmann::json& pending,
                    std::chrono::system_clock::time_point now) {
  using std::chrono::seconds;
  const std::int64_t now_s =
      std::chrono::duration_cast<seconds>(now.time_since_epoch()).count();
  Sweep out;
  if (!pending.is_array()) return out;
  for (nlohmann::json job : pending) {
    if (!job.is_object()) continue;
    if (!job.contains("queued_at") || !job["queued_at"].is_number_integer()) {
      job["queued_at"] = now_s;
      out.changed = true;
    } else if (seconds(now_s - job["queued_at"].get<std::int64_t>()) >
               kJobLifetime) {
      out.expired.push_back(job.value("endpoint", std::string()));
      out.changed = true;
      continue;
    }
    out.pending.push_back(std::move(job));
  }
  return out;
}

/// @brief Marks the status rows of expired jobs as ended.
/// @param status cloud.update.status, changed in place.
/// @param expired The endpoints whose job was dropped.
inline void MarkExpired(nlohmann::json& status,
                        const std::vector<std::string>& expired) {
  if (!status.is_array()) return;
  for (auto& row : status) {
    for (const auto& endpoint : expired) {
      if (!row.is_object() || row.value("serial", std::string()) != endpoint ||
          row.value("result", 0) != 0) {
        continue;
      }
      row["state"] = 0;
      row["result"] = kExpiredResult;
      row["reason"] = "not delivered within 7 days";
    }
  }
}

}  // namespace server::lwm2m::ota_expiry

#endif  // MODULES_SERVER_LWM2M_INC_OTA_EXPIRY_H_
