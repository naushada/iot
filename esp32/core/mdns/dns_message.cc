#include "dns_message.h"

#include <string>
#include <utility>
#include <vector>

namespace iot::mdns {
namespace {

constexpr std::uint16_t kClassIn = 1;
constexpr std::uint16_t kFlushBit = 0x8000;
constexpr std::size_t kHeader = 12;
constexpr std::size_t kMaxName = 253;
constexpr std::size_t kMaxLabel = 63;
constexpr int kMaxQuestions = 32;
constexpr int kMaxPointers = 16;

void Put16(std::vector<std::uint8_t>* out, std::uint16_t value) {
  out->push_back(static_cast<std::uint8_t>(value >> 8));
  out->push_back(static_cast<std::uint8_t>(value & 0xFF));
}

std::uint16_t Get16(std::span<const std::uint8_t> data, std::size_t at) {
  return static_cast<std::uint16_t>((data[at] << 8) | data[at + 1]);
}

// Reads a possibly compressed name at *at and moves *at past it, in lower
// case. Pointers must go backwards, which rules out loops.
bool ReadName(std::span<const std::uint8_t> data, std::size_t* at,
              std::string* name) {
  std::size_t here = *at;
  bool jumped = false;
  int pointers = 0;
  for (;;) {
    if (here >= data.size()) return false;
    const std::uint8_t length = data[here];
    if ((length & 0xC0) == 0xC0) {
      if (here + 1 >= data.size() || ++pointers > kMaxPointers) return false;
      const std::size_t target =
          (static_cast<std::size_t>(length & 0x3F) << 8) | data[here + 1];
      if (!jumped) *at = here + 2;
      jumped = true;
      if (target >= here) return false;
      here = target;
      continue;
    }
    if ((length & 0xC0) != 0) return false;
    ++here;
    if (length == 0) break;
    if (here + length > data.size()) return false;
    if (!name->empty()) name->push_back('.');
    for (std::size_t i = 0; i < length; ++i) {
      const char c = static_cast<char>(data[here + i]);
      name->push_back(c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a')
                                           : c);
    }
    if (name->size() > kMaxName) return false;
    here += length;
  }
  if (!jumped) *at = here;
  return true;
}

bool PutRecord(std::vector<std::uint8_t>* out, const Record& record) {
  const auto name = EncodeName(record.name);
  if (name.empty() || record.rdata.size() > kMaxPacket) return false;
  out->insert(out->end(), name.begin(), name.end());
  Put16(out, static_cast<std::uint16_t>(record.type));
  Put16(out, record.flush ? kClassIn | kFlushBit : kClassIn);
  Put16(out, static_cast<std::uint16_t>(record.ttl >> 16));
  Put16(out, static_cast<std::uint16_t>(record.ttl & 0xFFFF));
  Put16(out, static_cast<std::uint16_t>(record.rdata.size()));
  out->insert(out->end(), record.rdata.begin(), record.rdata.end());
  return true;
}

}  // namespace

std::vector<std::uint8_t> EncodeName(const std::string& name) {
  std::vector<std::uint8_t> out;
  if (name.size() > kMaxName) return out;
  std::size_t start = 0;
  while (start < name.size()) {
    auto dot = name.find('.', start);
    if (dot == std::string::npos) dot = name.size();
    const auto length = dot - start;
    if (length == 0 || length > kMaxLabel) return {};
    out.push_back(static_cast<std::uint8_t>(length));
    out.insert(out.end(), name.begin() + static_cast<std::ptrdiff_t>(start),
               name.begin() + static_cast<std::ptrdiff_t>(dot));
    start = dot + 1;
  }
  out.push_back(0);
  return out;
}

std::optional<Query> DecodeQuery(std::span<const std::uint8_t> data) {
  if (data.size() < kHeader || data.size() > kMaxPacket) return std::nullopt;
  // QR and opcode all zero: a standard query.
  if ((Get16(data, 2) & 0xF800) != 0) return std::nullopt;
  const int count = Get16(data, 4);
  if (count > kMaxQuestions) return std::nullopt;
  Query query;
  query.id = Get16(data, 0);
  std::size_t at = kHeader;
  for (int i = 0; i < count; ++i) {
    Question question;
    if (!ReadName(data, &at, &question.name) || at + 4 > data.size()) {
      return std::nullopt;
    }
    question.type = static_cast<Type>(Get16(data, at));
    at += 4;  // The class, with its "unicast reply wanted" bit, is not used.
    query.questions.push_back(std::move(question));
  }
  return query;
}

std::vector<std::uint8_t> EncodeResponse(
    std::uint16_t id, const std::vector<Question>& questions,
    const std::vector<Record>& answers, const std::vector<Record>& additional) {
  std::vector<std::uint8_t> out;
  Put16(&out, id);
  Put16(&out, 0x8400);  // A response, authoritative.
  Put16(&out, static_cast<std::uint16_t>(questions.size()));
  Put16(&out, static_cast<std::uint16_t>(answers.size()));
  Put16(&out, 0);
  Put16(&out, static_cast<std::uint16_t>(additional.size()));
  for (const auto& question : questions) {
    const auto name = EncodeName(question.name);
    if (name.empty()) return {};
    out.insert(out.end(), name.begin(), name.end());
    Put16(&out, static_cast<std::uint16_t>(question.type));
    Put16(&out, kClassIn);
  }
  for (const auto& record : answers) {
    if (!PutRecord(&out, record)) return {};
  }
  for (const auto& record : additional) {
    if (!PutRecord(&out, record)) return {};
  }
  if (out.size() > kMaxPacket) return {};
  return out;
}

}  // namespace iot::mdns
