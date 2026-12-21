/// @file
/// @brief Counters and last-error notes that let a device be diagnosed without
/// a log: how often something failed, and why it failed last.
#ifndef ESP32_CORE_STORE_STATS_H_
#define ESP32_CORE_STORE_STATS_H_

#include <cstdint>
#include <string>

namespace iot {

/// @brief Adds to a counter. Thread-safe.
/// @param name Dotted name, "<area>.<what>" (for example
/// "dtls.handshake.fail").
/// @param by Amount to add.
void StatAdd(const std::string& name, std::int64_t by = 1);

/// @brief Sets a reading (a gauge such as free heap). Thread-safe.
/// @param name Dotted name.
/// @param value The current value.
void StatSet(const std::string& name, std::int64_t value);

/// @brief Records the latest reason for something, replacing the last one.
/// Thread-safe.
/// @param name Dotted name, by convention ending in ".last".
/// @param text Short reason; never a secret.
void StatNote(const std::string& name, const std::string& text);

/// @brief Reads everything recorded.
/// @return A flat JSON object: every counter, reading and note by name.
std::string StatsJson();

/// @brief Forgets everything; for tests.
void StatsClear();

}  // namespace iot

#endif  // ESP32_CORE_STORE_STATS_H_
