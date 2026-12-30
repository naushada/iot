#include "api.h"

#include <mbedtls/base64.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "stats.h"

namespace iot::web {
namespace {

constexpr char kCookie[] = "iot-session=";
constexpr std::size_t kMaxSessions = 8;
constexpr std::chrono::minutes kSessionIdle{30};
constexpr std::chrono::seconds kWatchIdle{60};
constexpr int kMaxPollSeconds = 60;

Response Json(const nlohmann::json& body, int status = 200) {
  Response response;
  response.status = status;
  response.body =
      body.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
  return response;
}

Response Error(int status, const std::string& text) {
  return Json({{"ok", false}, {"err", text}}, status);
}

// Turns a protocol reply into the UI's {"ok":..} form.
Response Plain(const Reply& reply) {
  if (reply.status < 300) return Json({{"ok", true}});
  std::string text = "request failed";
  if (reply.body.is_object() && reply.body.contains("error")) {
    text = reply.body["error"].get<std::string>();
  }
  return Error(reply.status, text);
}

std::string Token(const std::string& cookie) {
  auto start = cookie.find(kCookie);
  if (start == std::string::npos) return {};
  start += sizeof kCookie - 1;
  return cookie.substr(start, cookie.find(';', start) - start);
}

std::string Access(const std::string& role) {
  if (role == "admin") return "Admin";
  return role == "engineer" ? "Engineer" : "Viewer";
}

nlohmann::json ValueOf(const std::map<std::string, nlohmann::json>& events,
                       const std::string& path) {
  const auto found = events.find(path);
  if (found == events.end() || !found->second.is_object() ||
      !found->second.contains("value")) {
    return nullptr;
  }
  return found->second["value"];
}

// Firmware bytes per message to the core: as base64 it stays under the
// protocol's 16 KB limit.
constexpr std::size_t kUpdatePiece = std::size_t{8} * 1024;

int PollSeconds(const Request& request) {
  const auto found = request.query.find("timeout");
  if (found == request.query.end()) return 0;
  return std::clamp(std::atoi(found->second.c_str()), 0, kMaxPollSeconds);
}

}  // namespace

Api::Api(CoreLink* link, TokenSource tokens)
    : link_(link), tokens_(std::move(tokens)) {}

Api::Session* Api::Find(const Request& request, TimePoint now) {
  const auto found = sessions_.find(Token(request.cookie));
  if (found == sessions_.end()) return nullptr;
  if (now - found->second.last_used > kSessionIdle) {
    sessions_.erase(found);
    return nullptr;
  }
  found->second.last_used = now;
  return &found->second;
}

Response Api::Login(const Request& request, TimePoint now) {
  const auto body = nlohmann::json::parse(request.body, nullptr, false);
  if (!body.is_object() || !body.contains("id") || !body.contains("password")) {
    return Error(400, "id and password required");
  }
  const Reply reply =
      link_->Call("POST", "/v1/session", "-",
                  {{"user", body["id"]}, {"password", body["password"]}});
  if (reply.status != 200) return Error(401, "invalid credentials");

  if (sessions_.size() >= kMaxSessions) {
    const auto oldest = std::min_element(
        sessions_.begin(), sessions_.end(), [](const auto& a, const auto& b) {
          return a.second.last_used < b.second.last_used;
        });
    sessions_.erase(oldest);
  }
  const std::string role = reply.body["role"].get<std::string>();
  const std::string token = tokens_();
  sessions_[token] = {role, now};
  Response response = Json({{"ok", true},
                            {"role", body["id"] == "admin" ? "admin" : "user"},
                            {"access", Access(role)}});
  response.set_cookie = kCookie + token + "; Path=/; HttpOnly; SameSite=Strict";
  return response;
}

Response Api::DbGet(const Request& request, const std::string& role) {
  const auto body = nlohmann::json::parse(request.body, nullptr, false);
  if (!body.is_object() || !body.contains("keys") || !body["keys"].is_array()) {
    return Error(400, "missing 'keys' array");
  }
  const Reply config = link_->Call("GET", "/v1/config", role);
  const Reply state = link_->Call("GET", "/v1/state", role);
  if (config.status != 200 || state.status != 200) return Plain(state);
  auto data = nlohmann::json::object();
  for (const auto& item : body["keys"]) {
    if (!item.is_string()) continue;
    const std::string key = item.get<std::string>();
    auto value = ValueOf(config.events, "/v1/config/" + key);
    if (value.is_null()) value = ValueOf(state.events, "/v1/state/" + key);
    data[key] = value;
  }
  return Json({{"ok", true}, {"data", data}});
}

Response Api::DbSet(const Request& request, const std::string& role) {
  const auto body = nlohmann::json::parse(request.body, nullptr, false);
  if (!body.is_object() || !body.contains("pairs") ||
      !body["pairs"].is_array()) {
    return Error(400, "missing 'pairs' array");
  }
  auto values = nlohmann::json::object();
  for (const auto& pair : body["pairs"]) {
    if (!pair.is_object() || !pair.contains("key") || !pair.contains("value") ||
        !pair["key"].is_string()) {
      return Error(400, "bad pair");
    }
    values[pair["key"].get<std::string>()] = pair["value"];
  }
  const Reply reply = link_->Call("PATCH", "/v1/config", role, values);
  if (reply.status >= 300) return Plain(reply);
  return Json({{"ok", true}, {"changed", values.size()}});
}

Response Api::Users(const Request& request, const std::string& role) {
  if (request.method == "GET") {
    const Reply reply = link_->Call("GET", "/v1/users", role);
    if (reply.status != 200) return Plain(reply);
    return Json({{"ok", true}, {"users", reply.body["users"]}});
  }
  if (request.method == "POST") {
    const auto body = nlohmann::json::parse(request.body, nullptr, false);
    if (!body.is_object()) return Error(400, "expected object");
    return Plain(link_->Call("POST", "/v1/users", role, body));
  }
  const auto id = request.query.find("id");
  // The id becomes a path segment of one protocol line.
  if (request.method != "DELETE" || id == request.query.end() ||
      id->second.empty() ||
      id->second.find_first_of(" \r\n/") != std::string::npos) {
    return Error(400, "missing or bad 'id'");
  }
  return Plain(link_->Call("DELETE", "/v1/users/" + id->second, role));
}

Response Api::Status(const std::string& role) {
  const Reply state = link_->Call("GET", "/v1/state", role);
  if (state.status != 200) return Plain(state);
  auto lwm2m = nlohmann::json::object();
  const std::pair<const char*, const char*> fields[] = {
      {"conn_state", "iot.conn.state"},
      {"dm_uri", "iot.dm.uri"},
      {"endpoint", "iot.serial"}};
  for (const auto& [name, key] : fields) {
    const auto value = ValueOf(state.events, std::string("/v1/state/") + key);
    if (!value.is_null()) lwm2m[name] = value;
  }
  const auto uptime = std::chrono::duration_cast<std::chrono::seconds>(
      std::chrono::steady_clock::now() - started_);
  nlohmann::json body = {{"ok", true}, {"lwm2m", lwm2m}};
  for (const char* section : {"vpn", "wifi", "wan", "routing", "services",
                              "cloud", "update", "diag", "lan"}) {
    body[section] = nlohmann::json::object();
  }
  // Same key and field names as the Linux device's /status.
  struct Field {
    const char* key;
    const char* section;
    const char* name;
  };
  const Field status_fields[] = {
      {"wifi.assoc.state", "wifi", "state"},
      {"wifi.assoc.ssid", "wifi", "ssid"},
      {"wifi.signal.rssi", "wifi", "rssi"},
      {"wifi.dhcp.state", "wifi", "dhcp_state"},
      {"wifi.dhcp.ip", "wifi", "dhcp_ip"},
      {"wifi.dhcp.mask", "wifi", "dhcp_mask"},
      {"wifi.dhcp.gateway", "wifi", "dhcp_gateway"},
      {"wifi.dhcp.dns", "wifi", "dhcp_dns"},
      {"net.iface.active", "wan", "active_iface"},
      {"net.state", "routing", "state"},
      {"net.nat.flows", "routing", "nat_flows"},
      {"wifi.ap.clients", "lan", "clients"},
      {"net.routes", "routing", "routes"},
      {"net.ifaces", "routing", "ifaces"},
      {"net.dns", "routing", "dns"},
      {"iot.stats", "diag", "stats"},
      {"net.rules.applied.count", "routing", "rules_applied"},
      {"net.last.apply.unix", "routing", "last_apply_unix"}};
  // services.<a>.<b>.state becomes services["a_b"].state, as on Linux.
  constexpr std::string_view kServicePrefix = "/v1/state/services.";
  constexpr std::string_view kStateSuffix = ".state";
  for (const auto& [path, value] : state.events) {
    if (path.size() <= kServicePrefix.size() + kStateSuffix.size() ||
        path.compare(0, kServicePrefix.size(), kServicePrefix) != 0 ||
        path.compare(path.size() - kStateSuffix.size(), kStateSuffix.size(),
                     kStateSuffix) != 0 ||
        !value.is_object() || !value.contains("value")) {
      continue;
    }
    std::string name =
        path.substr(kServicePrefix.size(),
                    path.size() - kServicePrefix.size() - kStateSuffix.size());
    std::replace(name.begin(), name.end(), '.', '_');
    body["services"][name] = {{"state", value["value"]}};
  }
  for (const auto& field : status_fields) {
    const auto value =
        ValueOf(state.events, std::string("/v1/state/") + field.key);
    if (!value.is_null()) body[field.section][field.name] = value;
  }
  body["device"] = {{"uptime_sec", uptime.count()}};
  return Json(body);
}

Response Api::Key(const std::string& key, const std::string& role,
                  bool changed) {
  const Reply reply = link_->Call("GET", "/v1/state/" + key, role);
  nlohmann::json value;
  if (reply.status == 200 && reply.body.contains("value")) {
    value = reply.body["value"];
  }
  return Json({{"changed", changed}, {"key", key}, {"value", value}});
}

void Api::StartWatch(const std::string& role) {
  if (watching_) return;
  watching_ = link_
                  ->Call("POST", "/v1/watch", role,
                         nlohmann::json::array({"/v1/state"}))
                  .status == 200;
}

// Passes firmware on to the core, which decides and writes it.
Response Api::Update(const Request& request, const std::string& role) {
  if (request.method == "GET") {
    Reply reply = link_->Call("GET", "/v1/update", role);
    if (reply.status != 200) return Plain(reply);
    reply.body["ok"] = true;
    return Json(reply.body);
  }
  if (request.method != "POST") return Error(404, "unknown path");
  if (!request.secure) return Error(403, "firmware upload needs HTTPS");
  const auto value = [&request](const char* key) {
    const auto found = request.query.find(key);
    return found == request.query.end() ? std::string() : found->second;
  };
  const std::size_t offset = std::strtoul(value("offset").c_str(), nullptr, 10);
  const bool last = value("last") == "1";
  const std::size_t total = std::strtoul(value("size").c_str(), nullptr, 10);
  const std::string_view data = request.body;
  Reply reply;
  std::size_t sent = 0;
  do {
    const std::string_view piece = data.substr(sent, kUpdatePiece);
    std::string text(((piece.size() + 2) / 3 * 4) + 1, '\0');
    std::size_t size = 0;
    mbedtls_base64_encode(
        reinterpret_cast<unsigned char*>(text.data()), text.size(), &size,
        reinterpret_cast<const unsigned char*>(piece.data()), piece.size());
    text.resize(size);
    sent += piece.size();
    reply = link_->Call("POST", "/v1/update", role,
                        {{"offset", offset + sent - piece.size()},
                         {"last", last && sent == data.size()},
                         {"data", text},
                         {"size", total},
                         {"upload", value("id")}});
  } while (reply.status == 200 && sent < data.size());
  if (reply.status == 409) {  // The page resumes from where the core is.
    Response response =
        Json({{"ok", false},
              {"err", reply.body.value("error", "upload out of step")},
              {"expected", reply.body.value("expected", 0)}});
    response.status = 409;
    return response;
  }
  if (reply.status != 200) return Plain(reply);
  reply.body["ok"] = true;
  return Json(reply.body);
}

Outcome Api::Handle(const Request& request, TimePoint now) {
  StatAdd("http.requests");
  const std::string& path = request.path;
  const std::string& method = request.method;
  if (path == "/api/v1/auth/login" && method == "POST") {
    return {Login(request, now), {}};
  }
  if (path == "/api/v1/auth/logout" && method == "POST") {
    sessions_.erase(Token(request.cookie));
    return {Json({{"ok", true}}), {}};
  }
  const Session* session = Find(request, now);
  if (session == nullptr) {
    StatAdd("http.unauthorized");
    return {Error(401, "unauthorized"), {}};
  }
  const std::string role = session->role;

  const bool status = path == "/api/v1/status" && method == "GET";
  const bool key_poll = path == "/api/v1/db/get" && method == "GET";
  if (status || key_poll) {
    std::string key;
    if (key_poll) {
      const auto found = request.query.find("key");
      if (found == request.query.end() ||
          found->second.find_first_of(" \r\n/") != std::string::npos) {
        return {Error(400, "missing or bad 'key'"), {}};
      }
      key = found->second;
    }
    const int seconds = PollSeconds(request);
    if (seconds == 0) {
      return {status ? Status(role) : Key(key, role, false), {}};
    }
    StartWatch(role);
    last_poll_ = now;
    return {std::nullopt,
            {key, now + std::chrono::seconds(seconds), link_->state_events()}};
  }

  if (path == "/api/v1/db/get" && method == "POST") {
    return {DbGet(request, role), {}};
  }
  if (path == "/api/v1/db/set" && method == "POST") {
    return {DbSet(request, role), {}};
  }
  if (path == "/api/v1/users") return {Users(request, role), {}};
  if (path == "/api/v1/update") return {Update(request, role), {}};
  if (path == "/api/v1/storage" && method == "GET") {
    Reply reply = link_->Call("GET", "/v1/storage", role);
    if (reply.status != 200) return {Plain(reply), {}};
    reply.body["ok"] = true;
    return {Json(reply.body), {}};
  }
  if (path == "/api/v1/log" && method == "GET") {
    const Reply reply = link_->Call("GET", "/v1/log", role);
    if (reply.status != 200) return {Plain(reply), {}};
    Response response;
    response.type = "text/plain";
    response.body = reply.body["text"].get<std::string>();
    return {response, {}};
  }
  if (method == "POST" && (path == "/api/v1/system/reboot" ||
                           path == "/api/v1/system/factory-reset")) {
    const std::string action = path.substr(path.rfind('/') + 1);
    return {Plain(link_->Call("POST", "/v1/actions/" + action, role)), {}};
  }
  if (path == "/api/v1/wifi/scan" && method == "POST") {
    const Reply reply = link_->Call("POST", "/v1/actions/wifi-scan", role);
    if (reply.status >= 300) return {Plain(reply), {}};
    return {Json({{"ok", true}, {"scan_request", ++scan_requests_}}), {}};
  }
  return {Error(404, "not available on this device"), {}};
}

std::optional<Response> Api::Resume(const Held& held, TimePoint now) {
  last_poll_ = now;
  const bool changed = link_->state_events() != held.seen;
  if (!changed && now < held.deadline) return std::nullopt;
  // The role only gates reading, which every role may do.
  return held.key.empty() ? Status("viewer") : Key(held.key, "viewer", changed);
}

void Api::Tick(TimePoint now) {
  if (watching_ && now - last_poll_ > kWatchIdle) {
    link_->Call("DELETE", "/v1/watch", "viewer");
    watching_ = false;
  }
}

}  // namespace iot::web
