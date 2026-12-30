#include "http_source.h"

#include <cstddef>
#include <memory>
#include <string>

#include "esp_crt_bundle.h"
#include "esp_http_client.h"

namespace iot::esp32_port {
namespace {

class HttpSource final : public ota::Source {
 public:
  HttpSource(esp_http_client_handle_t client, int status, std::size_t length)
      : client_(client), status_(status), length_(length) {}
  HttpSource(const HttpSource&) = delete;
  HttpSource& operator=(const HttpSource&) = delete;
  ~HttpSource() override { esp_http_client_cleanup(client_); }

  int Status() const override { return status_; }
  std::size_t Length() const override { return length_; }
  int Read(char* out, std::size_t size) override {
    const int count =
        esp_http_client_read(client_, out, static_cast<int>(size));
    return count >= 0 ? count : -1;
  }

 private:
  esp_http_client_handle_t client_;
  int status_;
  std::size_t length_;
};

}  // namespace

std::unique_ptr<ota::Source> FetchHttp(const std::string& url,
                                       std::size_t offset) {
  constexpr int kRedirects = 3;
  esp_http_client_config_t config = {};
  config.url = url.c_str();
  config.crt_bundle_attach = esp_crt_bundle_attach;
  config.timeout_ms = 30000;
  config.buffer_size = 4096;
  const esp_http_client_handle_t client = esp_http_client_init(&config);
  if (client == nullptr) return nullptr;
  if (offset > 0) {
    const std::string range = "bytes=" + std::to_string(offset) + "-";
    esp_http_client_set_header(client, "Range", range.c_str());
  }
  for (int hop = 0; hop <= kRedirects; ++hop) {
    if (esp_http_client_open(client, 0) != ESP_OK) break;
    const auto length = esp_http_client_fetch_headers(client);
    if (length < 0) break;
    const int status = esp_http_client_get_status_code(client);
    if (status == 301 || status == 302 || status == 307 || status == 308) {
      if (esp_http_client_set_redirection(client) != ESP_OK) break;
      esp_http_client_close(client);
      continue;
    }
    return std::make_unique<HttpSource>(client, status,
                                        static_cast<std::size_t>(length));
  }
  esp_http_client_cleanup(client);
  return nullptr;
}

}  // namespace iot::esp32_port
