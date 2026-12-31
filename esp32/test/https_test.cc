#include <arpa/inet.h>
#include <gtest/gtest.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/oid.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "api.h"
#include "config_service.h"
#include "core_link.h"
#include "http_server.h"
#include "http_settings.h"
#include "responder.h"
#include "tls_server.h"

namespace {

using iot::posix_port::HttpsLocation;

constexpr std::uint16_t kPlain = 18080;
constexpr std::uint16_t kSecure = 18443;

std::string FileText(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file),
          std::istreambuf_iterator<char>()};
}

std::string Directory(const char* name) {
  const auto path = std::filesystem::temp_directory_path() / name;
  std::filesystem::remove_all(path);
  std::filesystem::create_directories(path);
  return path.string();
}

int Connect(std::uint16_t port) {
  const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (::connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof address) !=
      0) {
    ::close(fd);
    return -1;
  }
  return fd;
}

int Send(void* fd, const unsigned char* data, std::size_t size) {
  return static_cast<int>(::send(*static_cast<int*>(fd), data, size, 0));
}

int Receive(void* fd, unsigned char* data, std::size_t size) {
  return static_cast<int>(::recv(*static_cast<int*>(fd), data, size, 0));
}

// A TLS client that trusts anything, as a browser told to go on.
std::string FetchSecure(const std::string& request) {
  mbedtls_entropy_context entropy;
  mbedtls_ctr_drbg_context random;
  mbedtls_ssl_config config;
  mbedtls_ssl_context ssl;
  mbedtls_entropy_init(&entropy);
  mbedtls_ctr_drbg_init(&random);
  mbedtls_ssl_config_init(&config);
  mbedtls_ssl_init(&ssl);
  mbedtls_ctr_drbg_seed(&random, mbedtls_entropy_func, &entropy, nullptr, 0);
  mbedtls_ssl_config_defaults(&config, MBEDTLS_SSL_IS_CLIENT,
                              MBEDTLS_SSL_TRANSPORT_STREAM,
                              MBEDTLS_SSL_PRESET_DEFAULT);
  mbedtls_ssl_conf_authmode(&config, MBEDTLS_SSL_VERIFY_NONE);
  mbedtls_ssl_conf_max_tls_version(&config, MBEDTLS_SSL_VERSION_TLS1_2);
  mbedtls_ssl_conf_rng(&config, mbedtls_ctr_drbg_random, &random);
  std::string reply;
  int fd = Connect(kSecure);
  if (fd >= 0 && mbedtls_ssl_setup(&ssl, &config) == 0) {
    mbedtls_ssl_set_bio(&ssl, &fd, Send, Receive, nullptr);
    std::size_t sent = 0;
    if (mbedtls_ssl_handshake(&ssl) == 0) {
      // A write takes at most one record: a large request needs several.
      while (sent < request.size()) {
        const int wrote = mbedtls_ssl_write(
            &ssl, reinterpret_cast<const unsigned char*>(request.data()) + sent,
            request.size() - sent);
        if (wrote <= 0) break;
        sent += static_cast<std::size_t>(wrote);
      }
    }
    if (sent == request.size()) {
      unsigned char chunk[1024];
      int got = 0;
      while ((got = mbedtls_ssl_read(&ssl, chunk, sizeof chunk)) > 0) {
        reply.append(reinterpret_cast<char*>(chunk),
                     static_cast<std::size_t>(got));
      }
    }
  }
  if (fd >= 0) ::close(fd);
  mbedtls_ssl_free(&ssl);
  mbedtls_ssl_config_free(&config);
  mbedtls_ctr_drbg_free(&random);
  mbedtls_entropy_free(&entropy);
  return reply;
}

std::string FetchPlain(const std::string& request) {
  const int fd = Connect(kPlain);
  if (fd < 0) return {};
  static_cast<void>(::send(fd, request.data(), request.size(), 0));
  std::string reply;
  char chunk[1024];
  ssize_t got = 0;
  while ((got = ::recv(fd, chunk, sizeof chunk, 0)) > 0) {
    reply.append(chunk, static_cast<std::size_t>(got));
  }
  ::close(fd);
  return reply;
}

TEST(Https, ServesAndRedirects) {
  const std::string directory = Directory("iot-https-test");
  std::ofstream(directory + "/index.html") << "<p>hello</p>";
  std::ofstream(directory + "/main.0630aa65da56f73b.js") << "run();";
  iot::posix_port::TlsServer tls;
  ASSERT_TRUE(tls.Init(directory));
  // Static files and redirects never reach the core.
  iot::web::CoreLink link(
      [](const std::string&) {},
      [](std::chrono::milliseconds) { return std::optional<std::string>(); });
  iot::web::Api api(&link, [] { return std::string("token"); });
  iot::posix_port::HttpServer server(&api, directory);
  ASSERT_TRUE(
      server.ListenSecure(kSecure, [&tls](int fd) { return tls.Accept(fd); }));
  ASSERT_TRUE(server.Listen(kPlain));
  std::atomic<bool> stop{false};
  std::thread serving(
      [&] { server.Run(-1, [&stop] { return !stop.load(); }); });

  const std::string page = FetchSecure("GET / HTTP/1.1\r\nHost: d\r\n\r\n");
  EXPECT_NE(page.find("200"), std::string::npos) << page;
  EXPECT_NE(page.find("<p>hello</p>"), std::string::npos) << page;
  // The page is fetched afresh each time; a file named by its hash is kept.
  EXPECT_EQ(page.find("Cache-Control"), std::string::npos) << page;
  const std::string script =
      FetchSecure("GET /main.0630aa65da56f73b.js HTTP/1.1\r\nHost: d\r\n\r\n");
  EXPECT_NE(script.find("max-age=31536000, immutable"), std::string::npos)
      << script;

  const std::string moved =
      FetchPlain("GET /a?b=1 HTTP/1.1\r\nHost: 10.20.0.1:80\r\n\r\n");
  EXPECT_NE(moved.find("307"), std::string::npos) << moved;
  EXPECT_NE(moved.find("Location: https://10.20.0.1:18443/a?b=1\r\n"),
            std::string::npos)
      << moved;

  const std::string refused = FetchPlain(
      "POST /api/v1/auth/login HTTP/1.1\r\nHost: d\r\n"
      "Content-Length: 2\r\n\r\n{}");
  EXPECT_NE(refused.find("403"), std::string::npos) << refused;

  // A piece of a firmware upload is larger than any other request. Without a
  // session it gets 401, which shows the server took all of it.
  const auto post = [](const std::string& target, std::size_t size) {
    return FetchSecure("POST " + target + " HTTP/1.1\r\nHost: d\r\n" +
                       "Content-Length: " + std::to_string(size) + "\r\n\r\n" +
                       std::string(size, 'x'));
  };
  const std::string piece =
      post("/api/v1/update?offset=0", std::size_t{32} * 1024);
  EXPECT_NE(piece.find("401"), std::string::npos) << piece;
  const std::string large = post("/api/v1/db/set", std::size_t{20} * 1024);
  EXPECT_EQ(large.find("401"), std::string::npos) << large;

  stop = true;
  serving.join();
}

TEST(Https, KeepsItsCertificateUntilRemoved) {
  const std::string directory = Directory("iot-cert-test");
  {
    iot::posix_port::TlsServer tls;
    ASSERT_TRUE(tls.Init(directory));
  }
  const std::string first = FileText(directory + "/tls_cert.der");
  ASSERT_FALSE(first.empty());
  {
    iot::posix_port::TlsServer tls;
    ASSERT_TRUE(tls.Init(directory));
  }
  EXPECT_EQ(FileText(directory + "/tls_cert.der"), first);
  iot::posix_port::RemoveCertificate(directory);
  iot::posix_port::TlsServer tls;
  ASSERT_TRUE(tls.Init(directory));
  EXPECT_NE(FileText(directory + "/tls_cert.der"), first);
}

// Browsers refuse a certificate whose extensions field is empty.
TEST(Https, CertificateHasExtensions) {
  const std::string directory = Directory("iot-extensions-test");
  iot::posix_port::TlsServer tls;
  ASSERT_TRUE(tls.Init(directory));
  const std::string der = FileText(directory + "/tls_cert.der");
  mbedtls_x509_crt cert;
  mbedtls_x509_crt_init(&cert);
  ASSERT_EQ(mbedtls_x509_crt_parse_der(
                &cert, reinterpret_cast<const unsigned char*>(der.data()),
                der.size()),
            0);
  EXPECT_NE(
      mbedtls_x509_crt_has_ext_type(&cert, MBEDTLS_X509_EXT_BASIC_CONSTRAINTS),
      0);
  mbedtls_x509_crt_free(&cert);
}

TEST(Https, NewNamesMakeANewCertificateWithTheSameKey) {
  const std::string directory = Directory("iot-names-test");
  const auto make = [&directory](const std::string& hostname) {
    iot::posix_port::TlsServer tls;
    EXPECT_TRUE(tls.Init(
        directory, iot::mdns::CertificateNames(hostname, "sn1", "aabbcc")));
    return FileText(directory + "/tls_cert.der");
  };
  const std::string first = make("");
  const std::string key = FileText(directory + "/tls_key.der");
  EXPECT_NE(first.find("iot-sn1.local"), std::string::npos);
  EXPECT_EQ(make(""), first);
  const std::string renamed = make("kitchen");
  EXPECT_NE(renamed, first);
  EXPECT_NE(renamed.find("kitchen.local"), std::string::npos);
  EXPECT_EQ(FileText(directory + "/tls_key.der"), key);
}

TEST(Https, CertificateNames) {
  using iot::mdns::CertificateNames;
  using Names = std::vector<std::string>;
  EXPECT_EQ(CertificateNames("", "sn1", "aabbcc"),
            (Names{"iot-sn1", "iot-sn1.local"}));
  EXPECT_EQ(CertificateNames("kitchen", "", "aabbcc"),
            (Names{"iot-aabbcc", "iot-aabbcc.local", "kitchen.local"}));
}

TEST(Https, LocationRefusesOddInput) {
  EXPECT_EQ(HttpsLocation("d.local", 443, "/"), "https://d.local/");
  EXPECT_EQ(HttpsLocation("[fe80::1]:80", 443, "/x"), "https://[fe80::1]/x");
  EXPECT_EQ(HttpsLocation("", 443, "/"), "");
  EXPECT_EQ(HttpsLocation("a/b", 443, "/"), "");
  EXPECT_EQ(HttpsLocation("d", 443, "/\r\nX: 1"), "");
  EXPECT_EQ(HttpsLocation("d", 443, "http://e/"), "");
}

TEST(Https, Settings) {
  iot::DataStore store;
  const std::string directory = Directory("iot-settings-test");
  iot::ConfigService config(&store, directory + "/config.lua");
  iot::SetHttpValidators(&config, false);
  ASSERT_TRUE(config.Load(SCHEMA_PATH));
  EXPECT_FALSE(iot::ReadHttpSettings(config).secure);
  EXPECT_EQ(iot::ReadHttpSettings(config).port, 80);
  EXPECT_EQ(iot::ReadHttpSettings(config).https_port, 443);
  EXPECT_EQ(config.Set({{"http.secure", true}}, iot::Role::kAdmin).status, 400);
  EXPECT_EQ(config.Set({{"http.port", 0}}, iot::Role::kAdmin).status, 400);
  EXPECT_EQ(config.Set({{"http.port", 8080}}, iot::Role::kAdmin).status, 202);
  EXPECT_EQ(iot::ReadHttpSettings(config).port, 8080);
}

}  // namespace
