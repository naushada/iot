#include "mbedtls_channel.h"

#include <mbedtls/build_info.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#ifdef MBEDTLS_DEBUG_C
#include <mbedtls/debug.h>
#endif
#include <mbedtls/error.h>
#include <mbedtls/ssl.h>
#include <mbedtls/ssl_ciphersuites.h>
#include <psa/crypto.h>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "log.h"
#include "stats.h"

namespace iot {
namespace {

using Clock = std::chrono::steady_clock;

constexpr int kCiphers[] = {MBEDTLS_TLS_PSK_WITH_AES_128_CCM_8, 0};
constexpr std::chrono::seconds kHandshakeLimit{20};

// DTLS retransmission timer required by mbedTLS. Its callback signatures are
// fixed by the library, which is why they take bare integers.
struct DtlsTimer {
  Clock::time_point start{};
  std::chrono::milliseconds intermediate{0};
  std::chrono::milliseconds final{0};
};

void TimerSet(void* context, std::uint32_t intermediate_ms,
              std::uint32_t final_ms) {
  auto* timer = static_cast<DtlsTimer*>(context);
  timer->start = Clock::now();
  timer->intermediate = std::chrono::milliseconds(intermediate_ms);
  timer->final = std::chrono::milliseconds(final_ms);
}

int TimerGet(void* context) {
  const auto* timer = static_cast<DtlsTimer*>(context);
  if (timer->final.count() == 0) return -1;
  const auto elapsed = Clock::now() - timer->start;
  if (elapsed >= timer->final) return 2;
  return elapsed >= timer->intermediate ? 1 : 0;
}

// Production keeps the reason: the Logs page gets the mbedTLS text and code,
// and the counters get the count and the last reason.
void Report(const char* what, int result) {
  char text[128];
  mbedtls_strerror(result, text, sizeof text);
  char line[192];
  std::snprintf(line, sizeof line, "dtls: %s failed: %s (-0x%04x)", what, text,
                static_cast<unsigned>(-result));
  Log(line);
  StatAdd(std::string("dtls.") + what + ".fail");
  StatNote("dtls.last_error", line + 6);
}

const unsigned char* Bytes(const std::string& text) {
  return reinterpret_cast<const unsigned char*>(text.data());
}

}  // namespace

struct MbedtlsChannel::Impl {
  std::unique_ptr<hal::DatagramSocket> socket;
  mbedtls_entropy_context entropy;
  mbedtls_ctr_drbg_context drbg;
  mbedtls_ssl_config config;
  mbedtls_ssl_context ssl;
  DtlsTimer timer;
  bool open{false};
  bool session{false};  // config and ssl are initialised.

  static int BioSend(void* context, const unsigned char* buffer,
                     std::size_t length) {
    const int sent = static_cast<Impl*>(context)->socket->Send(buffer, length);
    if (sent < 0) {
      // The reason a datagram did not leave: "internal error" alone says
      // nothing.
      StatAdd("udp.send.fail");
      StatNote("udp.send.last_error", std::strerror(errno));
      return MBEDTLS_ERR_SSL_INTERNAL_ERROR;
    }
    return sent;
  }

  static int BioReceive(void* context, unsigned char* buffer,
                        std::size_t length, std::uint32_t timeout_ms) {
    const int got = static_cast<Impl*>(context)->socket->Receive(
        buffer, length, std::chrono::milliseconds(timeout_ms));
    if (got == 0) return MBEDTLS_ERR_SSL_TIMEOUT;
    if (got < 0) {
      StatAdd("udp.receive.fail");
      StatNote("udp.receive.last_error", std::strerror(errno));
      return MBEDTLS_ERR_SSL_INTERNAL_ERROR;
    }
    return got;
  }

  void Reset() {
    if (session) {
      mbedtls_ssl_free(&ssl);
      mbedtls_ssl_config_free(&config);
      session = false;
    }
    socket->Close();
    open = false;
  }
};

MbedtlsChannel::MbedtlsChannel(std::unique_ptr<hal::DatagramSocket> socket)
    : impl_(std::make_unique<Impl>()) {
  impl_->socket = std::move(socket);
  psa_crypto_init();
  mbedtls_entropy_init(&impl_->entropy);
  mbedtls_ctr_drbg_init(&impl_->drbg);
  const int result = mbedtls_ctr_drbg_seed(&impl_->drbg, mbedtls_entropy_func,
                                           &impl_->entropy, nullptr, 0);
  if (result != 0) Report("random seed", result);
}

MbedtlsChannel::~MbedtlsChannel() {
  // Not the virtual Close(): no dispatch during destruction.
  if (impl_->open) mbedtls_ssl_close_notify(&impl_->ssl);
  impl_->Reset();
  mbedtls_ctr_drbg_free(&impl_->drbg);
  mbedtls_entropy_free(&impl_->entropy);
}

bool MbedtlsChannel::Connect(const std::string& host, std::uint16_t port,
                             const std::string& identity,
                             const std::string& key) {
  Close();
  Impl& impl = *impl_;
  if (!impl.socket->Open(host, port)) {
    static_cast<void>(
        std::fprintf(stderr, "dtls: cannot reach %s:%u\n", host.c_str(), port));
    return false;
  }
  mbedtls_ssl_init(&impl.ssl);
  mbedtls_ssl_config_init(&impl.config);
  impl.session = true;

  int result = mbedtls_ssl_config_defaults(&impl.config, MBEDTLS_SSL_IS_CLIENT,
                                           MBEDTLS_SSL_TRANSPORT_DATAGRAM,
                                           MBEDTLS_SSL_PRESET_DEFAULT);
  if (result == 0) {
    mbedtls_ssl_conf_rng(&impl.config, mbedtls_ctr_drbg_random, &impl.drbg);
    mbedtls_ssl_conf_ciphersuites(&impl.config, kCiphers);
    mbedtls_ssl_conf_read_timeout(&impl.config, 1000);
    mbedtls_ssl_conf_handshake_timeout(&impl.config, 1000, 8000);
    result = mbedtls_ssl_conf_psk(&impl.config, Bytes(key), key.size(),
                                  Bytes(identity), identity.size());
  }
  if (result == 0) result = mbedtls_ssl_setup(&impl.ssl, &impl.config);
  if (result != 0) {
    Report("setup", result);
    impl.Reset();
    return false;
  }
  mbedtls_ssl_set_bio(&impl.ssl, &impl, Impl::BioSend, nullptr,
                      Impl::BioReceive);
  mbedtls_ssl_set_timer_cb(&impl.ssl, &impl.timer, TimerSet, TimerGet);

  const auto deadline = Clock::now() + kHandshakeLimit;
  do {
    result = mbedtls_ssl_handshake(&impl.ssl);
  } while ((result == MBEDTLS_ERR_SSL_WANT_READ ||
            result == MBEDTLS_ERR_SSL_WANT_WRITE) &&
           Clock::now() < deadline);
  if (result != 0) {
    Report("handshake", result);
    impl.Reset();
    return false;
  }
  impl.open = true;
  StatAdd("dtls.handshake.ok");
  return true;
}

bool MbedtlsChannel::Send(const std::string& datagram) {
  Impl& impl = *impl_;
  if (!impl.open) return false;
  const int result =
      mbedtls_ssl_write(&impl.ssl, Bytes(datagram), datagram.size());
  if (result == static_cast<int>(datagram.size())) return true;
  if (result < 0) Report("write", result);
  return false;
}

std::optional<std::string> MbedtlsChannel::Receive(
    std::chrono::milliseconds timeout) {
  Impl& impl = *impl_;
  if (!impl.open) return std::nullopt;
  mbedtls_ssl_conf_read_timeout(&impl.config,
                                static_cast<std::uint32_t>(timeout.count()));
  unsigned char buffer[1500];
  const int result = mbedtls_ssl_read(&impl.ssl, buffer, sizeof buffer);
  if (result > 0) {
    return std::string(reinterpret_cast<char*>(buffer), result);
  }
  if (result == MBEDTLS_ERR_SSL_TIMEOUT ||
      result == MBEDTLS_ERR_SSL_WANT_READ ||
      result == MBEDTLS_ERR_SSL_WANT_WRITE) {
    return std::nullopt;
  }
  if (result != 0) Report("read", result);
  impl.Reset();
  return std::nullopt;
}

bool MbedtlsChannel::IsOpen() const { return impl_->open; }

void MbedtlsChannel::Close() {
  if (impl_->open) mbedtls_ssl_close_notify(&impl_->ssl);
  impl_->Reset();
}

}  // namespace iot
