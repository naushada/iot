#include "relay_tls.h"

#include <fcntl.h>

#include <chrono>
#include <cstddef>
#include <memory>
#include <string>
#include <thread>

#include "esp_crt_bundle.h"
#include "esp_tls.h"

namespace iot::esp32_port {
namespace {

class TlsStream final : public posix_port::Stream {
 public:
  TlsStream(esp_tls_t* tls, std::chrono::seconds stall)
      : tls_(tls), stall_(stall) {}
  TlsStream(const TlsStream&) = delete;
  TlsStream& operator=(const TlsStream&) = delete;
  ~TlsStream() override { esp_tls_conn_destroy(tls_); }

  int Read(char* out, std::size_t size) override {
    const auto count = esp_tls_conn_read(tls_, out, size);
    if (count == ESP_TLS_ERR_SSL_WANT_READ ||
        count == ESP_TLS_ERR_SSL_WANT_WRITE) {
      return 0;
    }
    return count > 0 ? static_cast<int>(count) : -1;
  }

  bool Write(const char* data, std::size_t size) override {
    // A peer that takes nothing for this long is gone.
    auto deadline = std::chrono::steady_clock::now() + stall_;
    std::size_t done = 0;
    while (done < size) {
      const auto count = esp_tls_conn_write(tls_, data + done, size - done);
      if (count > 0) {
        done += static_cast<std::size_t>(count);
        deadline = std::chrono::steady_clock::now() + stall_;
      } else if ((count != ESP_TLS_ERR_SSL_WANT_READ &&
                  count != ESP_TLS_ERR_SSL_WANT_WRITE) ||
                 std::chrono::steady_clock::now() > deadline) {
        return false;
      } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
      }
    }
    return true;
  }

 private:
  esp_tls_t* tls_;
  std::chrono::seconds stall_;
};

}  // namespace

std::unique_ptr<posix_port::Stream> DialTls(const std::string& host,
                                            std::chrono::seconds stall) {
  esp_tls_cfg_t config = {};
  config.crt_bundle_attach = esp_crt_bundle_attach;
  // A weak Wi-Fi link takes long over the handshake.
  config.timeout_ms = 30000;
  esp_tls_t* tls = esp_tls_init();
  if (tls == nullptr) return nullptr;
  int fd = -1;
  if (esp_tls_conn_new_sync(host.c_str(), static_cast<int>(host.size()), 443,
                            &config, tls) != 1 ||
      esp_tls_get_conn_sockfd(tls, &fd) != ESP_OK ||
      fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK) != 0) {
    esp_tls_conn_destroy(tls);
    return nullptr;
  }
  return std::make_unique<TlsStream>(tls, stall);
}

}  // namespace iot::esp32_port
