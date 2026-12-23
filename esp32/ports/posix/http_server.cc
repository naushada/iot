#include "http_server.h"

#include <netinet/in.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// lwIP has no SIGPIPE to suppress.
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

namespace iot::posix_port {
namespace {

using Clock = std::chrono::steady_clock;

constexpr std::size_t kMaxHeader = std::size_t{8} * 1024;
constexpr std::size_t kMaxBody = std::size_t{16} * 1024;
constexpr std::size_t kMaxConnections = 32;
constexpr std::chrono::seconds kRequestLimit{10};

std::string Decode(const std::string& text) {
  std::string out;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '%' && i + 2 < text.size()) {
      const std::string hex = text.substr(i + 1, 2);
      char* end = nullptr;
      const auto byte = std::strtoul(hex.c_str(), &end, 16);
      if (end == hex.c_str() + 2) {
        out += static_cast<char>(byte);
        i += 2;
        continue;
      }
    }
    out += text[i] == '+' ? ' ' : text[i];
  }
  return out;
}

void ParseQuery(const std::string& query, web::Request* request) {
  std::size_t start = 0;
  while (start < query.size()) {
    auto end = query.find('&', start);
    if (end == std::string::npos) end = query.size();
    const std::string pair = query.substr(start, end - start);
    const auto equals = pair.find('=');
    if (equals != std::string::npos) {
      request->query[Decode(pair.substr(0, equals))] =
          Decode(pair.substr(equals + 1));
    }
    start = end + 1;
  }
}

// Value of a header, matched without regard to case.
std::string Header(const std::string& head, const std::string& name) {
  std::string lower = head;
  for (char& c : lower) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  }
  auto start = lower.find("\r\n" + name + ":");
  if (start == std::string::npos) return {};
  start += name.size() + 3;
  const auto end = head.find("\r\n", start);
  while (start < end && head[start] == ' ') ++start;
  return head.substr(start, end - start);
}

std::string ContentType(const std::string& path) {
  const std::pair<const char*, const char*> types[] = {
      {".html", "text/html"},    {".js", "text/javascript"},
      {".css", "text/css"},      {".json", "application/json"},
      {".svg", "image/svg+xml"}, {".png", "image/png"},
      {".ico", "image/x-icon"},  {".woff2", "font/woff2"}};
  for (const auto& [suffix, type] : types) {
    const std::string end = suffix;
    if (path.size() >= end.size() &&
        path.compare(path.size() - end.size(), end.size(), end) == 0) {
      return type;
    }
  }
  return "application/octet-stream";
}

// Writes all of the data; false if the peer went away.
bool SendAll(int fd, const char* data, std::size_t size) {
  std::size_t done = 0;
  while (done < size) {
    const auto sent = ::send(fd, data + done, size - done, MSG_NOSIGNAL);
    if (sent <= 0) return false;
    done += static_cast<std::size_t>(sent);
  }
  return true;
}

web::Response Plain(int status, const std::string& text) {
  web::Response response;
  response.status = status;
  response.type = "text/plain";
  response.body = text;
  return response;
}

}  // namespace

HttpServer::HttpServer(web::Api* api, std::string www_root)
    : api_(api), www_root_(std::move(www_root)) {}

HttpServer::~HttpServer() {
  for (const auto& [fd, connection] : connections_) ::close(fd);
  if (listener_ >= 0) ::close(listener_);
}

bool HttpServer::Listen(std::uint16_t port) {
  listener_ = ::socket(AF_INET, SOCK_STREAM, 0);
  if (listener_ < 0) return false;
  const int on = 1;
  ::setsockopt(listener_, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  return ::bind(listener_, reinterpret_cast<sockaddr*>(&address),
                sizeof address) == 0 &&
         ::listen(listener_, 8) == 0;
}

void HttpServer::Accept() {
  sockaddr_in peer{};
  socklen_t size = sizeof peer;
  const int fd = ::accept(listener_, reinterpret_cast<sockaddr*>(&peer), &size);
  if (fd < 0) return;
  if (connections_.size() >= kMaxConnections ||
      (filter_ && !filter_(peer.sin_addr.s_addr))) {
    ::close(fd);
    return;
  }
  const timeval limit{5, 0};  // A stuck reader must not stall the server.
  ::setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof limit);
  connections_[fd] = {"", std::nullopt, Clock::now()};
}

void HttpServer::Send(int fd, const web::Response& response) {
  std::ifstream file;
  std::size_t length = response.body.size();
  if (!response.file.empty()) {
    file.open(response.file, std::ios::binary | std::ios::ate);
    if (!file.good()) {
      Send(fd, Plain(404, "not found"));
      return;
    }
    length = static_cast<std::size_t>(file.tellg());
    file.seekg(0);
  }
  std::string out = "HTTP/1.1 " + std::to_string(response.status) +
                    " -\r\nContent-Type: " + response.type +
                    "\r\nContent-Length: " + std::to_string(length) +
                    "\r\nConnection: close\r\n"
                    "X-Content-Type-Options: nosniff\r\n"
                    "X-Frame-Options: SAMEORIGIN\r\n";
  if (!response.set_cookie.empty()) {
    out += "Set-Cookie: " + response.set_cookie + "\r\n";
  }
  if (!response.encoding.empty()) {
    out += "Content-Encoding: " + response.encoding + "\r\n";
  }
  out += "\r\n";
  if (response.file.empty()) out += response.body;
  if (!SendAll(fd, out.data(), out.size()) || response.file.empty()) return;
  char chunk[2048];  // Small, so a large file never needs much RAM.
  while (file.read(chunk, sizeof chunk) || file.gcount() > 0) {
    if (!SendAll(fd, chunk, static_cast<std::size_t>(file.gcount()))) return;
  }
}

web::Response HttpServer::File(const std::string& path) const {
  if (path.find("..") != std::string::npos) return Plain(404, "not found");
  // A file is sent as it is, or from a gzip copy next to it (the ESP32 flash
  // holds only the compressed UI).
  const auto find = [this](const std::string& name, web::Response* out) {
    if (std::ifstream(www_root_ + name, std::ios::binary).good()) {
      out->file = www_root_ + name;
      return true;
    }
    if (std::ifstream(www_root_ + name + ".gz", std::ios::binary).good()) {
      out->file = www_root_ + name + ".gz";
      out->encoding = "gzip";
      return true;
    }
    return false;
  };
  web::Response response;
  std::string name = path;
  if (path == "/" || !find(name, &response)) {  // The SPA routes its own paths.
    name = "/index.html";
    if (!find(name, &response)) return Plain(404, "no UI installed");
  }
  response.type = ContentType(name);
  return response;
}

// Reads what has arrived; false once the connection is finished with.
bool HttpServer::Serve(int fd, Connection* connection) {
  char chunk[4096];
  const auto got = ::recv(fd, chunk, sizeof chunk, 0);
  if (got <= 0) return false;
  if (connection->held) return true;  // Nothing more is expected.
  std::string& input = connection->input;
  input.append(chunk, static_cast<std::size_t>(got));

  const auto end = input.find("\r\n\r\n");
  if (end == std::string::npos) return input.size() <= kMaxHeader;
  const std::string head = input.substr(0, end + 2);
  const auto length = static_cast<std::size_t>(
      std::strtoul(Header(head, "content-length").c_str(), nullptr, 10));
  if (length > kMaxBody) {
    Send(fd, Plain(413, "too large"));
    return false;
  }
  if (input.size() < end + 4 + length) return true;

  web::Request request;
  const auto first = head.find(' ');
  const auto second = head.find(' ', first + 1);
  if (first == std::string::npos || second == std::string::npos) return false;
  request.method = head.substr(0, first);
  std::string target = head.substr(first + 1, second - first - 1);
  const auto mark = target.find('?');
  if (mark != std::string::npos) {
    ParseQuery(target.substr(mark + 1), &request);
    target.erase(mark);
  }
  request.path = target;
  request.cookie = Header(head, "cookie");
  request.body = input.substr(end + 4, length);

  if (request.path.rfind("/api/", 0) != 0) {
    Send(fd, request.method == "GET" ? File(Decode(request.path))
                                     : Plain(405, "GET only"));
    return false;
  }
  auto outcome = api_->Handle(request, Clock::now());
  if (outcome.response) {
    Send(fd, *outcome.response);
    return false;
  }
  connection->held = outcome.held;
  return true;
}

void HttpServer::Run(int wake_fd, const std::function<bool()>& pump) {
  while (pump()) {
    // A negative descriptor must stay out of the set: lwIP's poll() reports it
    // as invalid and returns at once, which turns the loop into a busy wait.
    std::vector<pollfd> waiters = {{listener_, POLLIN, 0}};
    if (wake_fd >= 0) waiters.push_back({wake_fd, POLLIN, 0});
    const std::size_t first_connection = waiters.size();
    for (const auto& [fd, connection] : connections_) {
      waiters.push_back({fd, POLLIN, 0});
    }
    ::poll(waiters.data(), waiters.size(), 200);
    if ((waiters[0].revents & POLLIN) != 0) Accept();

    std::vector<int> finished;
    const auto now = Clock::now();
    for (std::size_t i = first_connection; i < waiters.size(); ++i) {
      Connection& connection = connections_[waiters[i].fd];
      if (waiters[i].revents != 0 && !Serve(waiters[i].fd, &connection)) {
        finished.push_back(waiters[i].fd);
      }
    }
    for (auto& [fd, connection] : connections_) {
      bool done = false;
      if (connection.held) {
        if (const auto response = api_->Resume(*connection.held, now)) {
          Send(fd, *response);
          done = true;
        }
      } else {
        done = now - connection.since > kRequestLimit;
      }
      if (done) finished.push_back(fd);
    }
    for (const int fd : finished) {
      if (connections_.erase(fd) != 0) ::close(fd);
    }
    api_->Tick(now);
  }
}

}  // namespace iot::posix_port
