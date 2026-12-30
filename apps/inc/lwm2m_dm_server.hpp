#ifndef __lwm2m_dm_server_hpp__
#define __lwm2m_dm_server_hpp__

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

/**
 * @file lwm2m_dm_server.hpp
 * @brief Device Management & Service Enablement — server-side request builders.
 *
 * L5 deliverable per RDD REQ-DM-009. Pure functions that emit CoAP bytes
 * addressed to a registered client. The caller looks up the peer in
 * `ClientRegistry` and ships the bytes via `UDPAdapter::tx`.
 */

namespace lwm2m { namespace dmsrv {

/// Encodes the four-segment URI shape every builder shares.
/// `iid`, `rid`, `riid` of -1 are omitted.
std::string build_uri(std::uint32_t oid,
                      std::int32_t iid = -1,
                      std::int32_t rid = -1,
                      std::int32_t riid = -1);

/// GET /{path} [Accept: cf]. `acceptCf` of -1 omits the Accept option.
std::string build_read(std::uint16_t messageId,
                       const std::string& token,
                       std::uint32_t oid,
                       std::int32_t iid,
                       std::int32_t rid,
                       std::int32_t acceptCf);

/// GET /{path} with Observe: 0 — the device answers and then notifies, both
/// carrying `token`.
std::string build_observe(std::uint16_t messageId,
                          const std::string& token,
                          std::uint32_t oid,
                          std::int32_t iid,
                          std::int32_t rid);

/// GET /{path} + Accept: application/link-format. Convenience wrapper.
std::string build_discover(std::uint16_t messageId,
                           const std::string& token,
                           std::uint32_t oid,
                           std::int32_t iid,
                           std::int32_t rid);

/// PUT /{path} (replace) or POST /{path} (partial). Caller picks the
/// content-format that matches the payload (TLV / plain text / opaque /
/// SenML CBOR…).
std::string build_write(std::uint16_t messageId,
                        const std::string& token,
                        std::uint32_t oid,
                        std::int32_t iid,
                        std::int32_t rid,
                        std::uint16_t cf,
                        const std::string& payload,
                        bool partial);

/// POST /{oid} with a TLV payload describing the new instance.
std::string build_create(std::uint16_t messageId,
                         const std::string& token,
                         std::uint32_t oid,
                         const std::string& tlvPayload);

/// DELETE /{path}.
std::string build_delete(std::uint16_t messageId,
                         const std::string& token,
                         std::uint32_t oid,
                         std::int32_t iid);

/// POST /{path} with optional argument payload.
std::string build_execute(std::uint16_t messageId,
                          const std::string& token,
                          std::uint32_t oid,
                          std::int32_t iid,
                          std::int32_t rid,
                          const std::string& args);

/// Write-Attributes — PUT /{path}?pmin=…&pmax=… with no payload.
/// Each pointer is optional (nullptr means "leave attribute unset").
struct AttributeUpdate {
    const std::uint32_t* pmin{nullptr};
    const std::uint32_t* pmax{nullptr};
    const double*        gt{nullptr};
    const double*        lt{nullptr};
    const double*        st{nullptr};
};

std::string build_write_attributes(std::uint16_t messageId,
                                   const std::string& token,
                                   std::uint32_t oid,
                                   std::int32_t iid,
                                   std::int32_t rid,
                                   const AttributeUpdate& upd);

// ── Custom credential-provisioning object (OID 2048) ────────────────────
// The cloud pushes the VPN client cert family to the device's Object 2048
// (apps/src/lwm2m_object_cert.cpp): one instance per artifact, RID 1 the
// opaque data, RID 3 (instance 0) the Apply execute.
constexpr std::uint32_t kCredObjectOid = 2048;
constexpr std::uint32_t kCredInstCa    = 0;   ///< instance 0, Type="ca"
constexpr std::uint32_t kCredInstCert  = 1;   ///< instance 1, Type="cert"
constexpr std::uint32_t kCredInstKey   = 2;   ///< instance 2, Type="key"
constexpr std::uint32_t kCredRidData   = 1;   ///< RID 1 Certificate Data (opaque, W)
constexpr std::uint32_t kCredRidApply  = 3;   ///< RID 3 Apply (Execute)
// VPN server endpoint, written on instance 0 alongside the cert family so the
// device knows *where* the just-delivered cert lets it connect. The device
// materialises these into vpn.remote.{host,port,proto} at Apply time, making
// the device tunnel config fully cloud-provisioned (no docker-compose seed).
constexpr std::uint32_t kCredRidVpnHost  = 5; ///< RID 5 VPN remote host  (string, W)
constexpr std::uint32_t kCredRidVpnPort  = 6; ///< RID 6 VPN remote port  (string, W)
constexpr std::uint32_t kCredRidVpnProto = 7; ///< RID 7 VPN remote proto (string, W)

/// Build the server→device push sequence for a VPN cert family over Object
/// 2048. Each artifact (CA/cert/key) is zipped + chunked (see
/// lwm2m_cert_chunk.hpp) into one or more opaque WRITEs to /2048/{0,1,2}/1 —
/// large PEMs exceed a single DTLS record, so they cannot be sent whole — then
/// an EXECUTE of Apply /2048/0/3 commits the family. Every frame draws a fresh
/// id from `next_msgid` and carries `token`; ship them to the client's peer in
/// order via UDPAdapter::send_async. Returns the frames in send order.
///
/// `vpn_host` is the cloud's public host (parsed by the caller from
/// cloud.dm.uri), `vpn_port`/`vpn_proto` the openvpn server endpoint (e.g.
/// "1194"/"tcp-client"). When `vpn_host` is non-empty these are emitted as
/// plain-text WRITEs to /2048/0/{5,6,7} before the Apply, so the device's
/// Apply commits the cert family AND the endpoint atomically. Empty `vpn_host`
/// → only the cert family is pushed (back-compat with the cert-only path).
std::vector<std::string> build_cert_push(const std::function<std::uint16_t()>& next_msgid,
                                         const std::string& token,
                                         const std::string& ca_pem,
                                         const std::string& cert_pem,
                                         const std::string& key_pem,
                                         const std::string& vpn_host  = "",
                                         const std::string& vpn_port  = "",
                                         const std::string& vpn_proto = "");

}} // namespace lwm2m::dmsrv

#endif /*__lwm2m_dm_server_hpp__*/
