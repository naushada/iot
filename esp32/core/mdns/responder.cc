#include "responder.h"

#include <algorithm>
#include <string>
#include <vector>

namespace iot::mdns {
namespace {

// RFC 6762 section 10: short for records naming the host, long for others.
constexpr std::uint32_t kHostTtl = 120;
constexpr std::uint32_t kOtherTtl = 4500;
constexpr std::uint32_t kLegacyTtl = 10;
constexpr char kEnumeration[] = "_services._dns-sd._udp.local";
constexpr std::size_t kMaxLabel = 63;

std::string HostName(const Identity& identity) {
  return identity.host + ".local";
}

std::string TypeName(const Service& service) { return service.type + ".local"; }

std::string InstanceName(const Identity& identity, const Service& service) {
  return identity.host + "." + TypeName(service);
}

Record Address(const Identity& identity, std::uint32_t address) {
  return {HostName(identity),
          Type::kA,
          kHostTtl,
          true,
          {static_cast<std::uint8_t>(address >> 24),
           static_cast<std::uint8_t>(address >> 16),
           static_cast<std::uint8_t>(address >> 8),
           static_cast<std::uint8_t>(address)}};
}

// Says the host name has an A record and nothing else, so that an asker for
// AAAA does not wait for one (RFC 6762 section 6.1).
Record OnlyAddress(const Identity& identity) {
  auto rdata = EncodeName(HostName(identity));
  // Type bitmap: window 0, one byte, the bit of type 1 (A).
  rdata.insert(rdata.end(), {0, 1, 0x40});
  return {HostName(identity), Type::kNsec, kHostTtl, true, rdata};
}

Record Pointer(const std::string& name, const std::string& target) {
  return {name, Type::kPtr, kOtherTtl, false, EncodeName(target)};
}

Record Location(const Identity& identity, const Service& service) {
  std::vector<std::uint8_t> rdata = {
      0,
      0,
      0,
      0,  // Priority, weight.
      static_cast<std::uint8_t>(service.port >> 8),
      static_cast<std::uint8_t>(service.port)};
  const auto target = EncodeName(HostName(identity));
  rdata.insert(rdata.end(), target.begin(), target.end());
  return {InstanceName(identity, service), Type::kSrv, kHostTtl, true, rdata};
}

Record Text(const Identity& identity, const Service& service) {
  static constexpr char kPath[] = "path=/";
  std::vector<std::uint8_t> rdata = {sizeof kPath - 1};
  rdata.insert(rdata.end(), kPath, kPath + sizeof kPath - 1);
  return {InstanceName(identity, service), Type::kTxt, kOtherTtl, true, rdata};
}

void Add(std::vector<Record>* list, const Record& record) {
  const auto same = [&record](const Record& other) {
    return other.name == record.name && other.type == record.type &&
           other.rdata == record.rdata;
  };
  if (std::none_of(list->begin(), list->end(), same)) list->push_back(record);
}

bool Is(Type asked, Type type) { return asked == type || asked == Type::kAny; }

std::string TypeText(Type type) {
  switch (type) {
    case Type::kA:
      return "A";
    case Type::kPtr:
      return "PTR";
    case Type::kTxt:
      return "TXT";
    case Type::kAaaa:
      return "AAAA";
    case Type::kSrv:
      return "SRV";
    case Type::kNsec:
      return "NSEC";
    case Type::kAny:
      return "ANY";
  }
  return "type " + std::to_string(static_cast<int>(type));
}

// A name as this file writes one: labels, no compression.
std::string Dotted(const std::vector<std::uint8_t>& name) {
  std::string out;
  for (std::size_t at = 0; at < name.size() && name[at] != 0;
       at += name[at] + 1U) {
    if (!out.empty()) out.push_back('.');
    out.append(name.begin() + static_cast<std::ptrdiff_t>(at + 1),
               name.begin() + static_cast<std::ptrdiff_t>(at + 1 + name[at]));
  }
  return out;
}

// One of our own records, such as "A iot-x.local 10.0.0.1".
std::string Words(const Record& record) {
  std::string out = TypeText(record.type) + " " + record.name;
  if (record.type == Type::kA) {
    out += " " + std::to_string(record.rdata[0]);
    for (int i = 1; i < 4; ++i) out += "." + std::to_string(record.rdata[i]);
  } else if (record.type == Type::kPtr) {
    out += " " + Dotted(record.rdata);
  } else if (record.type == Type::kSrv) {
    out += " port " + std::to_string((record.rdata[4] << 8) | record.rdata[5]);
  } else if (record.type == Type::kNsec) {
    out += " (only A)";
  }
  return out;
}

void Tell(const std::vector<Record>& records, std::string* out) {
  if (out == nullptr) return;
  out->clear();
  for (const auto& record : records) {
    if (!out->empty()) *out += ", ";
    *out += Words(record);
  }
}

}  // namespace

std::vector<std::string> CertificateNames(const std::string& hostname,
                                          const std::string& serial,
                                          const std::string& fallback) {
  const std::string id = HostLabel("", serial, fallback);
  std::vector<std::string> names{id, id + ".local"};
  const std::string host = HostLabel(hostname, serial, fallback);
  if (host != id) names.push_back(host + ".local");
  return names;
}

std::string HostNameError(const std::string& hostname) {
  const auto allowed = [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
  };
  if (hostname.empty() ||
      (hostname.size() <= kMaxLabel && hostname.front() != '-' &&
       hostname.back() != '-' &&
       std::all_of(hostname.begin(), hostname.end(), allowed))) {
    return {};
  }
  return "a host name is 1 to 63 of a-z, 0-9 and -, not at either end";
}

std::string HostLabel(const std::string& hostname, const std::string& serial,
                      const std::string& fallback) {
  if (!hostname.empty()) return hostname;
  std::string label = "iot-";
  for (const char c : serial.empty() ? fallback : serial) {
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
      label.push_back(c);
    } else if (c >= 'A' && c <= 'Z') {
      label.push_back(static_cast<char>(c - 'A' + 'a'));
    } else if (label.back() != '-') {
      label.push_back('-');
    }
  }
  if (label.size() > kMaxLabel) label.resize(kMaxLabel);
  while (label.back() == '-') label.pop_back();
  return label;
}

std::string Questions(std::span<const std::uint8_t> data) {
  std::string out;
  const auto query = DecodeQuery(data);
  if (!query) return out;
  for (const auto& question : query->questions) {
    if (!out.empty()) out += ", ";
    out += TypeText(question.type) + " " + question.name;
  }
  return out;
}

std::vector<std::uint8_t> Answer(const Identity& identity,
                                 std::uint32_t address,
                                 std::span<const std::uint8_t> data,
                                 bool legacy, std::string* sent) {
  const auto query = DecodeQuery(data);
  if (!query) return {};
  std::vector<Record> answers;
  std::vector<Record> additional;
  for (const auto& question : query->questions) {
    if (question.name == HostName(identity)) {
      if (Is(question.type, Type::kA)) {
        Add(&answers, Address(identity, address));
        Add(&additional, OnlyAddress(identity));
      } else {
        Add(&answers, OnlyAddress(identity));
        Add(&additional, Address(identity, address));
      }
      continue;
    }
    for (const auto& service : identity.services) {
      if (question.name == kEnumeration && Is(question.type, Type::kPtr)) {
        Add(&answers, Pointer(kEnumeration, TypeName(service)));
      } else if (question.name == TypeName(service) &&
                 Is(question.type, Type::kPtr)) {
        Add(&answers,
            Pointer(TypeName(service), InstanceName(identity, service)));
        Add(&additional, Location(identity, service));
        Add(&additional, Text(identity, service));
        Add(&additional, Address(identity, address));
      } else if (question.name == InstanceName(identity, service)) {
        if (Is(question.type, Type::kSrv)) {
          Add(&answers, Location(identity, service));
          Add(&additional, Address(identity, address));
        }
        if (Is(question.type, Type::kTxt)) {
          Add(&answers, Text(identity, service));
        }
      }
    }
  }
  if (answers.empty()) return {};
  auto all = answers;
  all.insert(all.end(), additional.begin(), additional.end());
  Tell(all, sent);
  if (!legacy) return EncodeResponse(0, {}, answers, additional);
  // A plain resolver: its id and question back, short lives, no mDNS bits.
  for (auto* list : {&answers, &additional}) {
    for (auto& record : *list) {
      record.ttl = std::min(record.ttl, kLegacyTtl);
      record.flush = false;
    }
  }
  return EncodeResponse(query->id, query->questions, answers, additional);
}

std::vector<std::uint8_t> Announcement(const Identity& identity,
                                       std::uint32_t address, bool goodbye,
                                       std::string* sent) {
  std::vector<Record> records = {Address(identity, address),
                                 OnlyAddress(identity)};
  for (const auto& service : identity.services) {
    records.push_back(
        Pointer(TypeName(service), InstanceName(identity, service)));
    records.push_back(Location(identity, service));
    records.push_back(Text(identity, service));
  }
  if (goodbye) {
    for (auto& record : records) record.ttl = 0;
  }
  Tell(records, sent);
  return EncodeResponse(0, {}, records, {});
}

}  // namespace iot::mdns
