/// @file
/// @brief Runs the LwM2M client on its own thread from the stored config, so a
/// slow handshake never stalls the line protocol.
#ifndef ESP32_CORE_APP_DEVICE_RUNNER_H_
#define ESP32_CORE_APP_DEVICE_RUNNER_H_

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "data_store.h"
#include "device_client.h"
#include "secure_channel.h"

namespace iot {

/// @brief What the client needs; a change restarts the session.
struct RunnerConfig {
  /// Identity, bootstrap server and key.
  DeviceConfig device;
  /// iot.relay.enable.
  bool relay_enabled{false};
  /// True while the admin password is the built-in one.
  bool default_password{true};
  /// The uplink in use ("wlan0 192.168.1.11"); empty where the platform does
  /// not track it. The session's socket is bound to it.
  std::string uplink;

  /// @brief Compares the parts that need a new session.
  /// @param other Value to compare with.
  /// @return True if equal.
  bool operator==(const RunnerConfig& other) const;
};

/// @brief Owns the client thread.
class DeviceRunner {
 public:
  /// Creates a fresh transport for each session.
  using ChannelFactory = std::function<std::unique_ptr<SecureChannel>()>;

  /// @brief Does not start the thread.
  /// @param store Receives iot.conn.state and iot.dm.uri.
  /// @param factory Transport factory.
  DeviceRunner(DataStore* store, ChannelFactory factory);
  ~DeviceRunner();
  DeviceRunner(const DeviceRunner&) = delete;
  DeviceRunner& operator=(const DeviceRunner&) = delete;

  /// @brief Hands over the wanted configuration. Without a serial, server and
  /// key the client stays idle.
  /// @param config New configuration.
  void Configure(const RunnerConfig& config);

  /// @brief The relay, for the platform to give it a connector.
  /// @return It; lives as long as this object.
  Relay& GetRelay() { return relay_; }

  /// @brief Gives the board Object 5. Call before the first Configure().
  /// @param update Must outlive this object.
  void SetUpdate(ota::CloudUpdate* update);

  /// @brief Drops the session and bootstraps again.
  void Restart();

  /// @brief Adds text to each connection-state line of the log, for details
  /// only the platform knows (the ESP32 adds its free heap).
  /// @param note Called on the runner's thread; returns the text, or empty.
  void SetNote(std::function<std::string()> note);

 private:
  void Run();
  std::string Note();

  DataStore* store_;
  ChannelFactory factory_;
  Relay relay_;  // Before the thread that uses it.
  ota::CloudUpdate* update_{nullptr};
  std::mutex mutex_;
  std::mutex note_mutex_;  // Guards note_ only; never held with mutex_.
  std::function<std::string()> note_;
  RunnerConfig wanted_;
  std::uint32_t generation_{0};
  std::atomic<bool> stop_{false};
  std::thread thread_;
};

}  // namespace iot

#endif  // ESP32_CORE_APP_DEVICE_RUNNER_H_
