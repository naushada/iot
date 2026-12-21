#include "stats.h"

#include <map>
#include <mutex>
#include <nlohmann/json.hpp>

namespace iot {
namespace {

// A counter, a reading or a note; `text` says which.
struct Value {
  std::int64_t number{0};
  std::string text;
  bool is_text{false};
};

struct Table {
  std::mutex mutex;
  std::map<std::string, Value> values;
};

Table& TheTable() {
  static Table table;
  return table;
}

// A note is capped so a long error text cannot grow the table.
constexpr std::size_t kMaxNote = 120;
// Names are fixed in code; the cap only guards against a runaway caller.
constexpr std::size_t kMaxEntries = 96;

}  // namespace

void StatAdd(const std::string& name, std::int64_t by) {
  Table& table = TheTable();
  const std::lock_guard<std::mutex> lock(table.mutex);
  if (table.values.size() >= kMaxEntries && !table.values.count(name)) return;
  Value& value = table.values[name];
  value.number = value.is_text ? by : value.number + by;
  value.is_text = false;
  value.text.clear();
}

void StatSet(const std::string& name, std::int64_t value) {
  Table& table = TheTable();
  const std::lock_guard<std::mutex> lock(table.mutex);
  if (table.values.size() >= kMaxEntries && !table.values.count(name)) return;
  table.values[name] = Value{value, std::string(), false};
}

void StatNote(const std::string& name, const std::string& text) {
  Table& table = TheTable();
  const std::lock_guard<std::mutex> lock(table.mutex);
  if (table.values.size() >= kMaxEntries && !table.values.count(name)) return;
  table.values[name] = Value{0, text.substr(0, kMaxNote), true};
}

std::string StatsJson() {
  Table& table = TheTable();
  const std::lock_guard<std::mutex> lock(table.mutex);
  nlohmann::json out = nlohmann::json::object();
  for (const auto& [name, value] : table.values) {
    if (value.is_text) {
      out[name] = value.text;
    } else {
      out[name] = value.number;
    }
  }
  return out.dump();
}

void StatsClear() {
  Table& table = TheTable();
  const std::lock_guard<std::mutex> lock(table.mutex);
  table.values.clear();
}

}  // namespace iot
