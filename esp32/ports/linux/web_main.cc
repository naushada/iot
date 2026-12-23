// Web side of the emulation. Started by esp32-core with the line channel on
// stdin and stdout.
//   esp32-web --www <dir> --port <n>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

#include "api.h"
#include "core_link.h"
#include "http_server.h"
#include "line_pipe.h"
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

}  // namespace

int main(int argc, char** argv) {
  std::string www = "www";
  std::string data = ".";
  int port = 80;
  int https_port = 0;  // 0: plain HTTP only.
  for (int i = 1; i + 1 < argc; i += 2) {
    const std::string option = argv[i];
    if (option == "--www") www = argv[i + 1];
    if (option == "--port") port = std::atoi(argv[i + 1]);
    if (option == "--https-port") https_port = std::atoi(argv[i + 1]);
    if (option == "--data") data = argv[i + 1];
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
  if (https_port != 0 &&
      (!tls.Init(data) ||
       !server.ListenSecure(static_cast<std::uint16_t>(https_port),
                            [&tls](int fd) { return tls.Accept(fd); }))) {
    static_cast<void>(std::fprintf(stderr, "web: HTTPS cannot start\n"));
    return 1;
  }
  if (!server.Listen(static_cast<std::uint16_t>(port))) {
    static_cast<void>(std::fprintf(stderr, "web: cannot listen on %d\n", port));
    return 1;
  }
  server.Run(STDIN_FILENO, [&reader, &link] {
    while (const auto text = reader.Next(std::chrono::milliseconds(0))) {
      link.Receive(*text);
    }
    return !reader.closed();
  });
  return 0;
}
