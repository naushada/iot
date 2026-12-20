// Emulated device (milestone M1).
//   esp32-node --serial <hex> --bs coaps://host:port
// The bootstrap PSK is read from IOT_BS_PSK (32 hex digits), so it does not
// show up in the process list. Configuration storage arrives with M2.
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <string>

#include "device_client.h"
#include "identity.h"
#include "mbedtls_channel.h"
#include "udp_socket.h"

namespace {

volatile std::sig_atomic_t g_stop = 0;

void OnSignal(int /*signal*/) { g_stop = 1; }

}  // namespace

int main(int argc, char** argv) {
  iot::DeviceConfig config;
  for (int i = 1; i + 1 < argc; i += 2) {
    const std::string option = argv[i];
    if (option == "--serial") config.serial = argv[i + 1];
    if (option == "--bs") config.bs_uri = argv[i + 1];
  }
  const char* psk = std::getenv("IOT_BS_PSK");
  const auto key = iot::HexToBytes(psk != nullptr ? psk : "");
  const auto uri = iot::ParseCoapsUri(config.bs_uri);
  if (config.serial.empty() || !uri || !key || key->size() != 16) {
    static_cast<void>(
        std::fputs("usage: IOT_BS_PSK=<32 hex> esp32-node --serial <hex> "
                   "--bs coaps://host:port\n",
                   stderr));
    return 2;
  }
  config.bs_psk = *key;
  config.lan_ip =
      iot::linux_port::UdpSocket::LocalAddressTowards(uri->host, uri->port);

  static_cast<void>(std::signal(SIGINT, OnSignal));
  static_cast<void>(std::signal(SIGTERM, OnSignal));
  static_cast<void>(std::setvbuf(stdout, nullptr, _IOLBF, 0));

  iot::MbedtlsChannel channel(std::make_unique<iot::linux_port::UdpSocket>());
  iot::DeviceClient client(config, &channel, [](const std::string& state) {
    static_cast<void>(std::printf("conn.state %s\n", state.c_str()));
  });
  while (g_stop == 0) {
    client.Poll(std::chrono::steady_clock::now(),
                std::chrono::milliseconds(200));
    if (!channel.IsOpen()) {  // Waiting for the retry timer.
      const timespec nap{0, 200'000'000};
      nanosleep(&nap, nullptr);
    }
  }
  return 0;
}
