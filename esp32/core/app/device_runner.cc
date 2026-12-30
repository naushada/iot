#include "device_runner.h"

#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

#include "log.h"

namespace iot {

bool RunnerConfig::operator==(const RunnerConfig& other) const {
  return uplink == other.uplink && device.serial == other.device.serial &&
         device.bs_uri == other.device.bs_uri &&
         device.bs_psk == other.device.bs_psk &&
         device.bs_identity == other.device.bs_identity &&
         device.keepalive == other.device.keepalive;
}

DeviceRunner::DeviceRunner(DataStore* store, ChannelFactory factory)
    : store_(store), factory_(std::move(factory)) {
  store_->Set("iot.conn.state", "idle");
  store_->Set("iot.dm.uri", "");
  thread_ = std::thread([this] { Run(); });
}

DeviceRunner::~DeviceRunner() {
  stop_ = true;
  thread_.join();
}

void DeviceRunner::Configure(const RunnerConfig& config) {
  // Takes effect at once: these do not need a new session.
  relay_.Configure(config.relay_enabled, config.default_password);
  const std::lock_guard<std::mutex> lock(mutex_);
  if (config == wanted_) return;
  wanted_ = config;
  ++generation_;
}

void DeviceRunner::SetNote(std::function<std::string()> note) {
  const std::lock_guard<std::mutex> lock(note_mutex_);
  note_ = std::move(note);
}

std::string DeviceRunner::Note() {
  std::function<std::string()> note;
  {
    const std::lock_guard<std::mutex> lock(note_mutex_);
    note = note_;
  }
  const std::string text = note ? note() : std::string();
  return text.empty() ? text : " (" + text + ")";
}

void DeviceRunner::SetUpdate(ota::CloudUpdate* update) {
  const std::lock_guard<std::mutex> lock(mutex_);
  update_ = update;
}

void DeviceRunner::Restart() {
  const std::lock_guard<std::mutex> lock(mutex_);
  ++generation_;
}

void DeviceRunner::Run() {
  std::unique_ptr<SecureChannel> channel;
  std::unique_ptr<DeviceClient> client;
  std::uint32_t running = 0;
  while (!stop_) {
    {
      const std::lock_guard<std::mutex> lock(mutex_);
      if (running != generation_) {
        running = generation_;
        client.reset();  // Before the channel it points at.
        channel = factory_();
        const DeviceConfig& device = wanted_.device;
        store_->Set("iot.conn.state", "idle");
        store_->Set("iot.dm.uri", "");
        if (!device.serial.empty() && !device.bs_uri.empty() &&
            !device.bs_psk.empty()) {
          client = std::make_unique<DeviceClient>(
              device, channel.get(),
              [this](const std::string& state) {
                Log("conn.state " + state + Note());
                store_->Set("iot.conn.state", state);
              },
              &relay_, update_);
        }
      }
    }
    if (client) {
      client->Poll(std::chrono::steady_clock::now(),
                   std::chrono::milliseconds(200));
      store_->Set("iot.dm.uri", client->dm_uri());
    }
    if (!client || !channel->IsOpen()) {
      std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
  }
}

}  // namespace iot
