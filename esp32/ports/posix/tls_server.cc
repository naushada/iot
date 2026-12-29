#include "tls_server.h"

#include <fcntl.h>
#include <mbedtls/ecp.h>
#include <mbedtls/oid.h>
#include <sys/poll.h>
#include <sys/socket.h>

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

namespace iot::posix_port {
namespace {

constexpr char kKeyFile[] = "/tls_key.der";
constexpr char kCertFile[] = "/tls_cert.der";
// Fixed: the clock may not be set when the certificate is made.
constexpr char kNotBefore[] = "20260101000000";
constexpr char kNotAfter[] = "99991231235959";  // RFC 5280: no expiry.
constexpr int kWriteWaitMs = 5000;
constexpr std::uint32_t kTicketSeconds = 86400;

bool WaitWritable(int fd) {
  pollfd waiter = {fd, POLLOUT, 0};
  return ::poll(&waiter, 1, kWriteWaitMs) > 0;
}

int SendBytes(void* context, const unsigned char* data, std::size_t size) {
  const auto sent =
      ::send(*static_cast<int*>(context), data, size, MSG_NOSIGNAL);
  if (sent >= 0) return static_cast<int>(sent);
  return errno == EAGAIN || errno == EWOULDBLOCK ? MBEDTLS_ERR_SSL_WANT_WRITE
                                                 : -1;
}

int ReceiveBytes(void* context, unsigned char* data, std::size_t size) {
  const auto got = ::recv(*static_cast<int*>(context), data, size, 0);
  if (got >= 0) return static_cast<int>(got);
  return errno == EAGAIN || errno == EWOULDBLOCK ? MBEDTLS_ERR_SSL_WANT_READ
                                                 : -1;
}

class TlsStream : public Stream {
 public:
  explicit TlsStream(int fd) : fd_(fd) { mbedtls_ssl_init(&ssl_); }

  ~TlsStream() override {
    if (ready_) mbedtls_ssl_close_notify(&ssl_);
    mbedtls_ssl_free(&ssl_);
  }
  TlsStream(const TlsStream&) = delete;
  TlsStream& operator=(const TlsStream&) = delete;

  bool Setup(const mbedtls_ssl_config* config) {
    if (mbedtls_ssl_setup(&ssl_, config) != 0) return false;
    ::fcntl(fd_, F_SETFL, ::fcntl(fd_, F_GETFL, 0) | O_NONBLOCK);
    mbedtls_ssl_set_bio(&ssl_, &fd_, SendBytes, ReceiveBytes, nullptr);
    return true;
  }

  int Read(char* out, std::size_t size) override {
    while (!ready_) {
      const int result = mbedtls_ssl_handshake(&ssl_);
      if (result == 0) {
        ready_ = true;
      } else if (result == MBEDTLS_ERR_SSL_WANT_READ) {
        return 0;
      } else if (result != MBEDTLS_ERR_SSL_WANT_WRITE || !WaitWritable(fd_)) {
        return -1;
      }
    }
    const int got =
        mbedtls_ssl_read(&ssl_, reinterpret_cast<unsigned char*>(out), size);
    if (got > 0) return got;
    return got == MBEDTLS_ERR_SSL_WANT_READ ? 0 : -1;
  }

  bool Write(const char* data, std::size_t size) override {
    std::size_t done = 0;
    while (done < size) {
      const int sent = mbedtls_ssl_write(
          &ssl_, reinterpret_cast<const unsigned char*>(data) + done,
          size - done);
      if (sent > 0) {
        done += static_cast<std::size_t>(sent);
      } else if (sent != MBEDTLS_ERR_SSL_WANT_WRITE || !WaitWritable(fd_)) {
        return false;
      }
    }
    return true;
  }

 private:
  int fd_;
  bool ready_{false};
  mbedtls_ssl_context ssl_{};
};

std::vector<unsigned char> ReadFile(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file),
          std::istreambuf_iterator<char>()};
}

bool WriteFile(const std::string& path, const unsigned char* data, int size) {
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  file.write(reinterpret_cast<const char*>(data), size);
  file.close();
  return !file.fail();
}

}  // namespace

TlsServer::TlsServer() {
  mbedtls_entropy_init(&entropy_);
  mbedtls_ctr_drbg_init(&random_);
  mbedtls_pk_init(&key_);
  mbedtls_x509_crt_init(&cert_);
  mbedtls_ssl_config_init(&config_);
  mbedtls_ssl_ticket_init(&tickets_);
}

TlsServer::~TlsServer() {
  mbedtls_ssl_ticket_free(&tickets_);
  mbedtls_ssl_config_free(&config_);
  mbedtls_x509_crt_free(&cert_);
  mbedtls_pk_free(&key_);
  mbedtls_ctr_drbg_free(&random_);
  mbedtls_entropy_free(&entropy_);
}

bool TlsServer::LoadKey(const std::string& directory) {
  const auto key = ReadFile(directory + kKeyFile);
  return !key.empty() &&
         mbedtls_pk_parse_key(&key_, key.data(), key.size(), nullptr, 0,
                              mbedtls_ctr_drbg_random, &random_) == 0;
}

bool TlsServer::HasNames(const std::vector<std::string>& names) const {
  char subject[128] = {};
  if (mbedtls_x509_dn_gets(subject, sizeof subject, &cert_.subject) < 0 ||
      "CN=" + names.front() != subject) {
    return false;
  }
  std::vector<std::string> found;
  for (const mbedtls_x509_sequence* entry = &cert_.subject_alt_names;
       entry != nullptr && entry->buf.p != nullptr; entry = entry->next) {
    found.emplace_back(reinterpret_cast<const char*>(entry->buf.p),
                       entry->buf.len);
  }
  // The writer stores the list in reverse order.
  return std::is_permutation(found.begin(), found.end(), names.begin(),
                             names.end());
}

bool TlsServer::Load(const std::string& directory,
                     const std::vector<std::string>& names) {
  const auto cert = ReadFile(directory + kCertFile);
  // Earlier firmware made a certificate with an empty extensions field, which
  // Chrome refuses outright: one without the constraints is made again.
  return !cert.empty() && LoadKey(directory) &&
         mbedtls_x509_crt_parse_der(&cert_, cert.data(), cert.size()) == 0 &&
         mbedtls_x509_crt_has_ext_type(
             &cert_, MBEDTLS_X509_EXT_BASIC_CONSTRAINTS) != 0 &&
         HasNames(names) &&
         mbedtls_pk_check_pair(&cert_.pk, &key_, mbedtls_ctr_drbg_random,
                               &random_) == 0;
}

bool TlsServer::Generate(const std::string& directory,
                         const std::vector<std::string>& names) {
  // Whatever a failed load left behind goes first.
  mbedtls_pk_free(&key_);
  mbedtls_pk_init(&key_);
  mbedtls_x509_crt_free(&cert_);
  mbedtls_x509_crt_init(&cert_);
  // A saved key is kept, so that a rename does not change the device's key.
  if (!LoadKey(directory)) {
    mbedtls_pk_free(&key_);
    mbedtls_pk_init(&key_);
    if (mbedtls_pk_setup(&key_, mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY)) !=
            0 ||
        mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1, mbedtls_pk_ec(key_),
                            mbedtls_ctr_drbg_random, &random_) != 0) {
      return false;
    }
  }
  unsigned char serial[8];
  if (mbedtls_ctr_drbg_random(&random_, serial, sizeof serial) != 0) {
    return false;
  }
  serial[0] &= 0x7F;  // A serial number is positive.

  mbedtls_x509write_cert writer;
  mbedtls_x509write_crt_init(&writer);
  mbedtls_x509write_crt_set_version(&writer, MBEDTLS_X509_CRT_VERSION_3);
  mbedtls_x509write_crt_set_md_alg(&writer, MBEDTLS_MD_SHA256);
  mbedtls_x509write_crt_set_subject_key(&writer, &key_);
  mbedtls_x509write_crt_set_issuer_key(&writer, &key_);
  std::vector<unsigned char> buffer(1024);
  int size = -1;
  const std::string subject = "CN=" + names.front();
  std::vector<mbedtls_x509_san_list> alternatives(names.size());
  for (std::size_t i = 0; i < names.size(); ++i) {
    auto& node = alternatives[i].node;
    node.type = MBEDTLS_X509_SAN_DNS_NAME;
    node.san.unstructured_name.p = reinterpret_cast<unsigned char*>(
        const_cast<char*>(names[i].data()));  // Only read by the writer.
    node.san.unstructured_name.len = names[i].size();
    alternatives[i].next =
        i + 1 < names.size() ? &alternatives[i + 1] : nullptr;
  }
  // At least one extension: RFC 5280 does not allow an empty list, and the
  // writer emits the list either way.
  if (mbedtls_x509write_crt_set_subject_name(&writer, subject.c_str()) == 0 &&
      mbedtls_x509write_crt_set_issuer_name(&writer, subject.c_str()) == 0 &&
      mbedtls_x509write_crt_set_serial_raw(&writer, serial, sizeof serial) ==
          0 &&
      mbedtls_x509write_crt_set_validity(&writer, kNotBefore, kNotAfter) == 0 &&
      mbedtls_x509write_crt_set_basic_constraints(&writer, 0, -1) == 0 &&
      mbedtls_x509write_crt_set_subject_alternative_name(
          &writer, alternatives.data()) == 0) {
    size = mbedtls_x509write_crt_der(&writer, buffer.data(), buffer.size(),
                                     mbedtls_ctr_drbg_random, &random_);
  }
  mbedtls_x509write_crt_free(&writer);
  // The DER writers fill their buffer from the end.
  const unsigned char* end = buffer.data() + buffer.size();
  if (size <= 0 || mbedtls_x509_crt_parse_der(&cert_, end - size, size) != 0 ||
      !WriteFile(directory + kCertFile, end - size, size)) {
    return false;
  }
  size = mbedtls_pk_write_key_der(&key_, buffer.data(), buffer.size());
  return size > 0 && WriteFile(directory + kKeyFile, end - size, size);
}

bool TlsServer::Init(const std::string& directory,
                     const std::vector<std::string>& names) {
  if (names.empty()) return false;
  if (mbedtls_ctr_drbg_seed(&random_, mbedtls_entropy_func, &entropy_, nullptr,
                            0) != 0) {
    return false;
  }
  if (!Load(directory, names) && !Generate(directory, names)) return false;
  if (mbedtls_ssl_config_defaults(&config_, MBEDTLS_SSL_IS_SERVER,
                                  MBEDTLS_SSL_TRANSPORT_STREAM,
                                  MBEDTLS_SSL_PRESET_DEFAULT) != 0) {
    return false;
  }
  mbedtls_ssl_conf_rng(&config_, mbedtls_ctr_drbg_random, &random_);
  // 1.2 on both ports: 1.3 would need the PSA layer set up first.
  mbedtls_ssl_conf_max_tls_version(&config_, MBEDTLS_SSL_VERSION_TLS1_2);
  if (mbedtls_ssl_conf_own_cert(&config_, &cert_, &key_) != 0 ||
      mbedtls_ssl_ticket_setup(&tickets_, mbedtls_ctr_drbg_random, &random_,
                               MBEDTLS_CIPHER_AES_256_GCM,
                               kTicketSeconds) != 0) {
    return false;
  }
  // Tickets let a browser resume: the server closes after each response.
  mbedtls_ssl_conf_session_tickets_cb(&config_, mbedtls_ssl_ticket_write,
                                      mbedtls_ssl_ticket_parse, &tickets_);
  return true;
}

std::unique_ptr<Stream> TlsServer::Accept(int fd) {
  auto stream = std::make_unique<TlsStream>(fd);
  if (!stream->Setup(&config_)) return nullptr;
  return stream;
}

void RemoveCertificate(const std::string& directory) {
  static_cast<void>(std::remove((directory + kKeyFile).c_str()));
  static_cast<void>(std::remove((directory + kCertFile).c_str()));
}

}  // namespace iot::posix_port
