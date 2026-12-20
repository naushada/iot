/// @file
/// @brief Stand-in for apps/inc/dtls_adapter.hpp. The shared bootstrap client
/// only hands it credentials; DTLS itself is mbedTLS (core/net), driven from
/// the committed bootstrap data.
#ifndef ESP32_CORE_COMPAT_DTLS_ADAPTER_H_
#define ESP32_CORE_COMPAT_DTLS_ADAPTER_H_
// Claims the real header's guard so that it expands to nothing.
#define __dtls_adapter_hpp__  // NOLINT(bugprone-reserved-identifier)

#include <string>

// NOLINTBEGIN(readability-identifier-naming)

/// @brief Accepts and ignores PSK credentials.
class DTLSAdapter {
 public:
  /// @brief Does nothing; present because the shared code calls it.
  /// @param identity PSK identity.
  /// @param secret PSK bytes.
  void add_credential(const std::string& identity, const std::string& secret) {
    static_cast<void>(identity);
    static_cast<void>(secret);
  }
};

// NOLINTEND(readability-identifier-naming)

#endif  // ESP32_CORE_COMPAT_DTLS_ADAPTER_H_
