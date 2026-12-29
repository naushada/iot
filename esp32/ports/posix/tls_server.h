/// @file
/// @brief TLS 1.2 for the web server, with the device's own self-signed
/// certificate. Built into the ESP32-S3 firmware and the Linux emulation.
#ifndef ESP32_PORTS_POSIX_TLS_SERVER_H_
#define ESP32_PORTS_POSIX_TLS_SERVER_H_

#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/pk.h>
#include <mbedtls/ssl.h>
#include <mbedtls/ssl_ticket.h>
#include <mbedtls/x509_crt.h>

#include <memory>
#include <string>
#include <vector>

#include "stream.h"

namespace iot::posix_port {

/// @brief Holds the key, the certificate and the settings all sessions share.
/// Not thread safe: use it from the web server's thread.
class TlsServer {
 public:
  TlsServer();
  ~TlsServer();
  TlsServer(const TlsServer&) = delete;
  TlsServer& operator=(const TlsServer&) = delete;

  /// @brief Loads the certificate, or makes and saves one if there is none or
  /// the saved one does not carry these names. The key is kept.
  /// @param directory Holds tls_key.der and tls_cert.der.
  /// @param names DNS names for the certificate; the first is also its common
  /// name. Not empty.
  /// @return False if TLS cannot be set up.
  bool Init(const std::string& directory,
            const std::vector<std::string>& names = {"iot-device"});

  /// @brief Starts a session on a socket, which becomes non-blocking. The
  /// handshake runs inside the first calls of Read().
  /// @param fd An accepted socket, closed by the caller.
  /// @return The stream, or null if there is no memory for it.
  std::unique_ptr<Stream> Accept(int fd);

 private:
  bool Load(const std::string& directory,
            const std::vector<std::string>& names);
  bool Generate(const std::string& directory,
                const std::vector<std::string>& names);
  bool LoadKey(const std::string& directory);
  bool HasNames(const std::vector<std::string>& names) const;

  mbedtls_entropy_context entropy_;
  mbedtls_ctr_drbg_context random_;
  mbedtls_pk_context key_;
  mbedtls_x509_crt cert_;
  mbedtls_ssl_config config_;
  mbedtls_ssl_ticket_context tickets_;
};

/// @brief Removes the saved key and certificate, so new ones are made.
/// @param directory The directory given to Init().
void RemoveCertificate(const std::string& directory);

}  // namespace iot::posix_port

#endif  // ESP32_PORTS_POSIX_TLS_SERVER_H_
