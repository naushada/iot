/// @file
/// @brief The device side of the LwM2M session: bootstrap, register, keep the
/// registration alive and answer the server. The protocol logic is the shared
/// code under apps/; this class drives it over a SecureChannel.
#ifndef ESP32_CORE_LWM2M_DEVICE_CLIENT_H_
#define ESP32_CORE_LWM2M_DEVICE_CLIENT_H_

#include <chrono>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "cloud_update.h"
#include "lwm2m_bootstrap_client.hpp"
#include "lwm2m_dm_client.hpp"
#include "lwm2m_object_store.hpp"
#include "lwm2m_registration_client.hpp"
#include "relay.h"
#include "secure_channel.h"

namespace iot {

/// @brief What a device needs to know before it can bootstrap.
struct DeviceConfig {
  std::string serial;  ///< Also the LwM2M endpoint name.
  std::string bs_uri;  ///< coaps://host:port
  std::string bs_psk;  ///< Raw bytes.
  /// Bootstrap PSK identity; empty derives it from the serial.
  std::string bs_identity;
  /// Reported as the firmware version, /3/0/3.
  std::string version{"0.1.0"};
  /// Reported as the IP address, /4/0/4.
  std::string lan_ip;
  /// Time between NAT keepalive pings; zero sends none.
  std::chrono::seconds keepalive{0};
};

/// @brief Single-threaded LwM2M client state machine, advanced by Poll().
class DeviceClient {
 public:
  /// Time as seen by Poll().
  using TimePoint = std::chrono::steady_clock::time_point;
  /// Receives the iot.conn.state tokens: bootstrapping, bootstrapped,
  /// dm-connecting, dm-connected, registered, failed.
  using StateSink = std::function<void(const std::string&)>;

  /// @brief Builds the object store; no network traffic yet.
  /// @param config Identity and bootstrap server.
  /// @param channel Transport; must outlive this object.
  /// @param sink Called on each state change; may be empty.
  /// @param relay Serves Object 33001 and must outlive this object; without one
  /// the board has no such object.
  /// @param update Serves Object 5, likewise.
  DeviceClient(DeviceConfig config, SecureChannel* channel, StateSink sink,
               Relay* relay = nullptr, ota::CloudUpdate* update = nullptr);

  /// @brief One turn: handle at most one datagram, then run the timers.
  /// @param now Current time, passed in so tests control it.
  /// @param wait Longest time to wait for a datagram.
  void Poll(TimePoint now, std::chrono::milliseconds wait);

  /// @brief The current connection state.
  /// @return The last token given to the sink, or "idle".
  const std::string& state() const { return state_; }

  /// @brief The device-management server delivered by bootstrap.
  /// @return Its URI, or empty before bootstrap.
  const std::string& dm_uri() const { return dm_uri_; }

 private:
  enum class Phase { kIdle, kBootstrap, kRegistration };

  void AddRelayObject(Relay* relay);
  void AddFirmwareObject(ota::CloudUpdate* update);
  void StartBootstrap(TimePoint now);
  void StartRegistration(TimePoint now);
  void Fail(TimePoint now, const std::string& why);
  void Handle(const std::string& datagram);
  void RunTimers(TimePoint now);
  void SendUpdate();
  void NotifyProgress(TimePoint now);
  bool Send(const std::string& datagram);
  void SendRequest(std::string datagram);
  const char* Server() const;
  void SetState(const std::string& state);
  std::string NextToken();

  DeviceConfig config_;
  SecureChannel* channel_;
  StateSink sink_;

  std::shared_ptr<lwm2m::ObjectStore> store_;
  std::shared_ptr<lwm2m::DmClient> dm_;
  std::unique_ptr<lwm2m::bootstrap::Client> bootstrap_;
  std::unique_ptr<lwm2m::RegistrationClient> registration_;
  CoAPAdapter coap_;

  Phase phase_{Phase::kIdle};
  std::string state_{"idle"};
  bool bootstrapped_{false};
  TimePoint retry_at_{};
  TimePoint deadline_{};
  TimePoint next_ping_{};
  ota::CloudUpdate* update_{nullptr};
  std::string progress_;  // What was last notified.
  TimePoint next_progress_{};
  std::uint16_t message_id_{0};
  // /bs or Register, sent again until answered (RFC 7252 section 4.2).
  struct Request {
    std::string datagram;
    std::uint16_t id{0};
    int resends{0};
    std::optional<TimePoint> next;  // Unset until the first timer run.
  };
  std::optional<Request> request_;
  // The latest requests of this session, by message id, with their answers.
  std::deque<std::pair<std::uint16_t, std::string>> answered_;

  // Device-management account delivered by bootstrap.
  std::string dm_uri_;
  std::string dm_identity_;
  std::string dm_key_;
  std::chrono::seconds lifetime_{90};
  std::string binding_{"U"};
};

}  // namespace iot

#endif  // ESP32_CORE_LWM2M_DEVICE_CLIENT_H_
