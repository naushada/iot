#include "relay/wanted.h"

#include <openssl/crypto.h>
#include <openssl/rand.h>

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "nlohmann/json.hpp"

namespace iot::relay {
namespace {

// Compares without telling the caller, by its timing, how much matched.
bool SameToken(const std::string& a, const std::string& b) {
  return a.size() == b.size() &&
         CRYPTO_memcmp(a.data(), b.data(), a.size()) == 0;
}

std::int64_t UnixSeconds(Clock::time_point time) {
  return std::chrono::duration_cast<std::chrono::seconds>(
             time.time_since_epoch())
      .count();
}

}  // namespace

std::string RandomToken() {
  std::array<unsigned char, 32> bytes{};
  if (RAND_bytes(bytes.data(), static_cast<int>(bytes.size())) != 1) return {};
  constexpr const char* kDigits = "0123456789abcdef";
  std::string out;
  for (const unsigned char byte : bytes) {
    out += kDigits[byte >> 4];
    out += kDigits[byte & 0x0F];
  }
  return out;
}

std::vector<Entry> ParseWanted(const std::string& json, Clock::time_point now) {
  std::vector<Entry> out;
  const auto rows = nlohmann::json::parse(json, nullptr, false);
  if (!rows.is_array()) return out;
  for (const auto& row : rows) {
    if (!row.is_object()) continue;
    const auto endpoint = row.find("endpoint");
    const auto token = row.find("token");
    const auto expires = row.find("expires");
    if (endpoint == row.end() || !endpoint->is_string() || token == row.end() ||
        !token->is_string() || expires == row.end() ||
        !expires->is_number_integer()) {
      continue;
    }
    Entry entry{
        endpoint->get<std::string>(), token->get<std::string>(),
        Clock::time_point(std::chrono::seconds(expires->get<std::int64_t>()))};
    if (entry.endpoint.empty() || entry.token.empty() || entry.expires <= now) {
      continue;
    }
    out.push_back(std::move(entry));
  }
  return out;
}

Wanted::Wanted(TokenSource tokens) : tokens_(std::move(tokens)) {}

void Wanted::Load(const std::string& json, Clock::time_point now) {
  entries_.clear();
  for (auto& entry : ParseWanted(json, now)) {
    const std::string endpoint = entry.endpoint;
    entries_[endpoint] = std::move(entry);
  }
}

bool Wanted::Request(const std::string& endpoint, Clock::time_point now) {
  if (endpoint.empty()) return false;
  Expire(now);
  const auto found = entries_.find(endpoint);
  if (found != entries_.end()) {
    found->second.expires = now + kWaitLimit;
    return true;
  }
  std::string token = tokens_();
  if (token.empty()) return false;
  entries_[endpoint] = Entry{endpoint, std::move(token), now + kWaitLimit};
  return true;
}

bool Wanted::Cancel(const std::string& endpoint) {
  return entries_.erase(endpoint) != 0;
}

bool Wanted::Redeem(const std::string& endpoint, const std::string& token,
                    Clock::time_point now) {
  const auto found = entries_.find(endpoint);
  if (found == entries_.end() || found->second.expires <= now ||
      !SameToken(found->second.token, token)) {
    return false;
  }
  entries_.erase(found);
  return true;
}

bool Wanted::Expire(Clock::time_point now) {
  bool changed = false;
  for (auto it = entries_.begin(); it != entries_.end();) {
    if (it->second.expires <= now) {
      it = entries_.erase(it);
      changed = true;
    } else {
      ++it;
    }
  }
  return changed;
}

std::optional<Entry> Wanted::Find(const std::string& endpoint) const {
  const auto found = entries_.find(endpoint);
  if (found == entries_.end()) return std::nullopt;
  return found->second;
}

std::string Wanted::ToJson() const {
  auto rows = nlohmann::json::array();
  for (const auto& [endpoint, entry] : entries_) {
    rows.push_back({{"endpoint", endpoint},
                    {"token", entry.token},
                    {"expires", UnixSeconds(entry.expires)}});
  }
  return rows.dump();
}

}  // namespace iot::relay
