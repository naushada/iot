/// @file
/// @brief Gets an update command to a device over a lossy link: Write /5/0/1,
/// then Execute /5/0/2, then Observe /5/0/27, each resent until it is answered.
/// CoAP's CON only asks for an acknowledgement; resending is the sender's job
/// (RFC 7252 section 4.2). No sockets, so it is tested on its own.
#ifndef MODULES_SERVER_LWM2M_INC_OTA_DELIVERY_H_
#define MODULES_SERVER_LWM2M_INC_OTA_DELIVERY_H_

#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace server::lwm2m::ota_delivery {

/// First byte of the CoAP token of the Write and the Execute.
inline constexpr std::uint8_t kTokenTag = 0x18;
/// First byte of the CoAP token of the Observe; progress notifications keep it.
inline constexpr std::uint8_t kObserveTag = 0x17;
/// Wait after the first send. It doubles after each resend.
inline constexpr std::chrono::seconds kFirstWait{2};
/// Resends before waiting to hear from the device again.
inline constexpr int kMaxResends = 4;

/// The requests, in the order they are sent.
enum class Step { kWrite, kExecute, kObserve };

/// @brief One job from cloud.update.pending.
struct Job {
  std::string endpoint;  ///< The device.
  std::string cid;       ///< Changes with every push.
  std::string url;       ///< The package address.
};

/// @brief What is known of a registered device.
struct Device {
  std::string location;  ///< Changes when it registers again.
  std::int64_t heard{0};  ///< Changes with every registration update.
};

/// @brief One request to send now. A resend has the same message id and
/// sequence number, so the device can tell it is a repeat.
struct Request {
  std::string endpoint;   ///< Where to.
  std::string url;        ///< For the Write.
  Step step;              ///< Which request.
  std::uint16_t msgid;    ///< CoAP message id.
  std::uint32_t seq;      ///< 24 bits, for the CoAP token.
};

/// @brief What an answer meant.
struct Outcome {
  /// kDelivered: the device has the command. kRefused: it will not take it.
  enum class Kind { kNone, kDelivered, kRefused };
  Kind kind{Kind::kNone};  ///< What happened.
  std::string endpoint;    ///< The device.
  std::string cid;         ///< The job.
  std::string url;         ///< The job.
  std::uint8_t code{0};    ///< The CoAP code of a refusal.
};

/// @brief Where each job stands. Thread-safe: the tick and the response handler
/// may run on different threads.
class Delivery {
 public:
  /// Returns a new CoAP message id.
  using MessageIds = std::function<std::uint16_t()>;

  /// @brief Creates an empty list.
  /// @param message_ids Where message ids come from.
  explicit Delivery(MessageIds message_ids) : message_ids_(message_ids) {}

  /// @brief Decides what to send now.
  /// @param jobs The jobs not yet delivered. A job that leaves the list, by
  /// delivery or abort, is forgotten.
  /// @param devices The registered devices, by endpoint.
  /// @param now Current time, against which resends are spaced.
  /// @return The requests, none for an offline device.
  std::vector<Request> Due(const std::vector<Job>& jobs,
                           const std::map<std::string, Device>& devices,
                           std::chrono::steady_clock::time_point now) {
    const std::lock_guard<std::mutex> lock(mutex_);
    std::map<std::string, const Job*> wanted;
    for (const auto& job : jobs) wanted[job.endpoint] = &job;

    for (const auto& [endpoint, job] : wanted) {
      State& state = states_[endpoint];
      if (state.cid != job->cid) {
        state = State{};
        state.cid = job->cid;
        state.url = job->url;
      }
    }
    std::vector<Request> out;
    for (auto it = states_.begin(); it != states_.end();) {
      State& state = it->second;
      // The Observe follows the delivery, when the job has left the list.
      if (state.step != Step::kObserve && wanted.count(it->first) == 0) {
        it = states_.erase(it);
        continue;
      }
      const auto device = devices.find(it->first);
      if (device != devices.end()) {
        Send(it->first, &state, device->second, now, &out);
      }
      if (state.step == Step::kObserve && state.given_up) {
        it = states_.erase(it);  // Only the progress is lost.
        continue;
      }
      ++it;
    }
    return out;
  }

  /// @brief Lists the devices this is exchanging requests with, or is about
  /// to: other requests to them wait. A device that stopped answering is not
  /// listed.
  /// @param jobs As for Due().
  /// @return Their endpoints.
  std::set<std::string> Claims(const std::vector<Job>& jobs) {
    const std::lock_guard<std::mutex> lock(mutex_);
    std::set<std::string> out;
    for (const auto& job : jobs) out.insert(job.endpoint);
    for (const auto& [endpoint, state] : states_) {
      if (state.given_up) {
        out.erase(endpoint);
      } else if (state.in_flight) {
        out.insert(endpoint);
      }
    }
    return out;
  }

  /// @brief Records an answer.
  /// @param seq From the answer's CoAP token.
  /// @param code The CoAP code; an empty acknowledgement is ignored.
  /// @return What it meant for the job.
  Outcome Answered(std::uint32_t seq, std::uint8_t code) {
    const std::lock_guard<std::mutex> lock(mutex_);
    const int kind = code >> 5;
    if (kind == 0) return {};
    for (auto it = states_.begin(); it != states_.end(); ++it) {
      State& state = it->second;
      if (!state.in_flight || state.seq != seq) continue;
      if (state.step == Step::kObserve) {
        states_.erase(it);
        return {};
      }
      const bool accepted = kind == 2;
      // A refusal of an Execute the device may already have had means it is
      // busy with it, or done: its status reads tell which.
      if (!accepted && !state.execute_may_have_arrived) {
        Outcome out{Outcome::Kind::kRefused, it->first, state.cid, state.url,
                    code};
        states_.erase(it);
        return out;
      }
      if (accepted && state.step == Step::kWrite) {
        state.step = Step::kExecute;
        state.in_flight = false;
        state.execute_may_have_arrived = false;
        return {};
      }
      Outcome out{Outcome::Kind::kDelivered, it->first, state.cid, state.url,
                  0};
      state.step = Step::kObserve;
      state.in_flight = false;
      return out;
    }
    return {};
  }

 private:
  struct State {
    std::string cid;
    std::string url;
    Step step{Step::kWrite};
    bool in_flight{false};  // Sent, not yet answered.
    bool given_up{false};
    bool execute_may_have_arrived{false};
    int resends{0};
    std::uint16_t msgid{0};
    std::uint32_t seq{0};
    std::chrono::steady_clock::time_point next{};
    Device sent_to;
  };

  void Send(const std::string& endpoint, State* state, const Device& device,
            std::chrono::steady_clock::time_point now,
            std::vector<Request>* out) {
    bool fresh = !state->in_flight;
    if (state->in_flight && device.location != state->sent_to.location) {
      // It registered again, and may have restarted and lost the address.
      if (state->step == Step::kExecute) {
        state->execute_may_have_arrived = true;
        state->step = Step::kWrite;
      }
      fresh = true;
    } else if (state->given_up) {
      if (device.heard == state->sent_to.heard) return;
      // Heard from again: the same request, a new round of resends.
      state->given_up = false;
      state->resends = 0;
    } else if (!fresh) {
      if (now < state->next) return;
      if (state->resends >= kMaxResends) {
        state->given_up = true;
        state->sent_to.heard = device.heard;
        return;
      }
      if (state->step == Step::kExecute) state->execute_may_have_arrived = true;
      ++state->resends;
    }
    if (fresh) {
      state->msgid = message_ids_();
      seq_ = (seq_ + 1) & 0xFFFFFF;
      state->seq = seq_;
      state->in_flight = true;
      state->given_up = false;
      state->resends = 0;
    }
    state->sent_to = device;
    state->next = now + kFirstWait * (1 << state->resends);
    out->push_back(
        {endpoint, state->url, state->step, state->msgid, state->seq});
  }

  MessageIds message_ids_;
  std::mutex mutex_;
  std::map<std::string, State> states_;  // By endpoint.
  std::uint32_t seq_{0};
};

}  // namespace server::lwm2m::ota_delivery

#endif  // MODULES_SERVER_LWM2M_INC_OTA_DELIVERY_H_
