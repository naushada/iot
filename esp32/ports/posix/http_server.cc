#include "http_server.h"

#include <netinet/in.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <limits>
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
// One piece of a firmware upload; other requests keep the smaller limit.
constexpr std::size_t kMaxUpload = std::size_t{32} * 1024;
constexpr std::size_t kMaxConnections = 32;
// More wait in the listen queue until one ends.
constexpr std::size_t kMaxSecure = 8;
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
bool SendAll(int fd, Stream* stream, const char* data, std::size_t size) {
  if (stream != nullptr) return stream->Write(data, size);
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

// A name such as "/main.0630aa65da56f73b.js": the build puts a hash of the
// content in it, so new content has a new name.
bool HashedName(const std::string& name) {
  constexpr std::size_t kHash = 16;
  const auto extension = name.rfind('.');
  if (extension == std::string::npos || extension < kHash + 1) return false;
  const auto start = extension - kHash;
  return name[start - 1] == '.' &&
         name.substr(start, kHash).find_first_not_of("0123456789abcdef") ==
             std::string::npos;
}

}  // namespace

std::string HttpsLocation(const std::string& host, std::uint16_t https_port,
                          const std::string& target) {
  // Drop the port; the colons of a bracketed IPv6 address stay.
  std::string name = host;
  const auto colon = name.rfind(':');
  const auto bracket = name.rfind(']');
  if (colon != std::string::npos &&
      (bracket == std::string::npos || colon > bracket)) {
    name.erase(colon);
  }
  const auto plain = [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '[' ||
           c == ']' || c == ':';
  };
  if (name.empty() || !std::all_of(name.begin(), name.end(), plain) ||
      target.empty() || target[0] != '/' ||
      target.find_first_of("\r\n") != std::string::npos) {
    return {};
  }
  if (https_port != 443) name += ":" + std::to_string(https_port);
  return "https://" + name + target;
}

HttpServer::HttpServer(web::Api* api, std::string www_root)
    : api_(api), www_root_(std::move(www_root)) {}

HttpServer::~HttpServer() {
  std::vector<int> open;
  for (const auto& [fd, connection] : connections_) open.push_back(fd);
  connections_.clear();  // Streams say goodbye while their sockets are open.
  for (const int fd : open) {
    if (fd >= 0) ::close(fd);
  }
  if (listener_ >= 0) ::close(listener_);
  if (secure_listener_ >= 0) ::close(secure_listener_);
}

int HttpServer::Bind(std::uint16_t port) {
  const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) return -1;
  const int on = 1;
  ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  if (::bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof address) != 0 ||
      ::listen(fd, 8) != 0) {
    ::close(fd);
    return -1;
  }
  return fd;
}

bool HttpServer::Listen(std::uint16_t port) {
  listener_ = Bind(port);
  return listener_ >= 0;
}

bool HttpServer::ListenSecure(std::uint16_t port, StreamFactory wrap) {
  wrap_ = std::move(wrap);
  https_port_ = port;
  secure_listener_ = Bind(port);
  return secure_listener_ >= 0;
}

void HttpServer::Accept(int listener, bool secure) {
  sockaddr_in peer{};
  socklen_t size = sizeof peer;
  const int fd = ::accept(listener, reinterpret_cast<sockaddr*>(&peer), &size);
  if (fd < 0) return;
  if (connections_.size() >= kMaxConnections ||
      (filter_ && !filter_(peer.sin_addr.s_addr))) {
    ::close(fd);
    return;
  }
  const timeval limit{5, 0};  // A stuck reader must not stall the server.
  ::setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof limit);
  std::unique_ptr<Stream> stream;
  if (secure) {
    stream = wrap_(fd);
    if (!stream) {
      ::close(fd);
      return;
    }
  }
  connections_[fd] = {std::move(stream), "", std::nullopt, Clock::now()};
}

void HttpServer::Inject(std::unique_ptr<Stream> stream) {
  const int key = next_relayed_;
  next_relayed_ = key == std::numeric_limits<int>::min() ? -1 : key - 1;
  Connection& connection = connections_[key];
  connection = {std::move(stream), "", std::nullopt, Clock::now(), true};
  // The whole request is there: answered now, held, or not a request.
  if (!Serve(key, &connection) || !connection.held) connections_.erase(key);
}

void HttpServer::Send(int fd, const Connection& connection,
                      const web::Response& response) {
  Stream* stream = connection.stream.get();
  std::ifstream file;
  std::size_t length = response.body.size();
  if (!response.file.empty()) {
    file.open(response.file, std::ios::binary | std::ios::ate);
    if (!file.good()) {
      Send(fd, connection, Plain(404, "not found"));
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
    out += "Set-Cookie: " + response.set_cookie;
    out += stream != nullptr ? "; Secure\r\n" : "\r\n";
  }
  if (!response.location.empty()) {
    out += "Location: " + response.location + "\r\n";
  }
  if (!response.encoding.empty()) {
    out += "Content-Encoding: " + response.encoding + "\r\n";
  }
  if (response.immutable) {
    out += "Cache-Control: private, max-age=31536000, immutable\r\n";
  }
  out += "\r\n";
  if (!SendAll(fd, stream, out.data(), out.size())) return;
  if (response.file.empty()) {
    // On its own: joining it to the headers would copy a large reply, which the
    // ESP32 may not have the memory for.
    if (!response.body.empty()) {
      SendAll(fd, stream, response.body.data(), response.body.size());
    }
    return;
  }
  char chunk[2048];  // Small, so a large file never needs much RAM.
  while (file.read(chunk, sizeof chunk) || file.gcount() > 0) {
    const auto part = static_cast<std::size_t>(file.gcount());
    if (!SendAll(fd, stream, chunk, part)) return;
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
  response.immutable = HashedName(name);
  return response;
}

void HttpServer::Redirect(int fd, Connection* connection,
                          const std::string& head, const std::string& method,
                          const std::string& target) const {
  if (method != "GET" || target.rfind("/api/", 0) == 0) {
    Send(fd, *connection, Plain(403, "use https"));
    return;
  }
  web::Response response = Plain(307, "");
  response.location = HttpsLocation(Header(head, "host"), https_port_, target);
  if (response.location.empty()) response = Plain(400, "bad request");
  Send(fd, *connection, response);
}

// Reads what has arrived; false once the connection is finished with.
bool HttpServer::Serve(int fd, Connection* connection) {
  char chunk[4096];
  std::string got;
  if (connection->stream) {
    // Everything, as TLS may hold bytes that poll() no longer sees.
    int count = 0;
    while (got.size() <= kMaxUpload + kMaxHeader &&
           (count = connection->stream->Read(chunk, sizeof chunk)) > 0) {
      got.append(chunk, static_cast<std::size_t>(count));
    }
    if (count < 0 && got.empty()) return false;
    if (got.empty()) return true;
  } else {
    const auto count = ::recv(fd, chunk, sizeof chunk, 0);
    if (count <= 0) return false;
    got.assign(chunk, static_cast<std::size_t>(count));
  }
  if (connection->held) return true;  // Nothing more is expected.
  std::string& input = connection->input;
  input += got;

  const auto end = input.find("\r\n\r\n");
  if (end == std::string::npos) return input.size() <= kMaxHeader;
  const std::string head = input.substr(0, end + 2);
  const auto length = static_cast<std::size_t>(
      std::strtoul(Header(head, "content-length").c_str(), nullptr, 10));
  const bool upload = head.rfind("POST /api/v1/update?", 0) == 0;
  if (length > (upload ? kMaxUpload : kMaxBody)) {
    Send(fd, *connection, Plain(413, "too large"));
    return false;
  }
  if (input.size() < end + 4 + length) return true;

  web::Request request;
  const auto first = head.find(' ');
  const auto second = head.find(' ', first + 1);
  if (first == std::string::npos || second == std::string::npos) return false;
  request.method = head.substr(0, first);
  std::string target = head.substr(first + 1, second - first - 1);
  if (!connection->stream && secure_listener_ >= 0) {
    Redirect(fd, connection, head, request.method, target);
    return false;
  }
  const auto mark = target.find('?');
  if (mark != std::string::npos) {
    ParseQuery(target.substr(mark + 1), &request);
    target.erase(mark);
  }
  request.path = target;
  request.cookie = Header(head, "cookie");
  request.body = input.substr(end + 4, length);
  request.secure = connection->stream != nullptr;

  // Updates have their own way (docs/06); they are too large for the relay.
  if (connection->relayed && request.method != "GET" &&
      request.path == "/api/v1/update") {
    Send(fd, *connection, Plain(403, "not through the relay"));
    return false;
  }

  if (request.path.rfind("/api/", 0) != 0) {
    const web::Response response = request.method == "GET"
                                       ? File(Decode(request.path))
                                       : Plain(405, "GET only");
    served_ = served_ || response.status == 200;
    Send(fd, *connection, response);
    return false;
  }
  // Signing in and saving need little memory, and refusing them loses work.
  const bool small = request.path == "/api/v1/db/set" ||
                     request.path.rfind("/api/v1/auth/", 0) == 0;
  if (!small && busy_ && busy_()) {
    Send(fd, *connection, Plain(503, "low memory, try again"));
    return false;
  }
  auto outcome = api_->Handle(request, Clock::now());
  if (outcome.response) {
    served_ = served_ || outcome.response->status == 200;
    Send(fd, *connection, *outcome.response);
    return false;
  }
  connection->held = outcome.held;
  return true;
}

void HttpServer::Run(int wake_fd, const std::function<bool()>& pump) {
  while (pump()) {
    // A negative descriptor must stay out of the set: lwIP's poll() reports it
    // as invalid and returns at once, which turns the loop into a busy wait.
    std::vector<pollfd> waiters;
    if (listener_ >= 0) waiters.push_back({listener_, POLLIN, 0});
    const auto secure = static_cast<std::size_t>(std::count_if(
        connections_.begin(), connections_.end(), [](const auto& entry) {
          return entry.second.stream != nullptr && !entry.second.relayed;
        }));
    if (secure_listener_ >= 0 && secure < kMaxSecure) {
      waiters.push_back({secure_listener_, POLLIN, 0});
    }
    const std::size_t listeners = waiters.size();
    if (wake_fd >= 0) waiters.push_back({wake_fd, POLLIN, 0});
    const std::size_t first_connection = waiters.size();
    for (const auto& [fd, connection] : connections_) {
      if (!connection.relayed) waiters.push_back({fd, POLLIN, 0});
    }
    ::poll(waiters.data(), waiters.size(), static_cast<int>(interval_.count()));
    for (std::size_t i = 0; i < listeners; ++i) {
      if ((waiters[i].revents & POLLIN) != 0) {
        Accept(waiters[i].fd, waiters[i].fd == secure_listener_);
      }
    }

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
      if (connection.held && busy_ && busy_()) {
        // Waits for memory; told to try again if that outlasts the request.
        if (now >= connection.held->deadline) {
          Send(fd, connection, Plain(503, "low memory, try again"));
          done = true;
        }
      } else if (connection.held) {
        if (const auto response = api_->Resume(*connection.held, now)) {
          Send(fd, connection, *response);
          done = true;
        }
      } else {
        done = now - connection.since > kRequestLimit;
      }
      if (done) finished.push_back(fd);
    }
    for (const int fd : finished) {
      if (connections_.erase(fd) != 0 && fd >= 0) ::close(fd);
    }
    api_->Tick(now);
  }
}

}  // namespace iot::posix_port
