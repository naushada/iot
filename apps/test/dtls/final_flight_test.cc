// The server's last handshake flight is lost: when the client repeats its own,
// the server must send it again (RFC 6347 section 4.2.4). The server is the
// vendored tinydtls, as in the cloud; the client is mbedTLS, as on the ESP32.
#include <gtest/gtest.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ssl.h>
#include <netinet/in.h>

#include <cstring>
#include <deque>
#include <string>

extern "C" {
#include "tinydtls.h"
#include "dtls.h"
}

namespace {

const unsigned char kKey[16] = {1, 2,  3,  4,  5,  6,  7,  8,
                                9, 10, 11, 12, 13, 14, 15, 16};
const char kIdentity[] = "board";

struct Wire {
  std::deque<std::string> to_server;
  std::deque<std::string> to_client;
  bool drop_final_flight{false};
  bool keep_ccs{false};  // Drop only the Finished of that flight.
  int dropped{0};
  std::string received;  // Application data at the server.
};

int Write(dtls_context_t* ctx, session_t*, uint8* data, size_t len) {
  auto* wire = static_cast<Wire*>(dtls_get_app_data(ctx));
  const std::string datagram(reinterpret_cast<char*>(data), len);
  // The final flight: ChangeCipherSpec, then a handshake record of epoch 1.
  const bool ccs = data[0] == 20;
  const bool finished = data[0] == 22 && data[4] == 1;
  if (wire->drop_final_flight && ((ccs && !wire->keep_ccs) || finished)) {
    ++wire->dropped;
    if (finished) wire->drop_final_flight = false;  // Only the first time.
  } else {
    wire->to_client.push_back(datagram);
  }
  return static_cast<int>(len);
}

int Read(dtls_context_t* ctx, session_t*, uint8* data, size_t len) {
  static_cast<Wire*>(dtls_get_app_data(ctx))
      ->received.assign(reinterpret_cast<char*>(data), len);
  return 0;
}

int PskInfo(dtls_context_t*, const session_t*, dtls_credentials_type_t type,
            const unsigned char*, size_t, unsigned char* result, size_t) {
  if (type == DTLS_PSK_HINT) return 0;
  if (type == DTLS_PSK_IDENTITY) return 0;
  std::memcpy(result, kKey, sizeof kKey);
  return sizeof kKey;
}

int ClientSend(void* ptr, const unsigned char* buf, size_t len) {
  static_cast<Wire*>(ptr)->to_server.emplace_back(
      reinterpret_cast<const char*>(buf), len);
  return static_cast<int>(len);
}

int ClientReceive(void* ptr, unsigned char* buf, size_t len) {
  auto* wire = static_cast<Wire*>(ptr);
  if (wire->to_client.empty()) return MBEDTLS_ERR_SSL_WANT_READ;
  const std::string datagram = wire->to_client.front();
  wire->to_client.pop_front();
  const size_t n = len < datagram.size() ? len : datagram.size();
  std::memcpy(buf, datagram.data(), n);
  return static_cast<int>(n);
}

// A timer that is expired when the test says so.
struct Timer {
  bool expired{false};
  bool set{false};
};
void SetTimer(void* ptr, uint32_t, uint32_t final_ms) {
  auto* timer = static_cast<Timer*>(ptr);
  timer->set = final_ms != 0;
  timer->expired = false;
}
int GetTimer(void* ptr) {
  const auto* timer = static_cast<Timer*>(ptr);
  if (!timer->set) return -1;
  return timer->expired ? 2 : 0;
}

class Handshake : public ::testing::Test {
 protected:
  void SetUp() override {
    dtls_init();
    server_ = dtls_new_context(&wire_);
    handler_.write = Write;
    handler_.read = Read;
    handler_.get_psk_info = PskInfo;
    dtls_set_handler(server_, &handler_);
    std::memset(&session_, 0, sizeof session_);
    session_.size = sizeof(sockaddr_in);
    session_.addr.sin.sin_family = AF_INET;
    session_.addr.sin.sin_port = htons(5000);

    mbedtls_entropy_init(&entropy_);
    mbedtls_ctr_drbg_init(&drbg_);
    ASSERT_EQ(0, mbedtls_ctr_drbg_seed(&drbg_, mbedtls_entropy_func, &entropy_,
                                       nullptr, 0));
    mbedtls_ssl_init(&ssl_);
    mbedtls_ssl_config_init(&config_);
    ASSERT_EQ(0, mbedtls_ssl_config_defaults(&config_, MBEDTLS_SSL_IS_CLIENT,
                                             MBEDTLS_SSL_TRANSPORT_DATAGRAM,
                                             MBEDTLS_SSL_PRESET_DEFAULT));
    static const int ciphers[] = {MBEDTLS_TLS_PSK_WITH_AES_128_CCM_8, 0};
    mbedtls_ssl_conf_ciphersuites(&config_, ciphers);
    // DTLS 1.2 only, as the ESP32's mbedTLS 3: tinydtls takes nothing older.
    mbedtls_ssl_conf_min_version(&config_, MBEDTLS_SSL_MAJOR_VERSION_3,
                                 MBEDTLS_SSL_MINOR_VERSION_3);
    mbedtls_ssl_conf_rng(&config_, mbedtls_ctr_drbg_random, &drbg_);
    ASSERT_EQ(0, mbedtls_ssl_conf_psk(
                     &config_, kKey, sizeof kKey,
                     reinterpret_cast<const unsigned char*>(kIdentity),
                     std::strlen(kIdentity)));
    ASSERT_EQ(0, mbedtls_ssl_setup(&ssl_, &config_));
    mbedtls_ssl_set_bio(&ssl_, &wire_, ClientSend, ClientReceive, nullptr);
    mbedtls_ssl_set_timer_cb(&ssl_, &timer_, SetTimer, GetTimer);
  }

  void TearDown() override {
    mbedtls_ssl_free(&ssl_);
    mbedtls_ssl_config_free(&config_);
    mbedtls_ctr_drbg_free(&drbg_);
    mbedtls_entropy_free(&entropy_);
    dtls_free_context(server_);
  }

  // Passes datagrams both ways, letting the client's timer run out when
  // nothing moves, as a lost datagram does.
  bool Run() {
    for (int round = 0; round < 50; ++round) {
      const int result = mbedtls_ssl_handshake(&ssl_);
      if (result == 0) return true;
      if (result != MBEDTLS_ERR_SSL_WANT_READ) return false;
      if (wire_.to_server.empty() && wire_.to_client.empty()) {
        timer_.expired = true;
        continue;
      }
      Deliver();
    }
    return false;
  }

  void Deliver() {
    while (!wire_.to_server.empty()) {
      std::string datagram = wire_.to_server.front();
      wire_.to_server.pop_front();
      dtls_handle_message(server_, &session_,
                          reinterpret_cast<uint8*>(&datagram[0]),
                          static_cast<int>(datagram.size()));
    }
  }

  void ExpectDataArrives() {
    const unsigned char text[] = "hello";
    ASSERT_EQ(5, mbedtls_ssl_write(&ssl_, text, 5));
    Deliver();
    EXPECT_EQ("hello", wire_.received);
  }

  Wire wire_;
  Timer timer_;
  dtls_handler_t handler_{};
  dtls_context_t* server_{nullptr};
  session_t session_;
  mbedtls_entropy_context entropy_;
  mbedtls_ctr_drbg_context drbg_;
  mbedtls_ssl_context ssl_;
  mbedtls_ssl_config config_;
};

TEST_F(Handshake, CompletesWithNothingLost) {
  ASSERT_TRUE(Run());
  ExpectDataArrives();
}

TEST_F(Handshake, CompletesWhenTheServersFinalFlightIsLost) {
  wire_.drop_final_flight = true;
  ASSERT_TRUE(Run());
  EXPECT_EQ(2, wire_.dropped);
  ExpectDataArrives();
}

TEST_F(Handshake, CompletesWhenOnlyTheServersFinishedIsLost) {
  wire_.drop_final_flight = true;
  wire_.keep_ccs = true;
  ASSERT_TRUE(Run());
  EXPECT_EQ(1, wire_.dropped);
  ExpectDataArrives();
}

}  // namespace
