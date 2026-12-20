#include "core_link.h"

#include <chrono>
#include <optional>
#include <string>
#include <utility>

namespace iot::web {
namespace {

constexpr std::chrono::seconds kReplyLimit{5};

}  // namespace

CoreLink::CoreLink(Writer writer, LineReader reader)
    : writer_(std::move(writer)), reader_(std::move(reader)) {}

Reply CoreLink::Call(const std::string& method, const std::string& path,
                     const std::string& role, const nlohmann::json& body) {
  next_id_ = next_id_ % 65535 + 1;
  const std::string id = std::to_string(next_id_);
  std::string text = id + " " + method + " " + path + " " + role;
  if (!body.is_null()) {
    text += " " +
            body.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
  }
  writer_(text);

  Reply reply;
  const auto deadline = std::chrono::steady_clock::now() + kReplyLimit;
  while (std::chrono::steady_clock::now() < deadline) {
    const auto incoming = reader_(std::chrono::milliseconds(100));
    if (!incoming) continue;
    const auto whole = joiner_.Feed(*incoming);
    if (!whole) continue;
    std::string rest = *whole;
    if (line::TakeWord(&rest) != id) {
      Take(*whole, &reply);
      continue;
    }
    const std::string status = line::TakeWord(&rest);
    reply.status = std::atoi(status.c_str());
    if (!rest.empty()) {
      reply.body = nlohmann::json::parse(rest, nullptr, false);
    }
    return reply;
  }
  reply.status = 500;
  reply.body = {{"error", "core does not answer"}};
  return reply;
}

void CoreLink::Receive(const std::string& text) {
  if (const auto whole = joiner_.Feed(text)) Take(*whole, nullptr);
}

void CoreLink::Take(const std::string& text, Reply* reply) {
  std::string rest = text;
  if (line::TakeWord(&rest) != "*" || line::TakeWord(&rest) != "EVENT") return;
  const std::string path = line::TakeWord(&rest);
  if (path.rfind("/v1/state/", 0) == 0) ++state_events_;
  if (reply != nullptr) {
    reply->events[path] = nlohmann::json::parse(rest, nullptr, false);
  }
}

}  // namespace iot::web
