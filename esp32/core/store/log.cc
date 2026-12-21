#include "log.h"

#include <cstddef>
#include <cstdio>
#include <deque>
#include <mutex>
#include <string>

namespace iot {
namespace {

constexpr std::size_t kMaxLines = 100;

struct Ring {
  std::mutex mutex;
  std::deque<std::string> lines;
};

Ring& TheRing() {
  static Ring ring;
  return ring;
}

}  // namespace

void Log(const std::string& line) {
  Ring& ring = TheRing();
  const std::lock_guard<std::mutex> lock(ring.mutex);
  ring.lines.push_back(line);
  if (ring.lines.size() > kMaxLines) ring.lines.pop_front();
  static_cast<void>(std::fprintf(stderr, "%s\n", line.c_str()));
}

std::string RecentLog() {
  Ring& ring = TheRing();
  const std::lock_guard<std::mutex> lock(ring.mutex);
  std::string out;
  for (const auto& line : ring.lines) out += line + '\n';
  return out;
}

}  // namespace iot
