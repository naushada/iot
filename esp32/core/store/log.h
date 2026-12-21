/// @file
/// @brief Recent log lines, kept in RAM for the device UI and echoed to stderr.
#ifndef ESP32_CORE_STORE_LOG_H_
#define ESP32_CORE_STORE_LOG_H_

#include <string>

namespace iot {

/// @brief Records one line. Thread-safe.
/// @param line Text without a newline; never a secret.
void Log(const std::string& line);

/// @brief Returns the retained lines.
/// @return Up to the last 100 lines, oldest first, newline terminated.
std::string RecentLog();

}  // namespace iot

#endif  // ESP32_CORE_STORE_LOG_H_
