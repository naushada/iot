/// @file
/// @brief Core side of the line protocol: requests, watches and events.
#ifndef ESP32_CORE_PROTOCOL_SERVER_H_
#define ESP32_CORE_PROTOCOL_SERVER_H_

#include <functional>
#include <mutex>
#include <set>
#include <string>
#include <utility>

#include "config_service.h"
#include "data_store.h"
#include "nlohmann/json.hpp"
#include "storage.h"
#include "update_service.h"

namespace iot {

/// @brief Answers requests and reports changes to watched keys. Handle() and
/// Flush() belong to one thread; publishes may come from any.
class ProtocolServer {
 public:
  /// Writes one line, without its newline.
  using Writer = std::function<void(const std::string&)>;
  /// Carries out "reboot" or "factory-reset".
  using Action = std::function<void(const std::string&)>;

  /// @brief Subscribes to the store.
  /// @param config Containers to serve; must outlive this object.
  /// @param store Change source; must outlive this object.
  /// @param writer Output line sink.
  /// @param action Action handler.
  ProtocolServer(ConfigService* config, DataStore* store, Writer writer,
                 Action action);

  /// @brief Handles one request line.
  /// @param text A line without its newline.
  void Handle(const std::string& text);

  /// @brief Sends events for watched keys published since the last call.
  /// Several publishes of one key become one event.
  void Flush();

  /// @brief Offers firmware update; without this /v1/update is not there.
  /// @param updater Must outlive this object.
  void SetUpdater(ota::UpdateService* updater) { updater_ = updater; }

  /// @brief Offers the flash's figures; without this /v1/storage is not there.
  /// @param reader Reads them; called on the thread that calls Handle().
  void SetStorage(storage::Reader reader) { storage_ = std::move(reader); }

  /// @brief Forgets all watches; call when the web side restarts.
  void Reset() { watched_.clear(); }

 private:
  struct Request {
    std::string id;
    std::string method;
    std::string path;
    Role role{Role::kNone};
    nlohmann::json body;
  };

  void Dispatch(const Request& request);
  void Read(const Request& request, bool state, const std::string& key);
  void Watch(const Request& request);
  void Unwatch(const Request& request);
  void Users(const Request& request, const std::string& id);
  void Update(const Request& request);
  void Reply(const Request& request, int status, const nlohmann::json& body);
  void Reply(const Request& request, const Result& result);
  bool Event(bool state, const std::string& key);
  bool Watched(bool state, const std::string& key) const;

  ConfigService* config_;
  DataStore* store_;
  Writer writer_;
  Action action_;
  ota::UpdateService* updater_{nullptr};
  storage::Reader storage_;
  std::set<std::string> watched_;
  std::mutex mutex_;
  std::set<std::string> changed_;
};

}  // namespace iot

#endif  // ESP32_CORE_PROTOCOL_SERVER_H_
