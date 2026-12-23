/// @file
/// @brief The socket side of the multicast DNS responder, on lwIP and Linux.
#ifndef ESP32_PORTS_POSIX_MDNS_SERVER_H_
#define ESP32_PORTS_POSIX_MDNS_SERVER_H_

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "responder.h"

namespace iot::posix_port {

/// @brief An interface to answer on; both in network byte order.
struct Interface {
  std::uint32_t address{0};  ///< Our IPv4 address there.
  std::uint32_t mask{0};     ///< Its netmask.

  /// @brief Compares every field.
  /// @param other The one to compare with.
  /// @return True if they are the same.
  bool operator==(const Interface& other) const {
    return address == other.address && mask == other.mask;
  }
};

/// @brief Answers on 224.0.0.251:5353. Not thread safe.
class MdnsServer {
 public:
  MdnsServer() = default;
  ~MdnsServer();
  MdnsServer(const MdnsServer&) = delete;
  MdnsServer& operator=(const MdnsServer&) = delete;

  /// @brief Says where to answer and as whom. A change withdraws the old
  /// records and announces the new ones; call as often as convenient.
  /// @param interfaces Those to serve; empty to stay silent.
  /// @param identity Host and services.
  /// @param now Present time.
  void Update(const std::vector<Interface>& interfaces,
              const mdns::Identity& identity,
              std::chrono::steady_clock::time_point now);

  /// @brief Answers what has arrived and sends a due announcement. Returns at
  /// once.
  /// @param now Present time.
  void Poll(std::chrono::steady_clock::time_point now);

 private:
  bool Open();
  void Close();
  void Announce(bool goodbye);
  void Multicast(const Interface& interface,
                 const std::vector<std::uint8_t>& packet) const;

  // Puts a line in the device log, unless it repeats the last one.
  void Note(const std::string& line);

  int fd_{-1};
  std::string last_note_;
  std::vector<Interface> interfaces_;
  mdns::Identity identity_;
  int announces_left_{0};
  std::chrono::steady_clock::time_point next_announce_{};
  std::chrono::steady_clock::time_point retry_at_{};
};

}  // namespace iot::posix_port

#endif  // ESP32_PORTS_POSIX_MDNS_SERVER_H_
