#include "udp_socket.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <string>

namespace iot::posix_port {

bool UdpSocket::Open(const std::string& host, std::uint16_t port) {
  Reset();
  addrinfo hints{};
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_DGRAM;
  addrinfo* list = nullptr;
  if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &list) !=
      0) {
    return false;
  }
  for (const addrinfo* a = list; a != nullptr; a = a->ai_next) {
    fd_ = ::socket(a->ai_family, a->ai_socktype, a->ai_protocol);
    if (fd_ < 0) continue;
    if (::connect(fd_, a->ai_addr, a->ai_addrlen) == 0) break;
    Reset();
  }
  freeaddrinfo(list);
  return fd_ >= 0;
}

int UdpSocket::Send(const unsigned char* data, std::size_t length) {
  return static_cast<int>(::send(fd_, data, length, 0));
}

int UdpSocket::Receive(unsigned char* buffer, std::size_t length,
                       std::chrono::milliseconds timeout) {
  pollfd waiter{fd_, POLLIN, 0};
  const int ready = ::poll(&waiter, 1, static_cast<int>(timeout.count()));
  if (ready == 0 || (ready < 0 && errno == EINTR)) return 0;
  if (ready < 0) return -1;
  return static_cast<int>(::recv(fd_, buffer, length, 0));
}

void UdpSocket::Reset() {
  if (fd_ >= 0) ::close(fd_);
  fd_ = -1;
}

std::string UdpSocket::LocalAddressTowards(const std::string& host,
                                           std::uint16_t port) {
  UdpSocket socket;
  if (!socket.Open(host, port)) return {};
  sockaddr_in address{};
  socklen_t length = sizeof address;
  char text[INET_ADDRSTRLEN] = {};
  if (getsockname(socket.fd_, reinterpret_cast<sockaddr*>(&address), &length) !=
      0) {
    return {};
  }
  inet_ntop(AF_INET, &address.sin_addr, text, sizeof text);
  return text;
}

}  // namespace iot::posix_port
