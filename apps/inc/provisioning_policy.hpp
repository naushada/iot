#ifndef __iot_provisioning_policy_hpp__
#define __iot_provisioning_policy_hpp__

/// PSK provisioning (tasks E/K/G) — pure decision logic.
///
/// The client wiring in main.cpp is integration-heavy (reactor, DTLS,
/// data-store). To keep the *correctness-critical* decisions testable we
/// factor them out here as pure functions with no I/O, and let main.cpp
/// be thin glue around them.
///
/// See apps/docs/tdd-psk-provisioning.md.

#include <cstdint>
#include <optional>
#include <string>

namespace iot {

/// Task E — resolve the LwM2M endpoint / on-the-wire BS PSK identity
/// from the available sources, in priority order.
struct EndpointResolution {
    std::string endpoint;         ///< effective endpoint ("" → defer registration)
    std::string serial_to_write;  ///< non-empty → client should persist iot.serial (RPi auto-fill)
    bool        ready = false;    ///< endpoint usable now
};

/// Priority: explicit CLI `ep=` > data-store `iot.serial` > RPi
/// auto-detected serial. On non-RPi hardware with no serial yet, returns
/// {ready=false} so the caller defers registration until the installer
/// enters it via device-ui.
EndpointResolution resolve_endpoint(
    const std::string&                cli_ep,
    const std::optional<std::string>& ds_serial,
    bool                              is_rpi,
    const std::string&                detected_serial);

/// Task G — should the client self-exit (→ systemd relaunch) because a
/// watched PSK key changed underneath it? The caller tracks the value it
/// has loaded; self-writes update `loaded` first, so they don't trip
/// this. Only a genuine post-init change (e.g. an engineer editing the
/// PSK via ds-cli in dev-mode) returns true.
bool should_restart_on_psk_change(bool               initialized,
                                  const std::string& loaded,
                                  const std::string& observed);

/// True when `coap_code` is a 4.xx client-error class (upper 3 bits == 4).
/// CoAP encodes the response code as (class<<5)|detail, so 4.03 == 0x83.
bool is_coap_client_error(std::uint8_t coap_code);

/// Task K — should the client fall back to the bootstrap server for fresh
/// DM credentials? Triggers on a DM DTLS auth failure OR an LwM2M
/// registration rejection (4.0x). Cooldown/backoff is the caller's job.
bool should_rebootstrap(bool dm_dtls_failed, bool dm_registration_rejected);

// ── Zero-touch BS PSK resolver (HKDF tier) — tdd-bs-hkdf-zerotouch.md ─────────

/// Cloud BS-server decision for which PSK to present for an incoming DTLS
/// handshake. `credentials_json` is `cloud.endpoint.credentials` (array of
/// {serial, identity, bs.psk.key, dm.psk.id, dm.psk.key}); `presented` is the
/// PSK identity the peer sent; `master_hex` is the unwrapped HKDF master ("" if
/// the zero-touch tier is unconfigured). Resolution order:
///   1. a commissioned row whose sha256(serial)[:32] == presented → its
///      bs.psk.key (the canonical device-ui-provisioned tier); else a row whose
///      formatted identity / dm.psk.id == presented → its bs.psk.key (fallback
///      for a device that presents its DM-style identity at the BS handshake,
///      i.e. iot.bs.psk.override=true — both forms return the same bs.psk.key);
///   2. else, if a master is configured, HKDF-derive from the presented raw
///      serial (zero-touch tier — the device presents its serial verbatim);
///   3. else "" (no match → the handshake fails).
/// Step 2 is intentionally permissive about `presented`: possession of the
/// derived key IS the authentication, so a wrong guess just yields a key the
/// peer cannot match (failed handshake), never an information leak.
std::string resolve_bs_psk(const std::string& credentials_json,
                           const std::string& presented,
                           const std::string& master_hex);

/// Mint-once gate for a stored-DM variant: true when no row in
/// `credentials_json` already covers `serial`. Unused by the shipped zero-touch
/// path (which DERIVES DM creds statelessly — see `resolve_dm_psk`), kept for a
/// future mint-and-store DM variant. Empty serial → false.
bool should_mint_dm(const std::string& credentials_json,
                    const std::string& serial);

/// The cloud's canonical DM identity for a device serial: `rpi<serial>@cloud.local`.
/// MUST match `server::lwm2m::format_identity` (cloud_credentials.cpp) — the two
/// live in separate binaries but key the same credential namespace.
std::string format_dm_identity(const std::string& serial);

/// Inverse of format_dm_identity: recover the serial from a DM identity, or ""
/// if `identity` is not in the `rpi<serial>@cloud.local` form. Used by the DM
/// PSK resolver to re-derive the per-device DM key from the presented identity.
std::string serial_from_dm_identity(const std::string& identity);

/// DM counterpart of resolve_bs_psk. `presented` is the DM PSK identity the peer
/// sent (`rpi<serial>@cloud.local`). Resolution order:
///   1. a commissioned row whose dm.psk.id == presented → its dm.psk.key; else
///   2. if a master is configured and a serial parses out of `presented`,
///      HKDF-derive the DM key (zero-touch, stateless); else
///   3. "".
std::string resolve_dm_psk(const std::string& credentials_json,
                           const std::string& presented,
                           const std::string& master_hex);

/// Multi-tenant BS account plan (apps/docs/tdd-multi-tenant-cloud.md). The pure
/// core of the BS provisioning_resolver: given the bootstrap endpoint and the ds
/// state, decide which tenant the device belongs to and what BS/DM account to
/// hand back. Keeps the tenant logic out of the integration-heavy main.cpp
/// lambda so it can be unit-tested.
struct BsAccountPlan {
    bool        ok{false};        ///< false → reject the /bs (caller returns nullopt)
    std::string tenant;           ///< resolved tenant ("default" for legacy)
    std::string serial;           ///< serial (endpoint minus any "tenant:" prefix)
    std::string bs_identity;      ///< BS DTLS identity to write to Security /0/0
    std::string bs_key;           ///< BS PSK (hex)
    std::string dm_identity;      ///< DM identity for Security /0/1
    std::string dm_key;           ///< DM PSK (hex)
    std::string dm_uri;           ///< per-tenant dm.uri if set, else the global one
    bool        zero_touch{false};///< true → HKDF-derived (no stored row)
};

/// Plan the account for a `POST /bs?ep=<endpoint>`:
///   - split the endpoint into (tenant, serial) — colon-less ⇒ "default";
///   - a non-default tenant must exist and be active in `tenants_json`, else
///     ok=false (reject unknown/suspended tenant);
///   - look up the commissioned row scoped to that tenant (by serial), else
///     HKDF-derive when `master_hex` is set;
///   - identities are tenant-qualified (default ⇒ byte-identical to legacy);
///   - dm_uri = the tenant's dm.uri if present, else `global_dm_uri`.
/// ok requires a usable DM identity + key + dm_uri.
BsAccountPlan plan_bs_account(const std::string& ep,
                              const std::string& credentials_json,
                              const std::string& tenants_json,
                              const std::string& global_dm_uri,
                              const std::string& master_hex);

/// Whether the holder of `identity` may name itself `ep` in /bs?ep= or
/// /rd?ep=. The DTLS handshake proves only the identity, and `ep` selects whose
/// accounts are handed out and whose registration is made, so the two must
/// belong to the same device. Follows the order of resolve_bs_psk /
/// resolve_dm_psk (`bootstrap_tier` picks which), so the answer is about the
/// credential that opened the session:
///   * an identity matching a commissioned row may use that row's serial or
///     identity, and only if /bs would pick that same row for `ep`;
///   * otherwise the key was derived from the serial in the identity (zero
///     touch), and `ep` must be that serial.
/// Empty arguments are refused.
bool identity_owns_endpoint(const std::string& credentials_json,
                            const std::string& identity,
                            const std::string& ep,
                            bool bootstrap_tier);

} // namespace iot

#endif /* __iot_provisioning_policy_hpp__ */
