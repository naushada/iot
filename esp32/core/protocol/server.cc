#include "server.h"

#include <mbedtls/base64.h>

#include <chrono>
#include <mutex>
#include <set>
#include <string>
#include <utility>

#include "line.h"
#include "log.h"
#include "users.h"

namespace iot {
namespace {

constexpr char kUpdatedKey[] = "update.last.time";
// 2025-01-01: any earlier time means the clock has not been set.
constexpr std::chrono::seconds kClockSet{1735689600};

constexpr char kConfig[] = "/v1/config";
constexpr char kState[] = "/v1/state";
constexpr char kUsers[] = "/v1/users";

// True if `path` is `prefix` or below it; `rest` receives what follows.
bool Under(const std::string& path, const std::string& prefix,
           std::string* rest) {
  if (path.compare(0, prefix.size(), prefix) != 0) return false;
  if (path.size() == prefix.size()) {
    rest->clear();
    return true;
  }
  if (path[prefix.size()] != '/') return false;
  *rest = path.substr(prefix.size() + 1);
  return true;
}

std::string Dump(const nlohmann::json& value) {
  return value.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
}

}  // namespace

ProtocolServer::ProtocolServer(ConfigService* config, DataStore* store,
                               Writer writer, Action action)
    : config_(config),
      store_(store),
      writer_(std::move(writer)),
      action_(std::move(action)) {
  store_->Subscribe([this](const std::string& key) {
    const std::lock_guard<std::mutex> lock(mutex_);
    changed_.insert(key);
  });
}

void ProtocolServer::Handle(const std::string& text) {
  std::string rest = text;
  Request request;
  request.id = line::TakeWord(&rest);
  request.method = line::TakeWord(&rest);
  request.path = line::TakeWord(&rest);
  request.role = ParseRole(line::TakeWord(&rest));
  if (request.id.empty() ||
      request.id.find_first_not_of("0123456789") != std::string::npos) {
    return;  // Nothing to reply to.
  }
  if (text.size() >= line::kMaxBody) {
    return Reply(request, {413, "request too large"});
  }
  if (!rest.empty()) {
    request.body = nlohmann::json::parse(rest, nullptr, false);
    if (request.body.is_discarded()) {
      return Reply(request, {400, "body is not JSON"});
    }
  }
  Dispatch(request);
}

void ProtocolServer::Update(const Request& request) {
  if (updater_ == nullptr) {
    return Reply(request, {404, "not available on this device"});
  }
  if (request.method == "GET") {
    ota::Answer info = updater_->Info();
    info.body["updated_at"] = config_->Value(kUpdatedKey);
    return Reply(request, info.status, info.body);
  }
  if (request.method != "POST") return Reply(request, {404, "unknown path"});
  if (request.role < Role::kAdmin) return Reply(request, {403, "admin only"});
  if (users::Verify(*config_, "admin", "admin") != Role::kNone) {
    return Reply(
        request,
        {403,
         "change the default admin password first (Users page, user admin)"});
  }
  const auto& body = request.body;
  if (!body.is_object() || !body.contains("offset") ||
      !body["offset"].is_number_unsigned() || !body.contains("last") ||
      !body["last"].is_boolean() || !body.contains("data") ||
      !body["data"].is_string()) {
    return Reply(request, {400, "offset, last and data required"});
  }
  const auto& text = body["data"].get_ref<const std::string&>();
  std::string data(text.size() / 4 * 3 + 3, '\0');
  std::size_t size = 0;
  if (mbedtls_base64_decode(reinterpret_cast<unsigned char*>(data.data()),
                            data.size(), &size,
                            reinterpret_cast<const unsigned char*>(text.data()),
                            text.size()) != 0) {
    return Reply(request, {400, "data is not base64"});
  }
  data.resize(size);
  const ota::Answer answer = updater_->Chunk(
      body["offset"].get<std::size_t>(), body["last"].get<bool>(), data,
      body.contains("size") && body["size"].is_number_unsigned()
          ? body["size"].get<std::size_t>()
          : 0,
      "upload",
      body.contains("upload") && body["upload"].is_string()
          ? body["upload"].get<std::string>()
          : std::string());
  if (answer.status == 200 && answer.body.contains("version")) {  // Installed.
    const auto now = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch());
    // A clock that was never set reads as 1970: better no time than that.
    config_->Set({{kUpdatedKey, now > kClockSet ? now.count() : 0}},
                 Role::kAdmin);
  }
  Reply(request, answer.status, answer.body);
}

void ProtocolServer::Dispatch(const Request& request) {
  const std::string& method = request.method;
  const std::string& path = request.path;
  std::string key;

  if (path == "/version" && method == "GET") {
    return Reply(request, 200, {{"versions", {"v1"}}});
  }
  if (path == "/v1/session" && method == "POST") {
    const auto& body = request.body;
    if (!body.is_object() || !body.contains("user") ||
        !body.contains("password") || !body["user"].is_string() ||
        !body["password"].is_string()) {
      return Reply(request, {400, "user and password required"});
    }
    const Role role = users::Verify(*config_, body["user"].get<std::string>(),
                                    body["password"].get<std::string>());
    if (role == Role::kNone) return Reply(request, {401, "bad credentials"});
    return Reply(request, 200, {{"role", RoleName(role)}});
  }
  // Everything else needs a session.
  if (request.role == Role::kNone) return Reply(request, {403, "no role"});

  if (path == "/v1/watch" && method == "POST") return Watch(request);
  if (path == "/v1/watch" && method == "DELETE") return Unwatch(request);
  if (path == "/v1/log" && method == "GET") {
    return Reply(request, 200, {{"text", RecentLog()}});
  }
  if (path == "/v1/actions/reboot" || path == "/v1/actions/factory-reset") {
    if (method != "POST") return Reply(request, {404, "unknown path"});
    const bool reboot = path == "/v1/actions/reboot";
    const Role needed = reboot ? Role::kEngineer : Role::kAdmin;
    if (request.role < needed) return Reply(request, {403, "not allowed"});
    Reply(request, 202, {{"accepted", true}});
    return action_(reboot ? "reboot" : "factory-reset");
  }
  if (path == "/v1/update") return Update(request);
  if (path == "/v1/storage" && method == "GET" && storage_) {
    return Reply(request, 200, storage::ToJson(storage_()));
  }
  if (path == "/v1/actions/ui-served" && method == "POST") {
    Reply(request, 202, {{"accepted", true}});
    return action_("ui-served");
  }
  if (path == "/v1/actions/wifi-scan") {
    if (method != "POST") return Reply(request, {404, "unknown path"});
    if (request.role < Role::kEngineer) {
      return Reply(request, {403, "not allowed"});
    }
    Reply(request, 202, {{"accepted", true}});
    return action_("wifi-scan");
  }
  if (Under(path, kUsers, &key)) return Users(request, key);
  if (Under(path, kState, &key)) {
    if (method == "GET") return Read(request, true, key);
    return Reply(request, {403, "state cannot be written"});
  }
  if (Under(path, kConfig, &key)) {
    if (method == "GET") return Read(request, false, key);
    if (method == "PATCH" && key.empty()) {
      const Result result = config_->Set(request.body, request.role);
      if (result.status != 202) return Reply(request, result);
      return Reply(request, 202, {{"count", request.body.size()}});
    }
    if (method == "PUT" && !key.empty()) {
      const Result result = config_->Set({{key, request.body}}, request.role);
      if (result.status != 202) return Reply(request, result);
      return Reply(request, 202, {{"key", key}});
    }
    if (method == "DELETE" && !key.empty()) {
      return Reply(request, config_->Reset(key, request.role));
    }
  }
  Reply(request, {404, "unknown path"});
}

void ProtocolServer::Users(const Request& request, const std::string& id) {
  if (request.method == "GET" && id.empty()) {
    return Reply(request, 200, {{"users", users::List(*config_)}});
  }
  if (request.method == "POST" && id.empty()) {
    return Reply(request, users::Put(config_, request.body, request.role));
  }
  if (request.method == "DELETE" && !id.empty()) {
    return Reply(request, users::Remove(config_, id, request.role));
  }
  Reply(request, {404, "unknown path"});
}

void ProtocolServer::Read(const Request& request, bool state,
                          const std::string& key) {
  if (!key.empty()) {
    const auto entry =
        state ? config_->StateEntry(key) : config_->ConfigEntry(key);
    if (!entry) return Reply(request, {404, "unknown key"});
    return Reply(request, 200, *entry);
  }
  int count = 0;
  for (const auto& name : config_->Keys(state)) {
    if (Event(state, name)) ++count;
  }
  Reply(request, 200, {{"count", count}});
}

void ProtocolServer::Watch(const Request& request) {
  if (!request.body.is_array()) return Reply(request, {400, "expected list"});
  std::set<std::string> added;
  for (const auto& item : request.body) {
    std::string key;
    const std::string path =
        item.is_string() ? item.get<std::string>() : std::string();
    if (!Under(path, kConfig, &key) && !Under(path, kState, &key)) {
      return Reply(request, {404, "cannot watch that path"});
    }
    added.insert(path);
  }
  watched_.insert(added.begin(), added.end());
  // Snapshot first, then the reply; later publishes arrive through Flush().
  int count = 0;
  for (const bool state : {false, true}) {
    const std::string container = state ? kState : kConfig;
    for (const auto& key : config_->Keys(state)) {
      if ((added.count(container) != 0 ||
           added.count(container + "/" + key) != 0) &&
          Event(state, key)) {
        ++count;
      }
    }
  }
  Reply(request, 200, {{"count", count}});
}

void ProtocolServer::Unwatch(const Request& request) {
  if (request.body.is_array()) {
    for (const auto& item : request.body) {
      if (item.is_string()) watched_.erase(item.get<std::string>());
    }
  } else {
    watched_.clear();
  }
  Reply(request, {204, ""});
}

bool ProtocolServer::Watched(bool state, const std::string& key) const {
  const std::string container = state ? kState : kConfig;
  return watched_.count(container) != 0 ||
         watched_.count(container + "/" + key) != 0;
}

bool ProtocolServer::Event(bool state, const std::string& key) {
  const auto entry =
      state ? config_->StateEntry(key) : config_->ConfigEntry(key);
  if (!entry) return false;
  const std::string path = std::string(state ? kState : kConfig) + "/" + key;
  for (const auto& text : line::Encode("* EVENT " + path, "*", Dump(*entry))) {
    writer_(text);
  }
  return true;
}

void ProtocolServer::Flush() {
  std::set<std::string> changed;
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    changed.swap(changed_);
  }
  for (const auto& key : changed) {
    for (const bool state : {false, true}) {
      if (Watched(state, key)) Event(state, key);
    }
  }
}

void ProtocolServer::Reply(const Request& request, int status,
                           const nlohmann::json& body) {
  const std::string text = body.is_null() ? std::string() : Dump(body);
  for (const auto& out : line::Encode(request.id + " " + std::to_string(status),
                                      request.id, text)) {
    writer_(out);
  }
}

void ProtocolServer::Reply(const Request& request, const Result& result) {
  nlohmann::json body;
  if (!result.error.empty()) body["error"] = result.error;
  Reply(request, result.status, body);
}

}  // namespace iot
