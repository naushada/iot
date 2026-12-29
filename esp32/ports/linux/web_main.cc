// Web side of the emulation. Started by esp32-core with the line channel on
// stdin and stdout.
//   esp32-web --www <dir> --port <n>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#include "api.h"
#include "core_link.h"
#include "http_server.h"
#include "line_pipe.h"
#include "mdns_server.h"
#include "tls_server.h"

namespace {

std::string RandomToken() {
  std::ifstream source("/dev/urandom", std::ios::binary);
  static constexpr char kHex[] = "0123456789abcdef";
  std::string token;
  for (int i = 0; i < 16; ++i) {
    const int byte = source.get();
    if (byte < 0) std::abort();  // No guessable sessions.
    token.push_back(kHex[byte >> 4]);
    token.push_back(kHex[byte & 0x0F]);
  }
  return token;
}

// Every interface that can do multicast.
std::vector<iot::posix_port::Interface> Interfaces() {
  std::vector<iot::posix_port::Interface> out;
  ifaddrs* list = nullptr;
  if (::getifaddrs(&list) != 0) return out;
  for (const ifaddrs* one = list; one != nullptr; one = one->ifa_next) {
    if (one->ifa_addr == nullptr || one->ifa_netmask == nullptr ||
        one->ifa_addr->sa_family != AF_INET || (one->ifa_flags & IFF_UP) == 0 ||
        (one->ifa_flags & IFF_MULTICAST) == 0 ||
        (one->ifa_flags & IFF_LOOPBACK) != 0) {
      continue;
    }
    const auto address = [](const sockaddr* from) {
      return reinterpret_cast<const sockaddr_in*>(from)->sin_addr.s_addr;
    };
    out.push_back({address(one->ifa_addr), address(one->ifa_netmask)});
  }
  ::freeifaddrs(list);
  return out;
}

}  // namespace

int main(int argc, char** argv) {
  std::string www = "www";
  std::string data = ".";
  std::string host_label;  // Empty: no mDNS.
  int port = 80;
  int https_port = 0;  // 0: plain HTTP only.
  for (int i = 1; i + 1 < argc; i += 2) {
    const std::string option = argv[i];
    if (option == "--www") www = argv[i + 1];
    if (option == "--port") port = std::atoi(argv[i + 1]);
    if (option == "--https-port") https_port = std::atoi(argv[i + 1]);
    if (option == "--data") data = argv[i + 1];
    if (option == "--mdns-name") host_label = argv[i + 1];
  }
  static_cast<void>(std::signal(SIGPIPE, SIG_IGN));

  iot::linux_port::LineReader reader(STDIN_FILENO);
  iot::web::CoreLink link(
      [](const std::string& text) {
        iot::linux_port::WriteLine(STDOUT_FILENO, text);
      },
      [&reader](std::chrono::milliseconds timeout) {
        return reader.Next(timeout);
      });
  iot::web::Api api(&link, RandomToken);
  iot::posix_port::TlsServer tls;  // Outlives the server's sessions.
  iot::posix_port::HttpServer server(&api, www);
  const std::vector<std::string> certificate_names =
      host_label.empty()
          ? std::vector<std::string>{"iot-device"}
          : std::vector<std::string>{host_label, host_label + ".local"};
  if (https_port != 0 &&
      (!tls.Init(data, certificate_names) ||
       !server.ListenSecure(static_cast<std::uint16_t>(https_port),
                            [&tls](int fd) { return tls.Accept(fd); }))) {
    static_cast<void>(std::fprintf(stderr, "web: HTTPS cannot start\n"));
    return 1;
  }
  if (!server.Listen(static_cast<std::uint16_t>(port))) {
    static_cast<void>(std::fprintf(stderr, "web: cannot listen on %d\n", port));
    return 1;
  }
  iot::mdns::Identity identity{
      host_label, {{"_http._tcp", static_cast<std::uint16_t>(port)}}};
  if (https_port != 0) {
    identity.services.push_back(
        {"_https._tcp", static_cast<std::uint16_t>(https_port)});
  }
  iot::posix_port::MdnsServer names;
  server.Run(STDIN_FILENO, [&reader, &link, &names, &identity] {
    const auto now = std::chrono::steady_clock::now();
    names.Update(Interfaces(), identity, now);
    names.Poll(now);
    while (const auto text = reader.Next(std::chrono::milliseconds(0))) {
      link.Receive(*text);
    }
    return !reader.closed();
  });
  return 0;
}
