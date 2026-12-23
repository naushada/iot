#include "mdns_server.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstddef>
#include <vector>

#include "ui_access.h"

namespace iot::posix_port {
namespace {

constexpr std::uint16_t kPort = 5353;
constexpr char kGroup[] = "224.0.0.251";
constexpr std::chrono::seconds kRetry{5};
constexpr std::chrono::seconds kAnnounceGap{1};
constexpr int kAnnouncements = 2;
constexpr int kPerPoll = 8;  // A busy network must not hold up the web server.

sockaddr_in Endpoint(std::uint32_t address, std::uint16_t port) {
  sockaddr_in out{};
  out.sin_family = AF_INET;
  out.sin_addr.s_addr = address;
  out.sin_port = htons(port);
  return out;
}

}  // namespace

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
    Multicast(interface,
              mdns::Announcement(identity_, ntohl(interface.address), goodbye));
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
    // The interface is the one whose network the asker is on; others, such as
    // the home network while the UI is closed to it, get no answer.
    for (const auto& interface : interfaces_) {
      if (!SameNetwork(peer.sin_addr.s_addr, interface.address,
                       interface.mask)) {
        continue;
      }
      const bool legacy = ntohs(peer.sin_port) != kPort;
      const auto reply =
          mdns::Answer(identity_, ntohl(interface.address),
                       {data, static_cast<std::size_t>(got)}, legacy);
      if (reply.empty()) break;
      if (legacy) {
        static_cast<void>(::sendto(fd_, reply.data(), reply.size(), 0,
                                   reinterpret_cast<const sockaddr*>(&peer),
                                   sizeof peer));
      } else {
        Multicast(interface, reply);
      }
      break;
    }
  }
}

}  // namespace iot::posix_port
