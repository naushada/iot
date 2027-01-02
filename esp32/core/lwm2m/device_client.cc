#include "device_client.h"

#include <array>
#include <cstdint>
#include <ctime>
#include <functional>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <utility>

#include "identity.h"
#include "log.h"
#include "lwm2m_coap_builder.hpp"
#include "stats.h"

namespace iot {
namespace {

namespace coap = ::lwm2m::coap;

constexpr std::chrono::seconds kRetryDelay{10};
constexpr std::chrono::seconds kBootstrapLimit{30};
// Wait for the answer to /bs or Register, doubling with each resend: sent at
// 0, 2, 6 and 14 s, and given up at 30 s.
constexpr std::chrono::seconds kFirstWait{2};
constexpr int kResends = 3;
// Requests whose answers are kept, in case they are sent again.
constexpr std::size_t kRemembered = 8;
// 2024-01-01: a clock before this has not been set by SNTP yet.
constexpr std::chrono::seconds kClockSet{1704067200};

// The wall-clock time as UTC text, for the counters' "last" notes.
std::string UtcNow() {
  const auto now = std::chrono::system_clock::now();
  if (now.time_since_epoch() < kClockSet) return "clock not set";
  const std::time_t seconds = std::chrono::system_clock::to_time_t(now);
  std::tm parts{};
  gmtime_r(&seconds, &parts);
  std::array<char, 24> text{};
  std::strftime(text.data(), text.size(), "%Y-%m-%dT%H:%M:%SZ", &parts);
  return text.data();
}

// Counts one event against "bs" or "dm".
void Count(const char* server, const char* what) {
  StatAdd(std::string("lwm2m.") + server + "." + what);
}

// Adds a read-only string resource to instance 0 of an object.
void AddReadOnly(lwm2m::ObjectStore* store, std::uint32_t oid,
                 const std::string& name, std::uint32_t rid,
                 std::function<std::string()> read) {
  if (!store->has(oid)) {
    lwm2m::ObjectDescriptor descriptor;
    descriptor.oid = oid;
    descriptor.name = name;
    descriptor.urn = "urn:oma:lwm2m:oma:" + std::to_string(oid);
    descriptor.instances[0].iid = 0;
    store->add_object(descriptor);
  }
  lwm2m::Resource resource;
  resource.rid = rid;
  resource.type = lwm2m::ResourceType::String;
  resource.ops = lwm2m::Operations::R;
  resource.read = std::move(read);
  store->find(oid, 0)->resources[rid] = std::move(resource);
}

}  // namespace

DeviceClient::DeviceClient(DeviceConfig config, SecureChannel* channel,
                           StateSink sink, Relay* relay,
                           ota::CloudUpdate* update)
    : config_(std::move(config)),
      channel_(channel),
      sink_(std::move(sink)),
      store_(std::make_shared<lwm2m::ObjectStore>()) {
  std::random_device random;
  message_id_ = static_cast<std::uint16_t>(random());

  AddReadOnly(store_.get(), 3, "Device", 3, [this] { return config_.version; });
  AddReadOnly(store_.get(), 4, "Connectivity Monitoring", 4,
              [this] { return config_.lan_ip; });
  if (relay != nullptr) AddRelayObject(relay);
  update_ = update;
  if (update != nullptr) AddFirmwareObject(update);
  dm_ = std::make_shared<lwm2m::DmClient>(store_);
}

// Object 33001, Relay: resource 0 Open (execute, the token), 1 State (read).
void DeviceClient::AddRelayObject(Relay* relay) {
  constexpr std::uint32_t kObject = 33001;
  AddReadOnly(store_.get(), kObject, "Relay", 1,
              [relay] { return relay->State(); });
  lwm2m::Resource open;
  open.rid = 0;
  open.ops = lwm2m::Operations::E;
  open.execute = [this, relay](const std::string& token) {
    // Only the server this board is registered with says where.
    const auto uri = ParseCoapsUri(dm_uri_);
    const bool accepted =
        uri && relay->Open({uri->host, config_.serial, token});
    Log(accepted ? "relay: asked to connect" : "relay: request refused");
    return accepted ? 0 : 1;
  };
  store_->find(kObject, 0)->resources[0] = std::move(open);
}

// Object 5, Firmware Update: 1 Package URI, 2 Update, 3 State, 5 Update Result,
// 26 the reason in words and 27 the download's progress (the cloud's own).
void DeviceClient::AddFirmwareObject(ota::CloudUpdate* update) {
  constexpr std::uint32_t kObject = 5;
  const std::string name = "Firmware Update";
  AddReadOnly(store_.get(), kObject, name, 3, [update] {
    return std::to_string(static_cast<int>(update->GetState()));
  });
  AddReadOnly(store_.get(), kObject, name, 5, [update] {
    return std::to_string(static_cast<int>(update->GetOutcome()));
  });
  AddReadOnly(store_.get(), kObject, name, 26,
              [update] { return update->Reason(); });
  AddReadOnly(store_.get(), kObject, name, 27,
              [update] { return update->Progress(); });
  lwm2m::Resource uri;
  uri.rid = 1;
  uri.type = lwm2m::ResourceType::String;
  uri.ops = lwm2m::Operations::W;
  uri.write = [update](const std::string& value) {
    return update->SetUri(value) ? 0 : 1;
  };
  store_->find(kObject, 0)->resources[1] = std::move(uri);
  lwm2m::Resource run;
  run.rid = 2;
  run.ops = lwm2m::Operations::E;
  run.execute = [update](const std::string&) {
    return update->Start() ? 0 : 1;
  };
  store_->find(kObject, 0)->resources[2] = std::move(run);
}

void DeviceClient::SetState(const std::string& state) {
  if (state == state_) return;
  state_ = state;
  if (sink_) sink_(state);
}

const char* DeviceClient::Server() const {
  return phase_ == Phase::kRegistration ? "dm" : "bs";
}

// Counts the datagrams of the LwM2M exchange; DTLS handshake records are not
// seen here.
bool DeviceClient::Send(const std::string& datagram) {
  if (!channel_->Send(datagram)) return false;
  Count(Server(), "tx");
  StatNote(std::string("lwm2m.") + Server() + ".tx.last", UtcNow());
  return true;
}

// A request under the current message id, which Handle() and RunTimers() watch.
void DeviceClient::SendRequest(std::string datagram) {
  Send(datagram);
  request_ = Request{std::move(datagram), message_id_, 0, std::nullopt};
}

std::string DeviceClient::NextToken() {
  ++message_id_;
  return std::string{static_cast<char>(message_id_ >> 8),
                     static_cast<char>(message_id_ & 0xFF)};
}

void DeviceClient::Fail(TimePoint now, const std::string& why) {
  Log("lwm2m: " + why + "; retrying");
  StatAdd("lwm2m.failures");
  StatNote("lwm2m.last_failure", why);
  // In this phase the device-management session was up.
  if (phase_ == Phase::kRegistration) Count("dm", "lost");
  channel_->Close();
  request_.reset();
  registration_.reset();
  bootstrap_.reset();
  phase_ = Phase::kIdle;
  retry_at_ = now + kRetryDelay;
  SetState("failed");
}

void DeviceClient::StartBootstrap(TimePoint now) {
  SetState("bootstrapping");
  const auto uri = ParseCoapsUri(config_.bs_uri);
  if (!uri) return Fail(now, "bootstrap URI must be coaps://host:port");
  const std::string identity = config_.bs_identity.empty()
                                   ? BsIdentity(config_.serial)
                                   : config_.bs_identity;
  Log("lwm2m: bootstrap to " + uri->host + ":" + std::to_string(uri->port) +
      ", PSK identity " + identity);
  Count("bs", "attempts");
  if (!channel_->Connect(uri->host, uri->port, identity, config_.bs_psk)) {
    Count("bs", "handshake.fail");
    return Fail(now, "no DTLS session with the bootstrap server");
  }
  Log("dtls: bootstrap session up");

  bootstrap_ = std::make_unique<lwm2m::bootstrap::Client>(
      config_.serial, store_, std::make_shared<DTLSAdapter>());
  bootstrap_->on_done([this](const lwm2m::bootstrap::StagingBuffer& committed) {
    for (const auto& security : committed.security) {
      if (security.isBootstrapServer || security.securityMode != 0) {
        continue;  // Only the PSK device-management account.
      }
      dm_uri_ = security.serverUri;
      dm_identity_ = security.identity;
      // The cloud writes resource 5 as hex text, not as raw key bytes.
      dm_key_ = HexToBytes(security.secretKey).value_or("");
    }
    for (const auto& server : committed.server) {
      lifetime_ = std::chrono::seconds(server.lifetime);
      binding_ = server.binding;
    }
    Log("lwm2m: bootstrap pushed DM " + dm_uri_ + ", PSK identity " +
        dm_identity_ + ", lifetime " + std::to_string(lifetime_.count()) +
        " s, binding " + binding_);
    bootstrapped_ = true;
    Count("bs", "ok");
  });
  bootstrapped_ = false;
  phase_ = Phase::kBootstrap;
  deadline_ = now + kBootstrapLimit;
  const std::string token = NextToken();
  SendRequest(bootstrap_->build_bs_request(message_id_, token));
}

void DeviceClient::StartRegistration(TimePoint now) {
  answered_.clear();  // Another server counts its message ids its own way.
  request_.reset();
  SetState("bootstrapped");
  bootstrap_.reset();
  const auto uri = ParseCoapsUri(dm_uri_);
  if (!uri || dm_identity_.empty() || dm_key_.empty()) {
    return Fail(now, "bootstrap delivered no usable server account");
  }

  SetState("dm-connecting");
  Log("lwm2m: DM connect to " + uri->host + ":" + std::to_string(uri->port) +
      ", PSK identity " + dm_identity_);
  Count("dm", "attempts");
  if (!channel_->Connect(uri->host, uri->port, dm_identity_, dm_key_)) {
    Count("dm", "handshake.fail");
    return Fail(now, "no DTLS session with the device-management server");
  }
  Log("dtls: DM session up");
  SetState("dm-connected");

  lwm2m::ClientConfig client;
  client.endpoint = config_.serial;
  client.lifetime = static_cast<std::uint32_t>(lifetime_.count());
  client.binding = binding_;
  client.keepaliveSeconds =
      static_cast<std::uint32_t>(config_.keepalive.count());
  registration_ = std::make_unique<lwm2m::RegistrationClient>(client, *store_);
  phase_ = Phase::kRegistration;
  next_ping_ = now + std::chrono::seconds(registration_->keepalive_seconds());
  const std::string token = NextToken();
  SendRequest(registration_->build_register_request(message_id_, token));
}

void DeviceClient::SendUpdate() {
  Log("lwm2m: registration update sent");
  StatAdd("lwm2m.updates");
  const std::string token = NextToken();
  Send(registration_->build_update_request(message_id_, token, false));
}

void DeviceClient::Handle(const std::string& datagram) {
  Count(Server(), "rx");
  StatNote(std::string("lwm2m.") + Server() + ".rx.last", UtcNow());
  CoAPAdapter::CoAPMessage message;
  if (!coap_.parseRequest(datagram, message)) return;
  const auto code = message.coapheader.code;
  const auto type = message.coapheader.type;

  if (code == 0) {  // Ping or reset.
    if (type == coap::TYPE_CON) {
      std::ostringstream reset;
      coap::emit_header(reset, message.coapheader.msgid, "", 0, coap::TYPE_RST);
      Send(reset.str());
    }
    return;
  }
  if (type == coap::TYPE_ACK && request_ &&
      message.coapheader.msgid == request_->id) {
    request_.reset();
  }

  if (phase_ == Phase::kBootstrap && bootstrap_) {
    const std::string reply = bootstrap_->handle_bs_traffic(message, coap_);
    if (!reply.empty()) Send(reply);
    return;
  }
  if (phase_ != Phase::kRegistration || !registration_) return;

  if ((code >> 5) != 0 || type == coap::TYPE_ACK) {  // A response.
    registration_->on_response(message, coap_);
    return;
  }
  // A request resent because its answer was lost gets the same answer and is
  // not carried out again (RFC 7252 section 4.5).
  const std::uint16_t msgid = message.coapheader.msgid;
  for (const auto& [seen, answer] : answered_) {
    if (seen == msgid) {
      if (!answer.empty()) Send(answer);
      return;
    }
  }
  const auto outcome = dm_->handle(message, coap_);
  answered_.emplace_back(msgid, outcome.response);
  if (answered_.size() > kRemembered) answered_.pop_front();
  if (!outcome.response.empty()) Send(outcome.response);
}

void DeviceClient::RunTimers(TimePoint now) {
  if (request_ && !(phase_ == Phase::kBootstrap && bootstrapped_)) {
    if (!request_->next) request_->next = now + kFirstWait;
    if (now >= *request_->next) {
      if (request_->resends < kResends) {
        ++request_->resends;
        request_->next = now + kFirstWait * (1 << request_->resends);
        Send(request_->datagram);
      } else if (phase_ == Phase::kRegistration) {
        return Fail(now, "server stopped answering");
      } else {
        request_.reset();  // The bootstrap limit below ends it.
      }
    }
    // Registration has nothing else to do until it is answered.
    if (phase_ == Phase::kRegistration) return;
  }
  if (phase_ == Phase::kBootstrap) {
    if (bootstrapped_) return StartRegistration(now);
    if (now >= deadline_) {
      Count("bs", "timeouts");
      return Fail(now, "bootstrap timed out");
    }
    return;
  }
  if (phase_ != Phase::kRegistration) return;

  if (registration_->state() == lwm2m::RegistrationState::Failed) {
    return Fail(now, "server refused the registration");
  }
  if (registration_->state() == lwm2m::RegistrationState::Registered) {
    if (state_ != "registered") {
      StatAdd("lwm2m.registrations");
      Count("dm", "ok");
      Log("lwm2m: registered as " + config_.serial + ", lifetime " +
          std::to_string(lifetime_.count()) + " s");
    }
    SetState("registered");
  }

  NotifyProgress(now);

  using AckRecovery = lwm2m::RegistrationClient::AckRecovery;
  switch (registration_->check_ack_timeout(now)) {
    case AckRecovery::ReRegister:
      return Fail(now, "server stopped answering");
    case AckRecovery::RetransmitUpdate:
      return SendUpdate();
    case AckRecovery::None:
      break;
  }
  if (registration_->should_send_update(now)) {
    SendUpdate();
  } else if (registration_->keepalive_seconds() > 0 && now >= next_ping_) {
    next_ping_ = now + std::chrono::seconds(registration_->keepalive_seconds());
    Send(lwm2m::RegistrationClient::build_keepalive_ping(++message_id_));
  }
}

// Tells whoever observes /5/0/27 how the download is doing. These also keep the
// NAT open while the download runs.
void DeviceClient::NotifyProgress(TimePoint now) {
  constexpr auto kEvery = std::chrono::seconds(2);
  if (update_ == nullptr || now < next_progress_) return;
  const std::string progress = update_->Progress();
  if (progress == progress_) return;
  progress_ = progress;
  next_progress_ = now + kEvery;
  for (const auto& frame : dm_->on_resource_changed(5, 0, 27, progress)) {
    Send(frame);
  }
}

void DeviceClient::Poll(TimePoint now, std::chrono::milliseconds wait) {
  if (phase_ == Phase::kIdle) {
    if (now >= retry_at_) StartBootstrap(now);
    return;
  }
  if (const auto datagram = channel_->Receive(wait)) Handle(*datagram);
  if (!channel_->IsOpen()) return Fail(now, "DTLS session closed");
  RunTimers(now);
}

}  // namespace iot
