#include "server.h"

#include <ace/Event_Handler.h>
#include <ace/INET_Addr.h>
#include <ace/Log_Msg.h>
#include <ace/OS_NS_strings.h>
#include <ace/SOCK_Acceptor.h>
#include <ace/SOCK_Stream.h>

#include <array>
#include <cerrno>
#include <chrono>
#include <string>
#include <utility>
#include <vector>

#include "relay/frame.h"
#include "relay/http.h"
#include "relay/websocket.h"

namespace iot::relay {
namespace {

constexpr std::size_t kMaxConnections = 256;
// Unsent bytes a slow peer may have queued.
constexpr std::size_t kMaxQueued = std::size_t{4} * 1024 * 1024;
// To send a request, from the moment of connecting.
constexpr std::chrono::seconds kRequestLimit{10};
constexpr std::chrono::seconds kPingEvery{30};
constexpr std::chrono::seconds kSilenceLimit{90};

}  // namespace

/// One accepted socket: a proxy request, or a board that upgrades to a
/// WebSocket.
class Connection final : public ACE_Event_Handler {
 public:
  Connection(Server* server, std::uint64_t id, int handle, bool board)
      : ACE_Event_Handler(server->reactor_),
        server_(server),
        id_(id),
        board_(board),
        decoder_(kMaxResponse + kIdSize),
        opened_(std::chrono::steady_clock::now()),
        heard_(opened_),
        pinged_(opened_) {
    stream_.set_handle(handle);
  }

  ~Connection() override {
    reactor()->remove_handler(this, ACE_Event_Handler::ALL_EVENTS_MASK |
                                        ACE_Event_Handler::DONT_CALL);
    stream_.close();
  }

  ACE_HANDLE get_handle() const override { return stream_.get_handle(); }
  const std::string& endpoint() const { return endpoint_; }
  bool board() const { return board_; }
  bool upgraded() const { return upgraded_; }
  bool retired() const { return retired_; }
  void Retired() { retired_ = true; }

  int handle_input(ACE_HANDLE) override {
    std::array<char, 16 * 1024> buffer{};
    const auto got = stream_.recv(buffer.data(), buffer.size());
    if (got < 0 && (errno == EWOULDBLOCK || errno == EINTR)) return 0;
    if (got <= 0) {
      Fail();
      return 0;
    }
    if (retired_ || closing_) return 0;
    heard_ = std::chrono::steady_clock::now();
    const std::string bytes(buffer.data(), static_cast<std::size_t>(got));
    if (upgraded_) {
      Messages(bytes);
    } else {
      HttpRequest(bytes);
    }
    return 0;
  }

  int handle_output(ACE_HANDLE) override {
    Flush();
    return 0;
  }

  // Sends now what the socket takes, and the rest when it can take more.
  void Write(const std::string& bytes) {
    if (retired_) return;
    output_ += bytes;
    if (output_.size() > kMaxQueued) {
      Fail();
      return;
    }
    Flush();
  }

  void CloseAfterWrite() {
    closing_ = true;
    if (output_.empty()) server_->Retire(id_);
  }

  void Tick(std::chrono::steady_clock::time_point now) {
    if (!upgraded_) {
      // A proxy connection then waits for its answer, which the hub bounds.
      if (!requested_ && now - opened_ >= kRequestLimit) Fail();
      if (closing_ && now - heard_ >= kSilenceLimit) Fail();
      return;
    }
    if (now - heard_ >= kSilenceLimit) {
      Fail();
    } else if (now - pinged_ >= kPingEvery) {
      pinged_ = now;
      Write(ws::Encode(ws::Opcode::kPing, ""));
    }
  }

 private:
  void Flush() {
    while (!output_.empty()) {
      const auto sent = stream_.send(output_.data(), output_.size());
      if (sent < 0 && errno != EWOULDBLOCK && errno != EINTR) {
        Fail();
        return;
      }
      if (sent <= 0) break;
      output_.erase(0, static_cast<std::size_t>(sent));
    }
    if (!output_.empty()) {
      reactor()->register_handler(this, ACE_Event_Handler::WRITE_MASK);
      return;
    }
    reactor()->remove_handler(
        this, ACE_Event_Handler::WRITE_MASK | ACE_Event_Handler::DONT_CALL);
    if (closing_) server_->Retire(id_);
  }

  // The peer is gone or misbehaved. Only marked here, since this can happen
  // inside a call from the hub; Reap() tells the hub.
  void Fail() { server_->Retire(id_); }

  void HttpRequest(const std::string& bytes) {
    if (requested_) return;  // One request per connection.
    input_ += bytes;
    Request request;
    std::size_t used = 0;
    const auto result =
        ParseRequest(input_, board_ ? 0 : kMaxRequest, &request, &used);
    if (result == Parse::kMore) return;
    requested_ = true;
    if (result == Parse::kBad) {
      Write(Reply("400 Bad Request", "bad request"));
      CloseAfterWrite();
      return;
    }
    if (board_) {
      const std::string rest = input_.substr(used);
      Upgrade(request);
      if (upgraded_ && !rest.empty()) Messages(rest);
    } else {
      server_->hub_.Browser(id_, request, Server::Time());
    }
    input_.clear();
  }

  void Upgrade(const Request& request) {
    const std::string key = request.Header("sec-websocket-key");
    const std::string authorization = request.Header("authorization");
    const std::string endpoint = request.Header("x-relay-endpoint");
    const std::string scheme = "Bearer ";
    if (request.method != "GET" || request.target != "/relay/v1" ||
        ACE_OS::strcasecmp(request.Header("upgrade").c_str(), "websocket") !=
            0 ||
        request.Header("sec-websocket-version") != "13" || key.empty()) {
      Write(Reply("400 Bad Request", "not a relay upgrade"));
      CloseAfterWrite();
      return;
    }
    // One answer for every refusal, so it tells a guesser nothing.
    if (authorization.rfind(scheme, 0) != 0 ||
        !server_->hub_.BoardConnect(
            endpoint, authorization.substr(scheme.size()), Server::Time())) {
      ACE_DEBUG((LM_INFO, ACE_TEXT("%D relayd: refused a board connection\n")));
      Write(Reply("401 Unauthorized", "refused"));
      CloseAfterWrite();
      return;
    }
    upgraded_ = true;
    endpoint_ = endpoint;
    server_->boards_[endpoint_] = id_;
    ACE_DEBUG(
        (LM_INFO, ACE_TEXT("%D relayd: %C connected\n"), endpoint_.c_str()));
    Write(
        "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
        "Connection: Upgrade\r\nSec-WebSocket-Accept: " +
        ws::AcceptKey(key) + "\r\n\r\n");
  }

  void Messages(const std::string& bytes) {
    decoder_.Feed(bytes);
    while (!retired_) {
      const auto message = decoder_.Next();
      if (!message) break;
      if (message->opcode == ws::Opcode::kPing) {
        Write(ws::Encode(ws::Opcode::kPong, message->payload));
      } else if (message->opcode == ws::Opcode::kClose ||
                 message->opcode == ws::Opcode::kText ||
                 (message->opcode == ws::Opcode::kBinary &&
                  !server_->hub_.BoardMessage(endpoint_, message->payload))) {
        Fail();
      }
    }
    if (decoder_.failed()) {
      Fail();
    } else if (!retired_ && decoder_.receiving()) {
      server_->hub_.BoardReceiving(endpoint_, Server::Time());
    }
  }

  Server* server_;
  std::uint64_t id_;
  bool board_;
  ACE_SOCK_Stream stream_;
  std::string input_;
  std::string output_;
  ws::Decoder decoder_;
  std::string endpoint_;
  bool requested_{false};
  bool upgraded_{false};
  bool closing_{false};
  bool retired_{false};
  std::chrono::steady_clock::time_point opened_;
  std::chrono::steady_clock::time_point heard_;
  std::chrono::steady_clock::time_point pinged_;
};

/// A listening socket.
class Server::Listener final : public ACE_Event_Handler {
 public:
  Listener(Server* server, bool board)
      : ACE_Event_Handler(server->reactor_), server_(server), board_(board) {}

  ~Listener() override {
    reactor()->remove_handler(
        this, ACE_Event_Handler::ACCEPT_MASK | ACE_Event_Handler::DONT_CALL);
    acceptor_.close();
  }

  bool Open(const ACE_INET_Addr& address) {
    return acceptor_.open(address, 1) == 0 &&
           reactor()->register_handler(this, ACE_Event_Handler::ACCEPT_MASK) ==
               0;
  }

  ACE_HANDLE get_handle() const override { return acceptor_.get_handle(); }

  int handle_input(ACE_HANDLE) override {
    ACE_SOCK_Stream stream;
    if (acceptor_.accept(stream) != 0) return 0;
    // Counted per listener: strangers must not use up the proxy's share.
    std::size_t open = 0;
    for (const auto& [id, connection] : server_->connections_) {
      if (connection->board() == board_) ++open;
    }
    if (open >= kMaxConnections) {
      stream.close();
      return 0;
    }
    stream.enable(ACE_NONBLOCK);
    server_->Add(stream.get_handle(), board_);
    return 0;
  }

 private:
  Server* server_;
  bool board_;
  ACE_SOCK_Acceptor acceptor_;
};

Server::Server(ACE_Reactor* reactor, Publisher publish)
    : reactor_(reactor), publish_(std::move(publish)), hub_(this) {}

Server::~Server() = default;

bool Server::Listen(const ServerConfig& config) {
  board_listener_ = std::make_unique<Listener>(this, true);
  proxy_listener_ = std::make_unique<Listener>(this, false);
  return board_listener_->Open(ACE_INET_Addr(config.board_port)) &&
         proxy_listener_->Open(ACE_INET_Addr(config.proxy_port, "127.0.0.1"));
}

Now Server::Time() { return {Clock::now(), std::chrono::steady_clock::now()}; }

void Server::Load(const std::string& wanted_json) {
  hub_.Load(wanted_json, Time());
}

void Server::Add(int handle, bool board) {
  const std::uint64_t id = ++next_id_;
  auto connection = std::make_unique<Connection>(this, id, handle, board);
  if (reactor_->register_handler(connection.get(),
                                 ACE_Event_Handler::READ_MASK) != 0) {
    return;
  }
  connections_[id] = std::move(connection);
}

void Server::Retire(std::uint64_t id) {
  const auto found = connections_.find(id);
  if (found == connections_.end() || found->second->retired()) return;
  found->second->Retired();
  reactor_->remove_handler(
      found->second.get(),
      ACE_Event_Handler::ALL_EVENTS_MASK | ACE_Event_Handler::DONT_CALL);
  reactor_->notify();  // Wake the loop so Tick() reaps it soon.
}

void Server::Reap() {
  // Telling the hub may retire more connections, so repeat until none is left.
  for (bool again = true; again;) {
    again = false;
    for (auto it = connections_.begin(); it != connections_.end(); ++it) {
      if (!it->second->retired()) continue;
      const std::uint64_t id = it->first;
      const auto connection = std::move(it->second);
      connections_.erase(it);
      if (!connection->board()) {
        hub_.BrowserGone(id);
      } else if (connection->upgraded()) {
        const auto found = boards_.find(connection->endpoint());
        // Not if a newer connection of the same board has replaced it.
        if (found != boards_.end() && found->second == id) {
          boards_.erase(found);
          hub_.BoardClosed(connection->endpoint());
        }
      }
      again = true;
      break;
    }
  }
}

void Server::Tick() {
  const auto now = std::chrono::steady_clock::now();
  hub_.Tick(Time());
  // By id: a timer may retire a connection, which only marks it.
  for (auto& [id, connection] : connections_) {
    if (!connection->retired()) connection->Tick(now);
  }
  Reap();
}

void Server::Answer(std::uint64_t browser, const std::string& response) {
  const auto found = connections_.find(browser);
  if (found == connections_.end()) return;
  found->second->Write(response);
  found->second->CloseAfterWrite();
}

void Server::ToBoard(const std::string& endpoint, const std::string& message) {
  const auto board = boards_.find(endpoint);
  if (board == boards_.end()) return;
  const auto found = connections_.find(board->second);
  if (found != connections_.end()) {
    found->second->Write(ws::Encode(ws::Opcode::kBinary, message));
  }
}

void Server::CloseBoard(const std::string& endpoint) {
  const auto board = boards_.find(endpoint);
  if (board == boards_.end()) return;
  const auto found = connections_.find(board->second);
  // Forgotten first, so its end is not reported back to the hub.
  boards_.erase(board);
  if (found != connections_.end()) {
    found->second->Write(ws::Encode(ws::Opcode::kClose, ""));
    found->second->CloseAfterWrite();
  }
}

void Server::Store(const std::string& wanted_json) { publish_(wanted_json); }

}  // namespace iot::relay
