/// @file
/// @brief Resends the DM server's confirmable requests until the device
/// acknowledges them, one outstanding request per device (RFC 7252 sections
/// 4.2 and 4.7). No sockets, so it is tested on its own.
#ifndef MODULES_SERVER_LWM2M_INC_OUTBOX_H_
#define MODULES_SERVER_LWM2M_INC_OUTBOX_H_

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace server::lwm2m::outbox {

/// Wait after the first send (ACK_TIMEOUT). It doubles after each resend.
inline constexpr std::chrono::seconds kFirstWait{2};
/// Resends of one request before it is dropped (MAX_RETRANSMIT).
inline constexpr int kMaxResends = 4;
/// Requests one device may have waiting.
inline constexpr std::size_t kMaxQueued = 32;

/// @brief Where a device is reached.
struct Peer {
  std::string host;        ///< Address.
  std::uint16_t port{0};  ///< UDP port.
};

/// @brief One datagram to send now.
struct Datagram {
  Peer peer;          ///< Where to.
  std::string frame;  ///< The CoAP message.
};

/// @brief The requests waiting for each device. Thread-safe.
class Outbox {
 public:
  using Time = std::chrono::steady_clock::time_point;

  /// @brief Queues a request; Due() sends it.
  /// @param endpoint The device.
  /// @param peer Where it is now.
  /// @param frame A confirmable CoAP request.
  /// @param key A waiting request with the same key is replaced in its place:
  /// a newer poll supersedes an older one.
  /// @param urgent Goes ahead of the others that have not been sent.
  void Push(const std::string& endpoint, const Peer& peer, std::string frame,
            const std::string& key, bool urgent = false) {
    const std::lock_guard<std::mutex> lock(mutex_);
    Queue& queue = queues_[endpoint];
    queue.peer = peer;
    const std::size_t first = queue.in_flight ? 1 : 0;
    for (std::size_t i = first; i < queue.requests.size(); ++i) {
      if (queue.requests[i].key != key) continue;
      queue.requests[i].frame = std::move(frame);
      return;
    }
    if (queue.requests.size() >= kMaxQueued) return;
    const auto at = urgent ? queue.requests.begin() + first
                           : queue.requests.end();
    queue.requests.insert(at, Request{std::move(frame), key});
  }

  /// @brief Holds back the next request of these devices, so that another
  /// exchange with them has the link to itself. What is in flight goes on.
  /// @param endpoints The devices; replaces those given before.
  void Hold(std::set<std::string> endpoints) {
    const std::lock_guard<std::mutex> lock(mutex_);
    held_ = std::move(endpoints);
  }

  /// @brief Lists the devices with a request awaiting its acknowledgement.
  /// @return Their endpoints.
  std::set<std::string> Busy() {
    const std::lock_guard<std::mutex> lock(mutex_);
    std::set<std::string> out;
    for (const auto& [endpoint, queue] : queues_) {
      if (queue.in_flight) out.insert(endpoint);
    }
    return out;
  }

  /// @brief Decides what to send now.
  /// @param now Current time, against which resends are spaced.
  /// @return At most one datagram for each device.
  std::vector<Datagram> Due(Time now) {
    const std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Datagram> out;
    for (auto it = queues_.begin(); it != queues_.end();) {
      Queue& queue = it->second;
      if (queue.in_flight && now >= queue.next) {
        if (queue.resends >= kMaxResends) {
          queue.requests.pop_front();
          queue.in_flight = false;
        } else {
          ++queue.resends;
          Send(&queue, now, &out);
        }
      }
      if (!queue.in_flight && !held_.count(it->first)) Start(&queue, now, &out);
      // Nothing left: a bootstrap peer's address is not used again.
      it = queue.requests.empty() ? queues_.erase(it) : std::next(it);
    }
    return out;
  }

  /// @brief Records an acknowledgement or a reset.
  /// @param message_id The message id it carries.
  /// @param now Current time.
  /// @return The device's next request, if there is one.
  std::vector<Datagram> Acknowledged(std::uint16_t message_id, Time now) {
    const std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Datagram> out;
    for (auto& [endpoint, queue] : queues_) {
      if (!queue.in_flight ||
          MessageId(queue.requests.front().frame) != message_id) {
        continue;
      }
      queue.requests.pop_front();
      queue.in_flight = false;
      if (!held_.count(endpoint)) Start(&queue, now, &out);
      break;
    }
    return out;
  }

  /// @brief Drops the requests of devices that are no longer registered.
  /// @param registered The endpoints to keep.
  void Keep(const std::set<std::string>& registered) {
    const std::lock_guard<std::mutex> lock(mutex_);
    for (auto it = queues_.begin(); it != queues_.end();) {
      it = registered.count(it->first) ? std::next(it) : queues_.erase(it);
    }
  }

 private:
  struct Request {
    std::string frame;
    std::string key;
  };
  struct Queue {
    Peer peer;
    std::deque<Request> requests;
    bool in_flight{false};  // The front has been sent.
    int resends{0};
    Time next{};
  };

  // The CoAP message id is the third and fourth byte (RFC 7252 section 3).
  static std::uint16_t MessageId(const std::string& frame) {
    if (frame.size() < 4) return 0;
    return static_cast<std::uint16_t>(
        (static_cast<unsigned char>(frame[2]) << 8) |
        static_cast<unsigned char>(frame[3]));
  }

  static void Start(Queue* queue, Time now, std::vector<Datagram>* out) {
    if (queue->requests.empty()) return;
    queue->in_flight = true;
    queue->resends = 0;
    Send(queue, now, out);
  }

  static void Send(Queue* queue, Time now, std::vector<Datagram>* out) {
    queue->next = now + kFirstWait * (1 << queue->resends);
    out->push_back({queue->peer, queue->requests.front().frame});
  }

  std::mutex mutex_;
  std::map<std::string, Queue> queues_;  // By endpoint.
  std::set<std::string> held_;
};

}  // namespace server::lwm2m::outbox

#endif  // MODULES_SERVER_LWM2M_INC_OUTBOX_H_
