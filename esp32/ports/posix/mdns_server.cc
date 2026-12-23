#include "mdns_server.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstddef>
#include <cstdio>
#include <span>  // NOLINT(build/include_order): cpplint predates <span>.
#include <string>
#include <vector>

#include "log.h"
#include "ui_access.h"

namespace iot::posix_port {
namespace {

constexpr std::uint16_t kPort = 5353;
constexpr char kGroup[] = "224.0.0.251";
constexpr std::chrono::seconds kRetry{5};
constexpr std::chrono::seconds kAnnounceGap{1};
constexpr int kAnnouncements = 2;
// A log line is copied several times on its way to the UI, so it is kept short.
constexpr std::size_t kMaxNote = 200;
constexpr int kPerPoll = 8;  // A busy network must not hold up the web server.

sockaddr_in Endpoint(std::uint32_t address, std::uint16_t port) {
  sockaddr_in out{};
  out.sin_family = AF_INET;
  out.sin_addr.s_addr = address;
  out.sin_port = htons(port);
  return out;
}

std::string Dotted(std::uint32_t address) {
  char text[INET_ADDRSTRLEN] = {};
  in_addr in{};
  in.s_addr = address;
  ::inet_ntop(AF_INET, &in, text, sizeof text);
  return text;
}

}  // namespace

void MdnsServer::Note(const std::string& line) {
  if (line == last_note_) return;
  last_note_ = line;
  Log(line.size() <= kMaxNote ? line : line.substr(0, kMaxNote) + "...");
}

MdnsServer::~MdnsServer() {
  Announce(true);
  Close();
}

bool MdnsServer::Open() {
  fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
  if (fd_ < 0) return false;
  const int on = 1;
  // Not SO_REUSEPORT: lwIP defines it and then fails the call.
  ::setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
  const sockaddr_in any = Endpoint(htonl(INADDR_ANY), kPort);
  if (::bind(fd_, reinterpret_cast<const sockaddr*>(&any), sizeof any) != 0) {
    Close();
    return false;
  }
  for (const auto& interface : interfaces_) {
    ip_mreq member{};
    member.imr_multiaddr.s_addr = ::inet_addr(kGroup);
    member.imr_interface.s_addr = interface.address;
    if (::setsockopt(fd_, IPPROTO_IP, IP_ADD_MEMBERSHIP, &member,
                     sizeof member) != 0) {
      Close();
      return false;
    }
  }
  const unsigned char ttl = 255;  // The convention for mDNS.
  ::setsockopt(fd_, IPPROTO_IP, IP_MULTICAST_TTL, &ttl, sizeof ttl);
  ::fcntl(fd_, F_SETFL, ::fcntl(fd_, F_GETFL, 0) | O_NONBLOCK);
  return true;
}

void MdnsServer::Close() {
  if (fd_ >= 0) ::close(fd_);
  fd_ = -1;
}

void MdnsServer::Multicast(const Interface& interface,
                           const std::vector<std::uint8_t>& packet) const {
  in_addr out{};
  out.s_addr = interface.address;
  ::setsockopt(fd_, IPPROTO_IP, IP_MULTICAST_IF, &out, sizeof out);
  const sockaddr_in group = Endpoint(::inet_addr(kGroup), kPort);
  static_cast<void>(::sendto(fd_, packet.data(), packet.size(), 0,
                             reinterpret_cast<const sockaddr*>(&group),
                             sizeof group));
}

void MdnsServer::Announce(bool goodbye) {
  if (fd_ < 0) return;
  for (const auto& interface : interfaces_) {
    std::string sent;
    Multicast(interface, mdns::Announcement(identity_, ntohl(interface.address),
                                            goodbye, &sent));
    Note("mdns: " + std::string(goodbye ? "goodbye" : "announce") + " on " +
         Dotted(interface.address) + ": " + sent);
  }
}

void MdnsServer::Update(const std::vector<Interface>& interfaces,
                        const mdns::Identity& identity,
                        std::chrono::steady_clock::time_point now) {
  const bool changed = !(interfaces == interfaces_) || !(identity == identity_);
  if (!changed && (fd_ >= 0 || now < retry_at_)) return;
  if (changed) Announce(true);
  Close();  // Memberships follow the interfaces.
  interfaces_ = interfaces;
  identity_ = identity;
  if (interfaces_.empty() || identity_.host.empty()) return;
  if (!Open()) {
    retry_at_ = now + kRetry;
    return;
  }
  announces_left_ = kAnnouncements;
  next_announce_ = now;
}

void MdnsServer::Poll(std::chrono::steady_clock::time_point now) {
  if (fd_ < 0) return;
  if (announces_left_ > 0 && now >= next_announce_) {
    Announce(false);
    --announces_left_;
    next_announce_ = now + kAnnounceGap;
  }
  std::uint8_t data[mdns::kMaxPacket];
  for (int i = 0; i < kPerPoll; ++i) {
    sockaddr_in peer{};
    socklen_t size = sizeof peer;
    const auto got = ::recvfrom(fd_, data, sizeof data, 0,
                                reinterpret_cast<sockaddr*>(&peer), &size);
    if (got <= 0) return;
    const std::span<const std::uint8_t> packet(data,
                                               static_cast<std::size_t>(got));
    const std::string asked = mdns::Questions(packet);
    const std::string from = Dotted(peer.sin_addr.s_addr);
    bool near = false;
    bool answered = false;
    // The interface is the one whose network the asker is on; others, such as
    // the home network while the UI is closed to it, get no answer.
    for (const auto& interface : interfaces_) {
      if (!SameNetwork(peer.sin_addr.s_addr, interface.address,
                       interface.mask)) {
        continue;
      }
      near = true;
      const bool legacy = ntohs(peer.sin_port) != kPort;
      std::string sent;
      const auto reply = mdns::Answer(identity_, ntohl(interface.address),
                                      packet, legacy, &sent);
      if (reply.empty()) break;
      if (legacy) {
        static_cast<void>(::sendto(fd_, reply.data(), reply.size(), 0,
                                   reinterpret_cast<const sockaddr*>(&peer),
                                   sizeof peer));
      } else {
        Multicast(interface, reply);
      }
      Note("mdns: " + from + " asked " + asked + "; sent " +
           (legacy ? "to it: " : "to all: ") + sent);
      answered = true;
      break;
    }
    // Console only: a busy network would push everything else out of the log.
    if (!answered && !asked.empty()) {
      static_cast<void>(std::fprintf(
          stderr, "mdns: %s asked %s; %s\n", from.c_str(), asked.c_str(),
          near ? "nothing of ours" : "not from a network we serve"));
    }
  }
}

}  // namespace iot::posix_port
