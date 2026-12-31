#include "device_origin.h"

#include <openssl/evp.h>
#include <openssl/rand.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <utility>

namespace http_server::origin {
namespace {

std::string Lower(std::string text) {
  for (char& c : text) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return text;
}

std::string Hex(const unsigned char* bytes, std::size_t size) {
  static constexpr char kDigits[] = "0123456789abcdef";
  std::string out;
  for (std::size_t i = 0; i < size; ++i) {
    out += kDigits[bytes[i] >> 4];
    out += kDigits[bytes[i] & 0x0f];
  }
  return out;
}

// Empty if there is no randomness, which no lookup accepts.
std::string Token() {
  std::array<unsigned char, 32> bytes{};
  if (RAND_bytes(bytes.data(), static_cast<int>(bytes.size())) != 1) return {};
  return Hex(bytes.data(), bytes.size());
}

// The authority without a default port or final dot.
std::string Authority(const std::string& value) {
  const std::string port = HostPort(value);
  const std::string name = HostName(value);
  return port == ":80" || port == ":443" ? name : name + port;
}

}  // namespace

std::string HostPort(const std::string& host) {
  const auto colon = host.rfind(':');
  // A colon inside brackets belongs to an IPv6 address.
  if (colon == std::string::npos ||
      host.find(']', colon) != std::string::npos) {
    return {};
  }
  return host.substr(colon);
}

std::string HostName(const std::string& host) {
  std::string name = Lower(host.substr(0, host.size() - HostPort(host).size()));
  while (!name.empty() && name.back() == '.') name.pop_back();
  return name;
}

bool IsDeviceHost(const std::string& host, const std::string& domain) {
  if (domain.empty()) return false;
  const std::string name = HostName(host);
  const std::string suffix = "." + domain;
  return name.size() > suffix.size() &&
         name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0;
}

std::string HostLabel(const std::string& host, const std::string& domain) {
  const std::string name = HostName(host);
  return name.substr(0, name.size() - domain.size() - 1);
}

std::string Label(const std::string& endpoint) {
  static constexpr std::size_t kMaxLabel = 63;
  static constexpr std::size_t kHashBytes = 8;
  std::string name;
  for (const char c : Lower(endpoint)) {
    const bool kept = std::isalnum(static_cast<unsigned char>(c));
    if (kept) {
      name += c;
    } else if (!name.empty() && name.back() != '-') {
      name += '-';
    }
  }
  while (!name.empty() && name.back() == '-') name.pop_back();

  const std::string prefix = "iot-";
  if (name == endpoint && !name.empty() &&
      name.find("--") == std::string::npos &&
      prefix.size() + name.size() <= kMaxLabel) {
    return prefix + name;
  }
  std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
  unsigned int size = 0;
  EVP_Digest(endpoint.data(), endpoint.size(), digest.data(), &size,
             EVP_sha256(), nullptr);
  const std::string suffix = "--" + Hex(digest.data(), kHashBytes);
  name.resize(
      std::min(name.size(), kMaxLabel - prefix.size() - suffix.size()));
  while (!name.empty() && name.back() == '-') name.pop_back();
  return prefix + name + suffix;
}

bool ForeignOrigin(const std::map<std::string, std::string>& headers) {
  const auto origin = headers.find("origin");
  if (origin == headers.end()) return false;
  const auto host = headers.find("host");
  const auto scheme = origin->second.find("://");
  // "null", from a sandboxed frame among others, is nobody's origin.
  if (host == headers.end() || scheme == std::string::npos) return true;
  return Authority(origin->second.substr(scheme + 3)) !=
         Authority(host->second);
}

std::string Handoff::Mint(Grant grant, const std::string& path,
                          TimePoint now) {
  // A path only: "//host" and control characters would leave the device host.
  bool local = !path.empty() && path[0] == '/' && path.rfind("//", 0) != 0;
  for (const char c : path) {
    if (std::iscntrl(static_cast<unsigned char>(c)) || c == '\\') local = false;
  }
  const std::string code = Token();
  const std::lock_guard<std::mutex> lock(mutex_);
  Sweep(now);
  if (!code.empty()) {
    codes_[code] = {std::move(grant), local ? path : "/", now + kCodeLife};
  }
  return code;
}

std::optional<Handoff::Opened> Handoff::Redeem(const std::string& code,
                                               const std::string& label,
                                               TimePoint now) {
  const std::lock_guard<std::mutex> lock(mutex_);
  Sweep(now);
  const auto found = codes_.find(code);
  if (found == codes_.end()) return std::nullopt;
  Entry entry = std::move(found->second);
  codes_.erase(found);
  if (entry.grant.label != label) return std::nullopt;
  Opened opened{Token(), entry.path};
  if (opened.token.empty()) return std::nullopt;
  entry.expires = now + kSessionLife;
  sessions_[opened.token] = std::move(entry);
  return opened;
}

std::optional<Grant> Handoff::Find(const std::string& token,
                                   const std::string& label, TimePoint now) {
  const std::lock_guard<std::mutex> lock(mutex_);
  Sweep(now);
  const auto found = sessions_.find(token);
  if (found == sessions_.end() || found->second.grant.label != label) {
    return std::nullopt;
  }
  return found->second.grant;
}

void Handoff::Sweep(TimePoint now) {
  for (auto* entries : {&codes_, &sessions_}) {
    for (auto it = entries->begin(); it != entries->end();) {
      it = it->second.expires <= now ? entries->erase(it) : std::next(it);
    }
  }
}

}  // namespace http_server::origin
