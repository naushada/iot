/// iot-cloudd — Cloud server daemon (L21/D8).
///
/// Wires cloud-specific modules that mirror the device-side stack:
///
///   Device                Cloud
///   ──────                ─────
///   data-store (ds)    →  ds-server (same binary, cloud.* keys)
///   openvpn-client      →  openvpn-server (managed by VPN registry)
///   net-router           →  nftables per-device DNAT (port 5000+ → tun IP)
///   iot-httpd            →  iot-httpd + server/web proxy (device UI proxy)
///   lwm2m client         →  lwm2m server (CoAP /bs, /push, /rd)
///
/// IPC: ALL daemons use data_store::Client → ds-server.
/// No HTTP between daemons — same pattern as device side.

#include "endpoint_registry.hpp"
#include "vpn_registry.hpp"
#include "openvpn_server.hpp"
#include "cert_authority.hpp"
#include "bootstrap.hpp"
#include "cloud_credentials.hpp"
#include "device_dnat.hpp"
#include "tenant_subnet.hpp"
#include "ota_expiry.h"

#include "data_store/client.hpp"
#include "data_store/value.hpp"

#include <ace/Log_Msg.h>
#include <ace/OS_NS_time.h>
#include <ace/INET_Addr.h>
#include <ace/SOCK_Connector.h>
#include <ace/SOCK_Stream.h>

#include "data_store/log_buffer.hpp"
#include "data_store/stats_publisher.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <csignal>
#include <ctime>      // std::time — VPN routing-table freshness
#include <fstream>
#include <map>
#include <set>
#include <thread>
#include <unordered_map>

#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>

#include <nlohmann/json.hpp>

namespace {

// ── Log ring buffer ────────────────────────────────────────────────
// Captures ACE log output → ds log.cloudd.text for the cloud UI.
data_store::LogBuffer g_log("cloudd", "log.cloudd.text", "log.level.cloudd");

std::atomic<bool> g_stop{false};

// Current openvpn(8) server pid (0 = not running). Written only by the
// main thread's supervisor; read by the per-pid StatsPublisher thread.
std::atomic<long> g_ovpn_pid{0};

void on_signal(int) { g_stop.store(true); }

// Read a string ds key with a fallback default.
std::string ds_str(data_store::Client& ds, const std::string& key,
                   const std::string& dflt) {
    std::vector<data_store::Client::GetResult> got;
    auto s = ds.get({key}, got);
    if (s.ok && !got.empty() && got[0].has_value)
        if (auto v = data_store::to_string(got[0].value)) return *v;
    return dflt;
}

// Read an integer ds key with a fallback default.
int ds_int(data_store::Client& ds, const std::string& key, int dflt) {
    std::vector<data_store::Client::GetResult> got;
    auto s = ds.get({key}, got);
    if (s.ok && !got.empty() && got[0].has_value)
        if (auto v = data_store::to_int32(got[0].value)) return *v;
    return dflt;
}

// Read a whole file into a string ("" if absent/unreadable).
std::string read_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return {};
    return std::string(std::istreambuf_iterator<char>(f),
                       std::istreambuf_iterator<char>());
}

// Write a string to a file (parent dir created), with the given mode.
bool write_file(const std::string& path, const std::string& body, mode_t mode) {
    auto slash = path.find_last_of('/');
    if (slash != std::string::npos) ::mkdir(path.substr(0, slash).c_str(), 0755);
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(body.data(), static_cast<std::streamsize>(body.size()));
    f.close();
    ::chmod(path.c_str(), mode);
    return static_cast<bool>(f);
}

// Sync endpoint registry to cloud.endpoints JSON in the data store.
void sync_endpoints_to_ds(data_store::Client& ds,
                           server::lwm2m::EndpointRegistry& reg) {
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& ep : reg.list_all()) {
        nlohmann::json item;
        item["endpoint"]      = ep.ep;
        item["state"]         = ep.registered ? "online" : "offline";
        item["tun_ip"]        = ep.tun_ip;       // registry allocation
        item["dev_tun_ip"]    = ep.dev_tun_ip;   // openvpn-assigned (actual)
        item["isp_ip"]        = ep.wan_ip;        // device public/ISP IP (real-addr)
        item["lan_ip"]        = ep.lan_ip;        // device LAN IP (LwM2M /4/0/4)
        item["proxy_port"]    = ep.proxy_port;
        item["registered"]    = ep.registered;
        item["last_seen_unix"] = ep.last_seen_unix;
        item["installed_version"] = ep.installed_version;  // device /3/0/3
        item["lifetime"]      = ep.lifetime;     // heartbeat interval (s)
        item["location"]      = ep.location;     // /rd/<id> registration path
        item["tenant"]        = ep.tenant.empty() ? "default" : ep.tenant;
        arr.push_back(item);
    }
    ds.set("cloud.endpoints", data_store::Value{arr.dump()});
}

// Multi-tenant (P4): assign a per-tenant VPN /24 from cloud.vpn.tenant.pool to
// every cloud.tenants entry that lacks one, and write the registry back. Driven
// by a cloud.tenants watch + once at startup — the operator creates a tenant by
// db/set-ing {id,name} into cloud.tenants and iot-cloudd fills in the subnet.
// Pure carving/non-overlap logic is server::openvpn::assign_missing_subnets
// (unit-tested). Applying nft inter-tenant isolation is P3b (needs tun).
void reconcile_tenants(data_store::Client& ds) {
    const std::string pool = ds_str(ds, "cloud.vpn.tenant.pool", "10.9.16.0/20");
    const std::string cur  = ds_str(ds, "cloud.tenants", "[]");
    auto [next, changed] = server::openvpn::assign_missing_subnets(cur, pool);
    if (changed) {
        ds.set("cloud.tenants", data_store::Value{next});
        ACE_DEBUG((LM_INFO, ACE_TEXT("%D cloudd:thread:%t %M %N:%l reconciled "
                  "cloud.tenants — assigned VPN subnet(s) from pool %C\n"),
                  pool.c_str()));
    }
}

// Multi-tenant (P3b): apply the inter-tenant nftables isolation table — DROP
// forwarded traffic between different tenant /24s (same-tenant + tenant<->cloud
// still flow). Rebuilt from cloud.tenants' subnets and applied with nft -f -
// (atomic, own table `iot_tenant_isol`), mirroring rebuild_device_dnat. The
// pure ruleset text is server::openvpn::build_tenant_isolation_rules
// (unit-tested); this is the privileged apply.
// NOTE: the nft apply itself needs NET_ADMIN + a real netfilter stack — it is
// compile-verified here but its live effect must be validated on a tun/OpenVPN
// host (see apps/docs/tdd-multi-tenant-cloud.md P3b).
void rebuild_tenant_isolation(data_store::Client& ds) {
    std::vector<std::string> subnets;
    try {
        auto arr = nlohmann::json::parse(ds_str(ds, "cloud.tenants", "[]"));
        if (arr.is_array()) for (const auto& t : arr) {
            if (!t.is_object()) continue;
            const std::string s = t.value("vpn.subnet", std::string());
            if (!s.empty()) subnets.push_back(s);
        }
    } catch (const std::exception& ex) {
        ACE_ERROR((LM_ERROR, ACE_TEXT("%D cloudd:thread:%t %M %N:%l tenant "
                  "isolation: cloud.tenants parse: %C\n"), ex.what()));
        return;
    }
    const std::string script =
        server::openvpn::build_tenant_isolation_rules(subnets);
    if (server::dnat::apply_ruleset(script)) {
        ACE_DEBUG((LM_INFO, ACE_TEXT("%D cloudd:thread:%t %M %N:%l tenant "
                  "isolation nft applied (%u tenant subnet(s))\n"),
                  static_cast<unsigned>(subnets.size())));
    }
}

// Rebuild + apply the per-device "device UI over VPN" DNAT ruleset.
//
// The device list is read from the *persisted* cloud.endpoints ds JSON (not
// the in-memory EndpointRegistry, which is empty until devices re-provision),
// so a fresh iot-cloudd reconstructs the full rule set on startup. nft -f -
// is atomic and our scoped table is flushed first, so this is idempotent +
// rebuildable: one call after each sync (and at startup) restores every
// device's mapping. ui_port is read live from cloud.proxy.device.ui.port
// (default 80 — the device UI is on 80/443).
//
// A device gets a rule once it has both a tun_ip and a proxy_port (i.e. it
// has been provisioned); online/offline state doesn't gate it (the connection
// simply fails if the tunnel is down, like any port-forward).
void rebuild_device_dnat(data_store::Client& ds, const std::string& tun_dev) {
    server::dnat::RulesetInput in;
    in.tun_dev = tun_dev;
    in.ui_port = static_cast<std::uint16_t>(
        ds_int(ds, "cloud.proxy.device.ui.port", 8080));
    try {
        auto arr = nlohmann::json::parse(ds_str(ds, "cloud.endpoints", "[]"));
        if (arr.is_array()) for (const auto& e : arr) {
            if (!e.is_object()) continue;
            // Only the openvpn-assigned address (dev_tun_ip) — present iff the
            // device's tunnel is currently up. We deliberately do NOT fall back
            // to the registry-allocated tun_ip: before first connect / after a
            // disconnect there is no live tunnel, so a DNAT to the allocation
            // would just point at a dead vip (Launch UI would hang). No
            // dev_tun_ip → no rule, matching the UI gating Launch UI off.
            std::string ip   = e.value("dev_tun_ip", std::string());
            int         port = e.value("proxy_port", 0);
            if (ip.empty() || port <= 0) continue;
            in.devices.push_back({std::move(ip),
                                  static_cast<std::uint16_t>(port)});
        }
    } catch (const std::exception& ex) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l device-UI DNAT: "
                            "cloud.endpoints parse: %C\n"), ex.what()));
        return;
    }
    const std::string script = server::dnat::build_device_dnat_ruleset(in);
    if (server::dnat::apply_ruleset(script)) {
        ACE_DEBUG((LM_DEBUG,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l device-UI DNAT applied "
                            "(%u rule(s), ui_port=%d)\n"),
                   static_cast<unsigned>(in.devices.size()),
                   static_cast<int>(in.ui_port)));
    }
}

// Multi-tenant (P3c): reconcile the OpenVPN client-config-dir from the current
// fleet. One file per tenant device, named by its cert CN (rpi<serial>@cloud.
// local — what OpenVPN matches CCD entries against), pinning it to its tenant
// /24 IP via ifconfig-push. NO-OP when ccd_dir is empty (single-tenant) so the
// default deployment never touches the filesystem. Idempotent (full rewrite +
// prune of stale files), same discipline as rebuild_device_dnat. The whole dir
// is ours, so any file not in the current plan (deprovisioned / de-tenanted
// device) is removed. `server_pool_cidr` (the /16) supplies the ifconfig-push
// netmask under `topology subnet`.
void rebuild_tenant_ccd(data_store::Client& ds, const std::string& ccd_dir,
                        const std::string& server_pool_cidr) {
    if (ccd_dir.empty()) return;            // multi-tenant VPN not enabled
    ::mkdir(ccd_dir.c_str(), 0750);         // ensure it exists (ignore EEXIST)

    const auto plan = server::openvpn::plan_ccd_files(
        ds_str(ds, "cloud.endpoints", "[]"), server_pool_cidr);

    std::set<std::string> wanted;
    for (const auto& f : plan) {
        const std::string cn = server::lwm2m::format_identity(f.serial);
        wanted.insert(cn);
        std::ofstream out(ccd_dir + "/" + cn, std::ios::trunc);
        if (out) out << f.contents;
    }
    // Prune stale entries.
    if (DIR* d = ::opendir(ccd_dir.c_str())) {
        while (dirent* e = ::readdir(d)) {
            const std::string name = e->d_name;
            if (name == "." || name == "..") continue;
            if (!wanted.count(name)) ::unlink((ccd_dir + "/" + name).c_str());
        }
        ::closedir(d);
    }
    ACE_DEBUG((LM_DEBUG,
               ACE_TEXT("%D cloudd:thread:%t %M %N:%l tenant CCD reconciled "
                        "(%u file(s)) in %C\n"),
               static_cast<unsigned>(plan.size()), ccd_dir.c_str()));
}

// Multi-tenant (P3c): the VPN /24 assigned to `tenant` (from cloud.tenants), or
// "" for the default/empty tenant or when multi-tenant VPN is off — the caller
// then falls back to the base-pool allocation. Empty result == legacy behaviour.
std::string tenant_subnet_of(data_store::Client& ds, const std::string& tenant) {
    if (tenant.empty() || tenant == "default") return {};
    if (ds_str(ds, "cloud.vpn.ccd.dir", "").empty()) return {};   // VPN MT off
    try {
        auto arr = nlohmann::json::parse(ds_str(ds, "cloud.tenants", "[]"));
        if (arr.is_array()) for (const auto& t : arr) {
            if (t.is_object() && t.value("id", std::string()) == tenant)
                return t.value("vpn.subnet", std::string());
        }
    } catch (const std::exception&) { /* fall through to "" */ }
    return {};
}

// Device-routing reconcile: the per-device UI DNAT + the per-tenant OpenVPN CCD,
// which must track the SAME endpoint changes. Callers use this everywhere the
// DNAT was rebuilt before. The CCD half is a no-op unless multi-tenant VPN
// (cloud.vpn.ccd.dir) is enabled, so single-tenant behaviour is unchanged.
void reconcile_routing(data_store::Client& ds, const std::string& tun_dev) {
    rebuild_device_dnat(ds, tun_dev);
    rebuild_tenant_ccd(ds, ds_str(ds, "cloud.vpn.ccd.dir", ""),
                       ds_str(ds, "cloud.vpn.subnet", "10.9.0.0/16"));
}

// Drops update jobs that have waited too long to be delivered (ota_expiry.h).
void expire_updates(data_store::Client& ds) {
    namespace expiry = ::server::lwm2m::ota_expiry;
    const auto pending = nlohmann::json::parse(
        ds_str(ds, "cloud.update.pending", "[]"), nullptr, false);
    const auto swept =
        expiry::Expire(pending, std::chrono::system_clock::now());
    if (!swept.changed) return;
    ds.set("cloud.update.pending", data_store::Value{swept.pending.dump()});
    if (swept.expired.empty()) return;
    auto status = nlohmann::json::parse(
        ds_str(ds, "cloud.update.status", "[]"), nullptr, false);
    expiry::MarkExpired(status, swept.expired);
    if (status.is_array())
        ds.set("cloud.update.status", data_store::Value{status.dump()});
    for (const auto& endpoint : swept.expired) {
        ACE_DEBUG((LM_INFO,
            ACE_TEXT("%D cloudd:thread:%t %M %N:%l OTA job expired: %C\n"),
            endpoint.c_str()));
    }
}

// Merge lwm2m-dm's registration status into the EndpointRegistry. lwm2m-dm
// writes cloud.lwm2m.registrations = [{ endpoint, registered, last_seen_unix }]
// (the set of currently-registered endpoints); we flip each provisioned
// endpoint's `registered` flag to match so sync_endpoints_to_ds reports real
// online/offline. Endpoints absent from the list are offline. Returns true if
// any endpoint's state changed.
bool reconcile_registrations(data_store::Client& ds,
                             server::lwm2m::EndpointRegistry& reg) {
    const std::string js = ds_str(ds, "cloud.lwm2m.registrations", "[]");
    std::unordered_map<std::string, std::int64_t> online;  // ep → last_seen_unix
    std::unordered_map<std::string, std::string>  versions;  // ep → /3/0/3
    std::unordered_map<std::string, std::string>  lanIps;    // ep → /4/0/4
    std::unordered_map<std::string, std::string>  ispIps;    // ep → DTLS peer (public/ISP)
    std::unordered_map<std::string, std::uint32_t> lifetimes; // ep → lifetime(s)
    std::unordered_map<std::string, std::string>  locations;  // ep → /rd/<id>
    // Object-5 OTA readback per endpoint, polled by lwm2m-dm (/5/0/3 state,
    // /5/0/5 result, /5/0/26 vendor reason) and stamped with the campaign id
    // it was pushed under — the failure feedback the version-baseline
    // completion heuristic can't provide.
    struct UpdReport { std::string cid; int state = 0; int result = 0; std::string reason; std::string progress; };
    std::unordered_map<std::string, UpdReport> updReports;   // ep → readback
    try {
        auto arr = nlohmann::json::parse(js);
        if (arr.is_array()) {
            for (const auto& e : arr) {
                if (!e.is_object()) continue;
                if (!e.value("registered", false)) continue;
                auto ep = e.value("endpoint", std::string());
                if (ep.empty()) continue;
                auto ver = e.value("version", std::string());
                if (!ver.empty()) versions[ep] = std::move(ver);
                auto lan = e.value("lan_ip", std::string());
                if (!lan.empty()) lanIps[ep] = std::move(lan);
                auto isp = e.value("isp_ip", std::string());
                if (!isp.empty()) ispIps[ep] = std::move(isp);
                if (auto lt = e.value("lifetime", std::uint32_t{0}); lt != 0)
                    lifetimes[ep] = lt;
                if (auto loc = e.value("location", std::string()); !loc.empty())
                    locations[ep] = std::move(loc);
                if (auto uc = e.value("update_cid", std::string()); !uc.empty()) {
                    UpdReport r;
                    r.cid    = std::move(uc);
                    r.state  = e.value("update_state", 0);
                    r.result = e.value("update_result", 0);
                    r.reason = e.value("update_reason", std::string());
                    r.progress = e.value("update_progress", std::string());
                    updReports[ep] = std::move(r);
                }
                online[std::move(ep)] = e.value("last_seen_unix",
                                                std::int64_t{0});
            }
        }
    } catch (const std::exception& ex) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l "
                            "cloud.lwm2m.registrations parse: %C\n"),
                   ex.what()));
        return false;
    }
    bool changed = false;
    for (const auto& ep : reg.list_all()) {
        // Record the reported installed version regardless of online state
        // (a device read once but now offline keeps its last-known version).
        auto vit = versions.find(ep.ep);
        if (vit != versions.end() && reg.update_version(ep.ep, vit->second))
            changed = true;
        auto nit = lanIps.find(ep.ep);
        if (nit != lanIps.end() && reg.update_lan_ip(ep.ep, nit->second))
            changed = true;
        // Public/ISP IP from the registration peer — retained across offline
        // (only updated when the device reports one, never cleared here), so it
        // survives a VPN drop. See publish_regs in apps/src/main.cpp.
        auto iit = ispIps.find(ep.ep);
        if (iit != ispIps.end() && reg.update_wan_ip(ep.ep, iit->second))
            changed = true;
        // Heartbeat interval + /rd location (Endpoints table columns).
        {
            std::uint32_t lt = 0; std::string loc;
            if (auto lit = lifetimes.find(ep.ep); lit != lifetimes.end()) lt = lit->second;
            if (auto qit = locations.find(ep.ep); qit != locations.end()) loc = qit->second;
            if ((lt != 0 || !loc.empty()) && reg.update_reg_meta(ep.ep, lt, loc))
                changed = true;
        }
        auto it = online.find(ep.ep);
        if (it != online.end()) {
            // Online — refresh the registered flag + last-seen timestamp.
            reg.update_state(ep.ep, true, it->second);
            if (!ep.registered || ep.last_seen_unix != it->second)
                changed = true;
        } else if (ep.registered) {
            // Offline — clear the flag but keep the last-seen value.
            reg.update_state(ep.ep, false);
            changed = true;
        }
    }

    // ── OTA job completion (fixes the "stuck at 90%" bar) ──────────────
    // The cloud sets an OTA job to state 3 ("updating" → 90%) when it pushes
    // Object 5, but iot-swupdate restarts the lwm2m client (the reporter) right
    // after writing success, so a /5/0/5 observe would race the kill. The
    // reliable SUCCESS signal is /3/0/3 (installed version), which the device
    // re-reports on its post-update re-Register: mark a job done (state 0 /
    // result 1 → 100%) once the endpoint's installed version moves OFF the
    // baseline captured at push time. Baseline-change (not version-string
    // match) is what makes this robust to the "1.1.0+<gitsha>" scheme where
    // only the +sha bumps per build.
    //
    // FAILURE has no version move — the device screams result=9 into its own
    // ds and the row used to sit "downloading" forever. lwm2m-dm now polls the
    // device's /5/0/3 state, /5/0/5 result and /5/0/26 vendor reason and
    // publishes them (cid-stamped) in cloud.lwm2m.registrations; a terminal
    // device result whose cid matches the job goes straight into the row,
    // reason included. The cid match (not a timestamp guess) is what stops a
    // stale result from a PREVIOUS campaign failing a fresh push.
    try {
        auto st = nlohmann::json::parse(ds_str(ds, "cloud.update.status", "[]"));
        if (st.is_array()) {
            bool st_changed = false;
            for (auto& row : st) {
                if (!row.is_object()) continue;
                if (row.value("result", 0) != 0) continue;       // already terminal
                if (row.value("state", 0) < 1) continue;          // not in-flight
                const auto serial = row.value("serial", std::string());

                // Device-reported outcome (cid-matched). "ts" doubles as the
                // cid on rows written before the explicit "cid" field existed.
                auto uit = updReports.find(serial);
                if (uit != updReports.end() &&
                    uit->second.cid == std::to_string(
                        row.value("cid", row.value("ts", 0)))) {
                    // Only failures end a job here. Success is the version
                    // moving, below: a device keeps reporting the "1" of its
                    // previous update until a new one is under way.
                    if (uit->second.result > 1) {            // terminal on-device
                        row["state"]  = 0;
                        row["result"] = uit->second.result;
                        if (!uit->second.reason.empty())
                            row["reason"] = uit->second.reason;
                        st_changed = true;
                        continue;
                    }
                    // In-flight: mirror the device's real phase (1 downloading /
                    // 2 downloaded / 3 updating) so the progress bar tracks the
                    // device instead of sitting at the push-time value.
                    // Bytes downloaded so far, as the device reports them.
                    long got = 0, of = 0;
                    if (std::sscanf(uit->second.progress.c_str(), "%ld/%ld",
                                    &got, &of) == 2 && of > 0 &&
                        row.value("received", 0L) != got) {
                        row["received"] = got;
                        row["total"] = of;
                        st_changed = true;
                    }
                    const int dst = uit->second.state;
                    if (dst >= 1 && dst <= 3 && row.value("state", 1) != dst) {
                        row["state"] = dst;
                        st_changed = true;
                    }
                }

                const auto* info  = reg.lookup_by_ep(serial);
                if (!info || info->installed_version.empty()) continue;
                const auto baseline = row.value("baseline", std::string());
                // No baseline (job pushed by an older cloud) → fall back to a
                // version-prefix match so it can still complete; with a baseline,
                // require an actual change away from it.
                const bool done = baseline.empty()
                    ? info->installed_version.rfind(
                          row.value("version", std::string()), 0) == 0 &&
                      !row.value("version", std::string()).empty()
                    : info->installed_version != baseline;
                if (done) {
                    row["state"]  = 0;
                    row["result"] = 1;
                    st_changed = true;
                }
            }
            if (st_changed) {
                ds.set("cloud.update.status", data_store::Value{st.dump()});
                changed = true;
            }
        }
    } catch (const std::exception& ex) {
        ACE_ERROR((LM_ERROR, ACE_TEXT("%D cloudd:thread:%t %M %N:%l OTA status "
                   "reconcile parse: %C\n"), ex.what()));
    }

    return changed;
}

// Poll the openvpn server's management interface (127.0.0.1:mgmt_port) and
// return each connected client's *assigned* tunnel IP, keyed by the serial
// embedded in its CN (rpi<serial>@cloud.local). We parse the ROUTING TABLE
// section of `status`, whose lines are `<virtual-ip>,<CN>,<real-addr>,<ref>`
// — so this gives the address openvpn actually handed the device (the pool
// assignment), which is what the per-device DNAT must target (the registry's
// pre-allocated IP is not honored by openvpn). The serial here is already in
// the cert-CN sanitized form (':' → '_'), matching sanitize_cn(endpoint).
// Best-effort — empty map on any connect/IO failure (openvpn not up yet).
struct VpnClientNet { std::string vip; std::string wan_ip; };
std::map<std::string, VpnClientNet> poll_vpn_client_ips(std::uint16_t mgmt_port) {
    std::map<std::string, VpnClientNet> out;  // sanitized-serial → {vip, wan_ip}
    ACE_INET_Addr addr(mgmt_port, "127.0.0.1");
    ACE_SOCK_Connector conn;
    ACE_SOCK_Stream stream;
    ACE_Time_Value to(1, 0);
    if (conn.connect(stream, addr, &to) != 0) return out;
    const char cmd[] = "status\n";
    stream.send_n(cmd, sizeof(cmd) - 1);
    std::string resp;
    char buf[2048];
    for (;;) {
        ACE_Time_Value rto(1, 0);
        ssize_t n = stream.recv(buf, sizeof(buf), &rto);
        if (n <= 0) break;
        resp.append(buf, static_cast<std::size_t>(n));
        if (resp.find("\nEND") != std::string::npos || resp.size() > 65536) break;
    }
    stream.close();

    // Delegate the ROUTING TABLE parse to the pure, unit-tested helper, which
    // also DROPS stale routes (Last Ref older than 30s = ~3x the keepalive
    // ping): a hard-powered-off device's route lingers in OpenVPN's table until
    // the keepalive reaps it (~120s), but its Last Ref freezes immediately, so
    // this makes the cloud's per-device "VPN up" view (dev_tun_ip → Launch UI +
    // DNAT) track reality in ~30s instead of minutes.
    for (const auto& [serial, r] :
         server::openvpn::parse_status_routing_table(resp, std::time(nullptr), 30)) {
        out[serial] = VpnClientNet{r.vip, r.wan_ip};
    }
    return out;
}

// Rehydrate the in-memory EndpointRegistry + VpnRegistry from persisted ds at
// startup. Both are in-memory only; without this they come up EMPTY after a
// restart/upgrade, and the main loop's first sync_endpoints_to_ds() then
// clobbers the persisted cloud.endpoints to [] — so a provisioned device
// "disappears" from the table on every cloud update and loses its tun_ip /
// proxy_port (→ no DNAT, no VPN cert push). We:
//   1) exact-restore tun_ip/proxy_port/registered from the last persisted
//      cloud.endpoints (stable ports across restarts), and
//   2) heal any provisioned endpoint (cloud.endpoint.credentials) that lacks a
//      registry row — e.g. a cloud.endpoints already clobbered to [] by the
//      pre-fix bug — by allocating a fresh tun_ip/proxy_port.
// PSKs are never touched: provision() only assigns tun_ip/port + registry row.
std::size_t rehydrate_registry(data_store::Client& ds,
                               server::lwm2m::EndpointRegistry& reg,
                               server::openvpn::VpnRegistry& vpn,
                               server::lwm2m::BootstrapProvisioner& prov) {
    std::size_t restored = 0, healed = 0;

    try {
        auto eps = nlohmann::json::parse(ds_str(ds, "cloud.endpoints", "[]"));
        if (eps.is_array()) {
            for (const auto& e : eps) {
                if (!e.is_object()) continue;
                auto ep = e.value("endpoint", std::string());
                if (ep.empty()) continue;
                server::lwm2m::EndpointInfo info(
                    ep, e.value("tun_ip", std::string()),
                    static_cast<std::uint16_t>(e.value("proxy_port", 0)),
                    e.value("registered", false));
                info.dev_tun_ip     = e.value("dev_tun_ip", std::string());
                info.wan_ip         = e.value("isp_ip", std::string());
                info.lan_ip         = e.value("lan_ip", std::string());
                info.last_seen_unix = e.value("last_seen_unix", std::int64_t{0});
                info.installed_version =
                    e.value("installed_version", std::string());
                info.tenant         = e.value("tenant", std::string());
                if (reg.add(info)) {
                    vpn.reserve(info.ep, info.tun_ip, info.proxy_port);
                    ++restored;
                }
            }
        }
    } catch (const std::exception& ex) {
        ACE_ERROR((LM_ERROR, ACE_TEXT("%D cloudd:thread:%t %M %N:%l rehydrate "
                   "cloud.endpoints parse: %C\n"), ex.what()));
    }

    try {
        auto creds = nlohmann::json::parse(
            ds_str(ds, "cloud.endpoint.credentials", "[]"));
        if (creds.is_array()) {
            for (const auto& c : creds) {
                if (!c.is_object()) continue;
                auto serial = c.value("serial", std::string());
                if (serial.empty()) continue;
                const auto tenant = c.value("tenant", std::string());
                // Device-agnostic tenancy (Option B): the registry key is the
                // BARE serial (globally unique) == what every device registers
                // /rd as, regardless of tenant. The tenant is only a row tag,
                // carried into cloud.endpoints for the console.
                if (reg.lookup_by_ep(serial)) continue;
                // P3c: a tenant device draws its tunnel IP from its tenant /24
                // (when multi-tenant VPN is on); default tenant uses the base pool.
                if (prov.provision(serial, tenant_subnet_of(ds, tenant))) {
                    reg.update_tenant(serial, tenant);
                    ++healed;
                }
            }
        }
    } catch (const std::exception& ex) {
        ACE_ERROR((LM_ERROR, ACE_TEXT("%D cloudd:thread:%t %M %N:%l rehydrate "
                   "cloud.endpoint.credentials parse: %C\n"), ex.what()));
    }

    if (restored || healed)
        ACE_DEBUG((LM_INFO, ACE_TEXT("%D cloudd:thread:%t %M %N:%l rehydrated "
                  "%u endpoint(s) from ds (%u restored, %u healed)\n"),
                  static_cast<unsigned>(restored + healed),
                  static_cast<unsigned>(restored),
                  static_cast<unsigned>(healed)));
    return restored + healed;
}

} // namespace

int main(int argc, char** argv) {
    // ── CLI args ──────────────────────────────────────────────────
    std::string ds_path = "/var/run/iot/data_store.sock";
    std::string vpn_subnet = "10.9.0.0/16";
    int proxy_port_start = 10000;   // above CoAP 5683/5684; small window —
    int proxy_port_end   = 10050;   // each published port = one docker-proxy
    int sync_interval    = 10;  // seconds

    for (int i = 1; i < argc; ++i) {
        std::string a{argv[i]};
        if (a.rfind("ds-socket=", 0) == 0)
            ds_path = a.substr(10);
        else if (a.rfind("proxy-start=", 0) == 0)
            proxy_port_start = std::stoi(a.substr(12));   // "proxy-start=" = 12 chars
        else if (a.rfind("proxy-end=", 0) == 0)
            proxy_port_end = std::stoi(a.substr(10));      // "proxy-end=" = 10 chars
        else if (a.rfind("sync-interval=", 0) == 0)
            sync_interval = std::stoi(a.substr(14));
    }

    g_log.start();

    // ── Connect to ds-server ──────────────────────────────────────

    // ── Connect to ds-server ──────────────────────────────────────
    data_store::Client ds;
    auto cs = ds.connect(ds_path);
    if (!cs.ok) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l ds-server connect failed: %C\n"),
                   cs.err.c_str()));
        return 1;
    }

    // Proxy-port range is ds-driven (cloud.vpn.proxy.port.{start,end}); the
    // CLI arg / built-in default is only the fallback so the range is never
    // hardcoded. Seed the effective values back so they're visible/editable
    // in ds (idempotent: an operator-set value is read then re-set unchanged).
    // NB: the docker-compose port-publish range must still cover this — Docker
    // can't read ds, so that publish stays a deployment knob.
    proxy_port_start = ds_int(ds, "cloud.vpn.proxy.port.start", proxy_port_start);
    proxy_port_end   = ds_int(ds, "cloud.vpn.proxy.port.end",   proxy_port_end);
    ds.set("cloud.vpn.proxy.port.start",
           data_store::Value{static_cast<std::uint32_t>(proxy_port_start)});
    ds.set("cloud.vpn.proxy.port.end",
           data_store::Value{static_cast<std::uint32_t>(proxy_port_end)});

    // Tunnel subnet is ds-driven too (cloud.vpn.subnet, schema default
    // 10.9.0.0/16) — no env/CLI needed. ds is the single source of truth so a
    // VPN-page edit isn't clobbered on restart; seed the effective value back
    // so it's visible/editable. A deployment that already persisted the old
    // /24 KEEPS it (the stored value wins) — widening is opt-in on the VPN page.
    vpn_subnet = ds_str(ds, "cloud.vpn.subnet", vpn_subnet);
    ds.set("cloud.vpn.subnet", data_store::Value{vpn_subnet});

    // ── Core services ─────────────────────────────────────────────
    server::openvpn::VpnRegistry vpn_reg(vpn_subnet,
        static_cast<std::uint16_t>(proxy_port_start),
        static_cast<std::uint16_t>(proxy_port_end));
    server::lwm2m::EndpointRegistry ep_reg;
    server::lwm2m::BootstrapProvisioner provisioner(ep_reg, vpn_reg);

    // Restore persisted endpoints into the in-memory registries BEFORE the
    // main loop's first sync — otherwise the empty registry overwrites
    // cloud.endpoints with [] and every restart "loses" provisioning.
    rehydrate_registry(ds, ep_reg, vpn_reg, provisioner);

    // Multi-tenant (P4): assign VPN subnets to any tenants already in
    // cloud.tenants at startup (operator may have added them while we were down),
    // then (P3b) apply the inter-tenant nft isolation.
    reconcile_tenants(ds);
    rebuild_tenant_isolation(ds);

    ::signal(SIGINT, on_signal);
    ::signal(SIGTERM, on_signal);

    // ── Watch for provision / deprovision requests ────────────────
    // iot-httpd writes cloud.provision.request / cloud.deprovision.request
    // to the data store; we pull-style watch both keys and act on changes.
    // Events arrive via recv_event() in the main loop below.
    auto ws_prov = ds.watch("cloud.provision.request", 1000);
    if (!ws_prov.ok) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l watch provision.request failed: %C\n"),
                   ws_prov.err.c_str()));
    }
    auto ws_depr = ds.watch("cloud.deprovision.request", 1000);
    if (!ws_depr.ok) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l watch deprovision.request failed: %C\n"),
                   ws_depr.err.c_str()));
    }
    // Transfer-out (release a device to a new owner): revoke its VPN cert +
    // deprovision. cloud-ui writes the endpoint name here.
    auto ws_rel = ds.watch("cloud.transfer.release.request", 1000);
    if (!ws_rel.ok) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l watch transfer.release.request failed: %C\n"),
                   ws_rel.err.c_str()));
    }
    // Watch log.level so operator changes via cloud UI take effect
    // immediately (no need to wait for the periodic timeout tick).
    auto ws_loglevel = ds.watch("log.level", 5000);
    if (!ws_loglevel.ok) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l watch log.level failed: %C\n"),
                   ws_loglevel.err.c_str()));
    }
    // Watch lwm2m-dm's registration status so online/offline transitions
    // reach cloud.endpoints promptly (the periodic tick is a safety net).
    auto ws_regs = ds.watch("cloud.lwm2m.registrations", 1000);
    if (!ws_regs.ok) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l watch "
                            "cloud.lwm2m.registrations failed: %C\n"),
                   ws_regs.err.c_str()));
    }
    // Multi-tenant (P4): operator adds a tenant to cloud.tenants (db/set);
    // iot-cloudd assigns its VPN subnet.
    auto ws_tenants = ds.watch("cloud.tenants", 1000);
    if (!ws_tenants.ok) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l watch cloud.tenants "
                            "failed: %C\n"), ws_tenants.err.c_str()));
    }
    // OTA: cloud-ui writes cloud.update.request; validate it into per-endpoint
    // jobs (cloud.update.pending) that the lwm2m-dm push tick consumes.
    auto ws_update = ds.watch("cloud.update.request", 1000);
    if (!ws_update.ok) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l watch "
                            "cloud.update.request failed: %C\n"),
                   ws_update.err.c_str()));
    }
    // OTA abort: cloud-ui writes cloud.update.abort = <serial> to cancel a stuck
    // campaign (drop its lwm2m-dm push job + mark its status row cancelled).
    auto ws_abort = ds.watch("cloud.update.abort", 1000);
    if (!ws_abort.ok) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l watch "
                            "cloud.update.abort failed: %C\n"),
                   ws_abort.err.c_str()));
    }

    // Seed initial VPN config in ds (subnet already seeded above from ds).
    ds.set("cloud.vpn.port.next",
           data_store::Value{static_cast<std::uint32_t>(proxy_port_start)});

    // Self-report running state to ds for Services page.
    // openvpn-server is managed internally by iot-cloudd — report its state too.
    {
        auto rs = ds.set("services.cloud.iot.cloudd.state",
                         data_store::Value{std::string("running")});
        if (!rs.ok) {
            ACE_ERROR((LM_ERROR,
                       ACE_TEXT("%D cloudd:thread:%t %M %N:%l set cloudd.state=running"
                                " failed: %C\n"),
                       rs.err.c_str()));
        }
    }
    // ── OpenVPN server — spawn + supervise (config from cloud.vpn.*) ──
    // Read the server-config knobs from ds. Factored into a lambda so the live
    // hot-reload path (the cloud.vpn.* watch in the main loop) rebuilds the
    // exact same config an operator's UI change should produce.
    auto load_ovpn_cfg = [&ds]() {
        server::openvpn::OpenVpnServerConfig c;
        c.subnet    = ds_str(ds, "cloud.vpn.subnet",     "10.9.0.0/16");
        // Operator-facing base form ("tcp"/"udp") — build_server_config adds the
        // "-server" suffix for the TCP listen socket, and the device push uses
        // the base as-is (client). Default "tcp"; legacy "tcp-server" normalizes.
        c.proto     = ds_str(ds, "cloud.vpn.proto",      "tcp");
        c.ca_path   = ds_str(ds, "cloud.vpn.ca.crt",     "/etc/iot/vpn/ca/ca.crt");
        c.cert_path = ds_str(ds, "cloud.vpn.server.crt", "/etc/iot/vpn/server.crt");
        c.key_path  = ds_str(ds, "cloud.vpn.server.key", "/etc/iot/vpn/server.key");
        c.cipher    = ds_str(ds, "cloud.vpn.cipher",     "AES-256-GCM");
        c.dev       = ds_str(ds, "cloud.vpn.dev",        "tun");
        c.port      = static_cast<std::uint16_t>(ds_int(ds, "cloud.vpn.listen.port", 1194));
        c.mgmt_port = static_cast<std::uint16_t>(ds_int(ds, "cloud.vpn.mgmt.port", 7506));
        c.verb      = ds_int(ds, "cloud.vpn.verb", 3);
        // DNS resolver pushed to devices (so the device surfaces vpn.assigned.dns).
        // Empty disables the push; default 1.1.1.1 so the field is populated.
        c.dns       = ds_str(ds, "cloud.vpn.dns", "1.1.1.1");
        // Multi-tenant (P3c): per-client static IPs via OpenVPN client-config-dir.
        // EMPTY by default → no client-config-dir line → single-tenant config is
        // byte-identical. To enable multi-tenant VPN the operator sets
        // cloud.vpn.ccd.dir (e.g. /etc/iot/vpn/ccd) AND widens cloud.vpn.subnet
        // to a /16 covering the default /24 + the tenant pool (10.9.0.0/16); then
        // each tenant device is pinned into its tenant /24 by a CCD file.
        c.ccd_dir   = ds_str(ds, "cloud.vpn.ccd.dir", "");
        return c;
    };
    server::openvpn::OpenVpnServerConfig ovpn_cfg = load_ovpn_cfg();
    // Seed the effective config back to ds so every cloud.vpn.* key exists
    // with its default (visible in the cloud UI / ds-cli).
    ds.set({
        {"cloud.vpn.proto",       data_store::Value{ovpn_cfg.proto}},
        {"cloud.vpn.cipher",      data_store::Value{ovpn_cfg.cipher}},
        {"cloud.vpn.dev",         data_store::Value{ovpn_cfg.dev}},
        {"cloud.vpn.ca.crt",      data_store::Value{ovpn_cfg.ca_path}},
        {"cloud.vpn.server.crt",  data_store::Value{ovpn_cfg.cert_path}},
        {"cloud.vpn.server.key",  data_store::Value{ovpn_cfg.key_path}},
        {"cloud.vpn.listen.port", data_store::Value{static_cast<std::int32_t>(ovpn_cfg.port)}},
        {"cloud.vpn.mgmt.port",   data_store::Value{static_cast<std::int32_t>(ovpn_cfg.mgmt_port)}},
        {"cloud.vpn.verb",        data_store::Value{static_cast<std::int32_t>(ovpn_cfg.verb)}},
        {"cloud.vpn.dns",         data_store::Value{ovpn_cfg.dns}},
        {"cloud.vpn.ccd.dir",     data_store::Value{ovpn_cfg.ccd_dir}},
    });
    // Live hot-reload of the VPN server config: watch the knobs that feed
    // build_server_config so an operator changing proto/port/cipher/etc. in the
    // cloud UI reconfigures + restarts openvpn without an iot-cloudd restart.
    // Pull-style (drained in the main loop) so the restart runs on the SAME
    // thread that owns the child process — no cross-thread waitpid race.
    // Registered AFTER the seed above so the seed's own writes don't self-fire.
    auto ws_vpncfg = ds.watch(std::vector<std::string>{
        "cloud.vpn.proto", "cloud.vpn.listen.port", "cloud.vpn.cipher",
        "cloud.vpn.dev", "cloud.vpn.subnet", "cloud.vpn.dns",
        "cloud.vpn.verb", "cloud.vpn.mgmt.port", "cloud.vpn.ccd.dir",
        "cloud.vpn.ca.crt", "cloud.vpn.server.crt", "cloud.vpn.server.key",
    }, 1000);
    if (!ws_vpncfg.ok) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l watch cloud.vpn.* config "
                            "failed: %C — live VPN reconfigure disabled\n"),
                   ws_vpncfg.err.c_str()));
    }
    // ── Runtime VPN PKI (Phase 2) ─────────────────────────────────
    // The cloud image generates a CA + server cert at build time but PURGES
    // the CA key, so the shipped image can't sign new client certs. Generate
    // and persist a runtime CA (+ a server cert signed by it) before openvpn
    // starts; the same CA signs the per-device client certs minted at
    // provision time, so the server trusts them.
    server::openvpn::CaPaths capaths;
    capaths.ca_crt  = ovpn_cfg.ca_path;
    capaths.srv_crt = ovpn_cfg.cert_path;
    capaths.srv_key = ovpn_cfg.key_path;
    {
        auto slash = ovpn_cfg.ca_path.find_last_of('/');
        capaths.ca_key = (slash == std::string::npos)
                       ? std::string("ca.key")
                       : ovpn_cfg.ca_path.substr(0, slash + 1) + "ca.key";
    }
    // ds is the persistent source of truth for the runtime PKI; the iot-vpn
    // volume is disposable. Restore the CA + server cert from ds into the
    // working files BEFORE ensure() so a wiped/recreated iot-vpn volume yields
    // the SAME CA — otherwise it regenerates and invalidates every already-
    // pushed device cert. ds (iot-lib) survives redeploys.
    {
        const std::string caKey  = ds_str(ds, "cloud.vpn.ca.key.pem",     "");
        const std::string caCrt  = ds_str(ds, "cloud.vpn.ca.crt.pem",     "");
        const std::string srvKey = ds_str(ds, "cloud.vpn.server.key.pem", "");
        const std::string srvCrt = ds_str(ds, "cloud.vpn.server.crt.pem", "");
        if (!caKey.empty() && !caCrt.empty() && read_file(capaths.ca_key).empty()) {
            write_file(capaths.ca_key, caKey, 0600);
            write_file(capaths.ca_crt, caCrt, 0644);
            if (!srvKey.empty()) write_file(capaths.srv_key, srvKey, 0600);
            if (!srvCrt.empty()) write_file(capaths.srv_crt, srvCrt, 0644);
            // Also restore the CRL + CA database so revocation state (and the
            // ability to revoke certs minted before the loss) survives a wiped
            // iot-vpn volume. ensure_crl() keeps these (creates only if missing).
            ::mkdir(capaths.ca_newdir.c_str(), 0755);
            if (const auto crl = ds_str(ds, "cloud.vpn.crl.pem",      ""); !crl.empty())
                write_file(capaths.crl,       crl, 0644);
            if (const auto idx = ds_str(ds, "cloud.vpn.ca.index",     ""); !idx.empty())
                write_file(capaths.ca_db,     idx, 0644);
            if (const auto crn = ds_str(ds, "cloud.vpn.ca.crlnumber", ""); !crn.empty())
                write_file(capaths.ca_crlnum, crn, 0644);
            ACE_DEBUG((LM_INFO,
                       ACE_TEXT("%D cloudd:thread:%t %M %N:%l restored runtime PKI "
                                "+ CRL from ds (iot-vpn volume not required)\n")));
        }
    }

    server::openvpn::CertAuthority cert_ca(capaths);
    if (!cert_ca.ensure()) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l runtime CA ensure() "
                            "failed — per-device client certs won't be mintable\n")));
    }
    // Persist the runtime PKI back to ds so it survives an iot-vpn volume loss
    // (idempotent: re-sets the same PEMs when unchanged). Stored under
    // gid:cloud-svc, like the per-device keys in cloud.endpoint.credentials.
    if (cert_ca.have_ca()) {
        ds.set({
            {"cloud.vpn.ca.key.pem",     data_store::Value{read_file(capaths.ca_key)}},
            {"cloud.vpn.ca.crt.pem",     data_store::Value{read_file(capaths.ca_crt)}},
            {"cloud.vpn.server.key.pem", data_store::Value{read_file(capaths.srv_key)}},
            {"cloud.vpn.server.crt.pem", data_store::Value{read_file(capaths.srv_crt)}},
        });
    }

    // Persist the CRL + CA database to ds (durable across an iot-vpn volume
    // loss). Called at startup and after every mint/revoke so a later revoke
    // can still find a cert's serial and enforcement survives a volume wipe.
    auto persist_ca_db = [&ds, &capaths]() {
        ds.set({
            {"cloud.vpn.crl.pem",      data_store::Value{read_file(capaths.crl)}},
            {"cloud.vpn.ca.index",     data_store::Value{read_file(capaths.ca_db)}},
            {"cloud.vpn.ca.crlnumber", data_store::Value{read_file(capaths.ca_crlnum)}},
        });
    };
    // Enforce revocation: point openvpn at the CA's CRL (ensure() created an
    // initial empty one). Conditional on the file existing so a CRL-init failure
    // can't make openvpn refuse to start on a missing crl-verify target.
    if (cert_ca.have_ca() && !read_file(capaths.crl).empty()) {
        ovpn_cfg.crl = capaths.crl;
        persist_ca_db();
    }

    server::openvpn::OpenVpnServer ovpn(ovpn_cfg);

    // Bring openvpn to the operator-desired state and publish it. Runs on
    // the main thread only (single owner of the child process / waitpid).
    // Crash-backoff state for openvpn supervision. The child runs in the
    // foreground; if it dies (bad TUN/cert/config) we restart it — but with
    // exponential backoff and the captured exit reason logged, so a
    // persistent failure no longer silently respawns every tick.
    int  ovpn_fails = 0;
    auto ovpn_last_start  = std::chrono::steady_clock::time_point{};
    auto ovpn_retry_after = std::chrono::steady_clock::time_point{};
    auto supervise_ovpn = [&]() {
        bool enabled = true;
        {
            std::vector<data_store::Client::GetResult> got;
            if (ds.get({"services.cloud.openvpn.server.enable"}, got).ok &&
                !got.empty() && got[0].has_value)
                if (auto b = data_store::to_bool(got[0].value)) enabled = *b;
        }
        std::string state;
        if (!enabled) {
            if (ovpn.running()) ovpn.stop();
            ovpn_fails = 0;
            ovpn_last_start  = {};
            ovpn_retry_after = {};
            state = "disabled";
        } else if (ovpn.running()) {
            // Clear the backoff only after a SUSTAINED run (>=60s). A process
            // that survives a few ticks but keeps dying inside the 30s "quick"
            // window is a crash loop, not stable — resetting every running tick
            // (the previous behaviour) pinned ovpn_fails at 1 so the backoff
            // never escalated ("failure #1 … retry in 2s" forever).
            if (ovpn_last_start.time_since_epoch().count() != 0 &&
                (std::chrono::steady_clock::now() - ovpn_last_start)
                    >= std::chrono::seconds(60)) {
                ovpn_fails = 0;
            }
            state = "running";
        } else {
            const auto now = std::chrono::steady_clock::now();
            // Transition running → exited: diagnose the crash exactly once,
            // schedule a backoff, and clear the tracker so subsequent ticks
            // in the backoff window stay quiet.
            if (ovpn_last_start.time_since_epoch().count() != 0) {
                const bool quick = (now - ovpn_last_start) < std::chrono::seconds(30);
                ovpn_fails = quick ? ovpn_fails + 1 : 1;
                const int backoff = std::min(60, 1 << std::min(ovpn_fails, 6)); // 2..60s
                ovpn_retry_after = now + std::chrono::seconds(backoff);
                const std::string tail = ovpn.log_tail();
                ACE_ERROR((LM_ERROR, ACE_TEXT("%D cloudd:thread:%t %M %N:%l "
                           "openvpn server exited rc=%d (failure #%d); next retry "
                           "in %ds. Captured output:\n%s\n"),
                           ovpn.exit_code(), ovpn_fails, backoff,
                           tail.empty() ? "(none captured)" : tail.c_str()));
                ovpn_last_start = {};       // handled
            }
            if (now >= ovpn_retry_after) {
                if (ovpn.start()) {
                    ovpn_last_start = now;
                    ACE_DEBUG((LM_INFO, ACE_TEXT("%D cloudd:thread:%t %M %N:%l "
                               "openvpn server (re)started\n")));
                }
            }
            state = ovpn.running() ? "running" : "exited";
        }
        g_ovpn_pid.store(ovpn.running() ? ovpn.pid() : 0);
        ds.set("services.cloud.openvpn.server.state",
               data_store::Value{state});
    };
    supervise_ovpn();   // initial start

    // ── Device-UI-over-VPN DNAT (per-device nftables) ─────────────
    // iot-cloudd runs the openvpn server, so tun0 + CAP_NET_ADMIN live in
    // this netns — the right place to install cloud:<proxy_port> →
    // <tun_ip>:<ui_port> DNAT. Enable IPv4 forwarding once so the DNAT'd
    // connection routes out over the tunnel, then rebuild the full ruleset
    // from the (just-restored) endpoint registry so a restart re-installs
    // every device's mapping atomically. openvpn names the first tun device
    // <dev>0 (e.g. "tun" → "tun0").
    const std::string tun_dev = ovpn_cfg.dev + "0";
    // Seed the ui_port key so it's visible in the cloud UI / ds-cli.
    ds.set("cloud.proxy.device.ui.port",
           data_store::Value{static_cast<std::int32_t>(
               ds_int(ds, "cloud.proxy.device.ui.port", 8080))});
    // Give the cloud httpd a session-cookie name distinct from the device's
    // default ("iot-session"). The device UI is reverse-proxied through the
    // cloud on the same host/different port; cookies ignore ports, so a shared
    // name makes a device-UI login clobber the cloud session (and vice-versa).
    // The cloud httpd hot-reloads this key (watch loop), so start order with
    // iot-cloudd doesn't matter.
    ds.set("http.auth.cookie.name",
           data_store::Value{std::string("iot-cloud-session")});
    // (http.workers needs no cloud-side seed: the http.* schema default is 4,
    // enough for the cloud-ui long-polls. Operators tune it on the HTTP page.)
    if (!server::dnat::enable_ip_forward()) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l could not enable "
                            "net.ipv4.ip_forward (device-UI DNAT may not route)\n")));
    }
    // Reconstruct the full rule set from the persisted cloud.endpoints so a
    // restart restores every device's mapping atomically before any sync.
    reconcile_routing(ds, tun_dev);

    ACE_DEBUG((LM_INFO,
               ACE_TEXT("%D cloudd:thread:%t %M %N:%l started, ds=%C vpn-subnet=%C"
                        " proxy=%d-%d sync-interval=%d\n"),
               ds_path.c_str(), vpn_subnet.c_str(),
               proxy_port_start, proxy_port_end, sync_interval));

    // ── Log level from data store (reused from device pattern) ─────
    // Lambda applies the log.level string to ACE_Log_Msg::priority_mask.
    // Called at startup, on watch events, and on periodic timeout ticks.
    g_log.apply_level(ds);
    g_log.flush(ds);  // push startup logs immediately

    // ── Resource telemetry (L22) ──────────────────────────────────
    // Publish this container's CPU/mem/fd/threads to ds every 10s for the
    // cloud UI Services page. openvpn-server runs inside this same
    // container, so its usage is already folded into cloudd's cgroup
    // totals — we publish under services.cloud.iot.cloudd only.
    data_store::StatsPublisher g_stats(
        "services.cloud.iot.cloudd",
        [&ds](const std::vector<data_store::KV>& kv) { ds.set(kv); });
    if (g_stats.open() != 0) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l stats publisher "
                            "open failed\n")));
    }

    // Flush logs to ds every 10s via LogBuffer's own ACE reactor timer
    // (same pattern as StatsPublisher) instead of from the loop below.
    g_log.open(ds, 10, 200);

    // Per-PID telemetry for the openvpn child (own reactor thread; reads
    // only the atomic pid the main-thread supervisor maintains).
    data_store::StatsPublisher g_ovpn_stats(
        "services.cloud.openvpn.server",
        [&ds](const std::vector<data_store::KV>& kv) { ds.set(kv); },
        []() -> long { return g_ovpn_pid.load(); });
    g_ovpn_stats.open();

    // Deprovision handler — shared by the watch loop and the startup sweep
    // below. Factored out so a request left pending in ds by a previous
    // instance that crashed or wedged mid-request (the old VpnRegistry
    // self-deadlock did exactly this) is still honored. The watch is
    // edge-triggered, so it never replays an unchanged value on restart — the
    // request would sit forever and the cloud-ui "Remove" would silently no-op
    // (re-writing the same value produces no watch event).
    auto handle_deprovision = [&](const std::string& ep) {
        ACE_DEBUG((LM_INFO,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l deprovision request '%C'\n"),
                   ep.c_str()));
        bool ok = provisioner.deprovision(ep);
        // Also drop the per-endpoint credential record so the BS/DM stop
        // accepting it and the row disappears from cloud.endpoint.credentials.
        // Done independently of the registry result so a stale credential-only
        // entry can still be cleaned (counts as a successful removal).
        try {
            const std::string cur =
                ds_str(ds, "cloud.endpoint.credentials", "[]");
            const std::string next =
                server::lwm2m::remove_credential(cur, ep);
            if (next != cur) {
                ds.set("cloud.endpoint.credentials", data_store::Value{next});
                ok = true;
            }
        } catch (const std::exception& e) {
            ACE_ERROR((LM_ERROR,
                       ACE_TEXT("%D cloudd:thread:%t %M %N:%l remove credential "
                                "for %C failed: %C\n"), ep.c_str(), e.what()));
        }
        ACE_DEBUG((LM_INFO,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l deprovision %C '%C'\n"),
                   (ok ? "ok" : "failed (not found)"), ep.c_str()));
        // One-shot: clear both triggers so a watch replay on restart doesn't
        // re-deprovision, and a stale provision.request can't resurrect what we
        // just removed.
        ds.set("cloud.deprovision.request", data_store::Value{std::string("")});
        ds.set("cloud.provision.request",   data_store::Value{std::string("")});
    };

    // Transfer-out (release): revoke the device's VPN cert (roll a fresh CRL +
    // make openvpn enforce it), then deprovision (remove creds + registry +
    // free the VPN IP), and audit. The device-side wipe (Phase 1) drops its own
    // cert; revocation here stops a LEAKED key from reconnecting to this cloud.
    auto handle_release = [&](const std::string& ep) {
        ACE_DEBUG((LM_WARNING,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l TRANSFER-OUT release '%C'\n"),
                   ep.c_str()));
        bool revoked = false;
        // 1. Find the device's stored VPN client cert and revoke it.
        try {
            std::string clientCert;
            auto arr = nlohmann::json::parse(
                ds_str(ds, "cloud.endpoint.credentials", "[]"));
            if (arr.is_array()) for (const auto& e : arr) {
                if (e.is_object() && e.value("serial", "") == ep) {
                    clientCert = e.value("vpn.client.cert", "");
                    break;
                }
            }
            if (clientCert.empty()) {
                ACE_DEBUG((LM_INFO,
                           ACE_TEXT("%D cloudd:thread:%t %M %N:%l release %C: no VPN "
                                    "cert on record — nothing to revoke\n"), ep.c_str()));
            } else if (auto crl = cert_ca.revoke(clientCert)) {
                ds.set("cloud.vpn.crl.pem", data_store::Value{*crl});
                persist_ca_db();
                revoked = true;
                // Make openvpn enforce the new CRL. If crl-verify wasn't on the
                // running config yet (first ever revoke), reconfigure() restarts
                // it; otherwise only the CRL FILE changed (same config text), so
                // force a restart to reload it deterministically across openvpn
                // versions. Brief reconnect of other tunnels — acceptable for a
                // rare ownership transfer + the revocation guarantee.
                ovpn_cfg.crl = capaths.crl;
                if (!ovpn.reconfigure(ovpn_cfg)) ovpn.stop();
                ovpn_fails = 0; ovpn_last_start = {}; ovpn_retry_after = {};
                supervise_ovpn();
                ACE_DEBUG((LM_WARNING,
                           ACE_TEXT("%D cloudd:thread:%t %M %N:%l release %C: VPN cert "
                                    "revoked + CRL reloaded\n"), ep.c_str()));
            } else {
                ACE_ERROR((LM_ERROR,
                           ACE_TEXT("%D cloudd:thread:%t %M %N:%l release %C: cert "
                                    "revoke failed (minted before CRL feature?)\n"),
                           ep.c_str()));
            }
        } catch (const std::exception& e) {
            ACE_ERROR((LM_ERROR,
                       ACE_TEXT("%D cloudd:thread:%t %M %N:%l release %C revoke: %C\n"),
                       ep.c_str(), e.what()));
        }
        // 2. Deprovision (clears creds + registry + VPN IP; clears the
        //    provision/deprovision triggers as its one-shot tail).
        handle_deprovision(ep);
        // 3. Audit (append-only).
        try {
            auto aud = nlohmann::json::parse(ds_str(ds, "cloud.transfer.audit", "[]"));
            if (!aud.is_array()) aud = nlohmann::json::array();
            aud.push_back({{"serial", ep}, {"action", "release"},
                           {"revoked", revoked},
                           {"ts", static_cast<std::int64_t>(ACE_OS::time(nullptr))}});
            ds.set("cloud.transfer.audit", data_store::Value{aud.dump()});
        } catch (const std::exception&) {}
        // 4. Queue the serial for cloud telemetry-history purge. iot-cloudd has
        //    no mongo driver, so it appends to a file in the shared spool volume
        //    that the mongo-capable iot-telemetry-ingest sidecar consumes
        //    (db.telemetry.deleteMany({endpoint})). Best-effort + a no-op when the
        //    telemetry profile (spool volume) isn't deployed. One serial per line.
        {
            const std::string dir = "/var/lib/iot/telemetry-spool";
            ::mkdir(dir.c_str(), 0775);
            std::ofstream pf(dir + "/purge.list", std::ios::app);
            if (pf) pf << ep << "\n";
        }
        // 5. One-shot: clear the trigger.
        ds.set("cloud.transfer.release.request", data_store::Value{std::string("")});
    };

    // Startup self-heal: honor a deprovision request left pending in ds (the
    // edge-triggered watch won't replay it), then sync so cloud.endpoints
    // reflects the removal immediately instead of after the first periodic tick.
    if (auto pending = ds_str(ds, "cloud.deprovision.request", ""); !pending.empty()) {
        ACE_DEBUG((LM_INFO,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l honoring pending deprovision "
                            "request '%C' from ds at startup\n"), pending.c_str()));
        handle_deprovision(pending);
        sync_endpoints_to_ds(ds, ep_reg);
    }
    // Same for a transfer-out release left pending across a restart.
    if (auto pending = ds_str(ds, "cloud.transfer.release.request", ""); !pending.empty()) {
        ACE_DEBUG((LM_INFO,
                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l honoring pending transfer "
                            "release '%C' from ds at startup\n"), pending.c_str()));
        handle_release(pending);
        sync_endpoints_to_ds(ds, ep_reg);
    }

    // ── Main loop ─────────────────────────────────────────────────
    // Block on recv_event() up to sync_interval seconds.  A provision
    // or deprovision request from iot-httpd wakes us immediately; a
    // timeout triggers the periodic endpoint sync to keep ds fresh.
    int sync_tick = 0;
    while (!g_stop.load()) {
        data_store::Client::Event ev;
        auto rs = ds.recv_event(ev, sync_interval * 1000);

        if (rs.ok) {
            // A watched key changed
            if (ev.key == "cloud.provision.request") {
                // Ignore an empty request: clearing the trigger (below) sets it
                // to "" and re-fires this watch; processing "" would provision a
                // bogus empty-serial endpoint.
                if (auto ep = data_store::to_string(ev.value); ep && !ep->empty()) {
                    ACE_DEBUG((LM_INFO,
                               ACE_TEXT("%D cloudd:thread:%t %M %N:%l provision request '%C'\n"),
                               ep->c_str()));

                    // Multi-tenant (Option B): the device is tenant-agnostic, so
                    // the request IS the bare serial. The target tenant comes from
                    // the cloud.provision.tenant carrier (set by the operator
                    // console alongside the request); empty ⇒ default. The cred
                    // row is tagged with it; the registry/DNAT key by the bare
                    // serial (globally unique) == what the device registers /rd as.
                    const std::string p_serial = *ep;
                    std::string p_tenant = ds_str(ds, "cloud.provision.tenant", "");
                    if (p_tenant.empty()) p_tenant = "default";

                    // Multi-tenant (P5): enforce the per-tenant device quota
                    // (cloud.tenants "max.devices"). A new serial over the cap is
                    // rejected; a re-provision of an existing one is allowed.
                    if (server::openvpn::tenant_at_capacity(
                            ds_str(ds, "cloud.tenants", "[]"),
                            ds_str(ds, "cloud.endpoint.credentials", "[]"),
                            p_tenant, p_serial)) {
                        ACE_ERROR((LM_WARNING,
                                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l provision "
                                            "rejected: tenant '%C' at capacity (%C)\n"),
                                   p_tenant.c_str(), p_serial.c_str()));
                        ds.set("cloud.provision.request",
                               data_store::Value{std::string("")});
                        continue;
                    }

                    // PSK provisioning (task M-wire): the endpoint name IS
                    // the raw serial. Read the engineer-pasted BS PSK from
                    // the carrier, mint a DM PSK, and upsert a per-endpoint
                    // credential record keyed by rpi<serial>@cloud.local.
                    // Clear the carrier afterwards (it held a secret).
                    const std::string bs_psk =
                        ds_str(ds, "cloud.provision.bs.psk", "");
                    if (!bs_psk.empty()) {
                        try {
                            // 128-bit (16-byte) DM PSK. tinydtls'
                            // TLS_PSK_WITH_AES_128_CCM_8 key buffer is 16 bytes,
                            // so a 32-byte PSK overflows it ("PSK exceeds caller
                            // buffer") and the DM handshake fails. Matches the
                            // 128-bit BS PSK.
                            const std::string dm_psk =
                                server::lwm2m::generate_psk_hex(16);
                            const std::string cur =
                                ds_str(ds, "cloud.endpoint.credentials", "[]");
                            const std::string next =
                                server::lwm2m::upsert_credential(
                                    cur, p_serial, bs_psk, dm_psk, p_tenant);
                            ds.set("cloud.endpoint.credentials",
                                   data_store::Value{next});
                            ds.set("cloud.provision.bs.psk",
                                   data_store::Value{std::string("")});
                            ACE_DEBUG((LM_INFO,
                                       ACE_TEXT("%D cloudd:thread:%t %M %N:%l stored "
                                                "credentials for %C (identity=%C)\n"),
                                       ep->c_str(),
                                       server::lwm2m::format_identity(
                                           p_serial).c_str()));
                        } catch (const std::exception& e) {
                            ACE_ERROR((LM_ERROR,
                                       ACE_TEXT("%D cloudd:thread:%t %M %N:%l credential "
                                                "provisioning for %C failed: %C\n"),
                                       ep->c_str(), e.what()));
                        }
                    }

                    // Mint a per-device VPN client cert (Phase 2) signed by
                    // the runtime CA and stash it in the credential record for
                    // LwM2M Object-2048 delivery (Phase 3). CN = the cloud
                    // formatted identity (bare); the tenant is stamped into the
                    // cert OU (P5b) for namespacing + revocation scoping.
                    if (cert_ca.have_ca()) {
                        const std::string cn =
                            server::lwm2m::format_identity(p_serial);
                        if (auto mc = cert_ca.mint_client(cn, p_tenant)) {
                            try {
                                const std::string cur =
                                    ds_str(ds, "cloud.endpoint.credentials", "[]");
                                const std::string next =
                                    server::lwm2m::upsert_vpn_cert(
                                        cur, p_serial, mc->ca_crt,
                                        mc->client_crt, mc->client_key);
                                ds.set("cloud.endpoint.credentials",
                                       data_store::Value{next});
                                // The mint recorded the cert in the CA database;
                                // persist it so the cert stays revocable across a
                                // restart / iot-vpn volume loss.
                                persist_ca_db();
                                ACE_DEBUG((LM_INFO,
                                           ACE_TEXT("%D cloudd:thread:%t %M %N:%l "
                                                    "minted+stored VPN client cert "
                                                    "for %C\n"), ep->c_str()));
                            } catch (const std::exception& e) {
                                ACE_ERROR((LM_ERROR,
                                           ACE_TEXT("%D cloudd:thread:%t %M %N:%l "
                                                    "store VPN cert for %C failed: "
                                                    "%C\n"), ep->c_str(), e.what()));
                            }
                        }
                    }

                    // Provision keyed by the (possibly tenant-qualified)
                    // bare serial — globally unique, == the device's /rd ep.
                    // P3c: a tenant device draws its tunnel IP from its tenant /24
                    // (when multi-tenant VPN is on); default tenant uses the base
                    // pool. The CCD reconcile below pins it; the loop's routing
                    // reconcile (DNAT + CCD) also re-runs on the registry change.
                    auto result = provisioner.provision(
                        p_serial, tenant_subnet_of(ds, p_tenant));
                    if (result.has_value()) {
                        // Tag the registry row with the tenant so cloud.endpoints
                        // carries it ("" == default).
                        ep_reg.update_tenant(
                            p_serial, p_tenant == "default" ? std::string() : p_tenant);
                        ACE_DEBUG((LM_INFO,
                                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l provisioned %C"
                                            " tun=%C proxy=%d\n"),
                                   result->endpoint.c_str(), result->tun_ip.c_str(),
                                   static_cast<int>(result->proxy_port)));
                    } else {
                        ACE_ERROR((LM_ERROR,
                                   ACE_TEXT("%D cloudd:thread:%t %M %N:%l provision failed"
                                            " '%C' (dup or exhausted)\n"),
                                   ep->c_str()));
                    }
                    // One-shot: clear the request + tenant carrier so a watch
                    // replay on cloudd restart doesn't re-provision (and
                    // resurrect) a since-deprovisioned endpoint.
                    ds.set("cloud.provision.request",
                           data_store::Value{std::string("")});
                    ds.set("cloud.provision.tenant",
                           data_store::Value{std::string("")});
                }
            } else if (ev.key == "cloud.deprovision.request") {
                if (auto ep = data_store::to_string(ev.value); ep && !ep->empty())
                    handle_deprovision(*ep);
            } else if (ev.key == "cloud.transfer.release.request") {
                if (auto ep = data_store::to_string(ev.value); ep && !ep->empty())
                    handle_release(*ep);
            } else if (ev.key == "log.level") {
                g_log.apply_level(ds);
                ACE_DEBUG((LM_INFO,
                           ACE_TEXT("%D cloudd:thread:%t %M %N:%l log level changed\n")));
            } else if (ev.key == "cloud.tenants") {
                reconcile_tenants(ds);        // assign VPN subnet(s) to new tenants
                rebuild_tenant_isolation(ds); // re-apply inter-tenant nft isolation
            } else if (ev.key == "cloud.lwm2m.registrations") {
                // lwm2m-dm published a registration change — fold online/
                // offline into the endpoint registry before the sync below.
                reconcile_registrations(ds, ep_reg);
            } else if (ev.key.rfind("cloud.vpn.", 0) == 0) {
                // A VPN server config knob changed (proto/port/cipher/…).
                // Rebuild the config from ds and reconfigure: a no-op (returns
                // false) when the rendered config is unchanged, so a redundant
                // write doesn't bounce a healthy tunnel. On a real change it
                // stops the child; we clear the crash-backoff (this is a
                // DELIBERATE restart, not a failure) and supervise_ovpn() brings
                // it back up with the new config — all on this main thread.
                if (ovpn.reconfigure(load_ovpn_cfg())) {
                    ACE_DEBUG((LM_INFO,
                               ACE_TEXT("%D cloudd:thread:%t %M %N:%l cloud.vpn.* "
                                        "changed ('%C') — restarting openvpn server "
                                        "with new config\n"), ev.key.c_str()));
                    ovpn_fails       = 0;
                    ovpn_last_start  = {};
                    ovpn_retry_after = {};
                    supervise_ovpn();
                }
            } else if (ev.key == "cloud.update.request") {
                // OTA: validate the request against the firmware manifest +
                // known endpoints, then emit per-endpoint jobs for lwm2m-dm.
                std::string reqJson;
                if (auto s = data_store::to_string(ev.value)) reqJson = *s;
                if (!reqJson.empty()) {
                    try {
                        auto req     = nlohmann::json::parse(reqJson);
                        auto serials = req.value("serials", nlohmann::json::array());
                        std::string url = req.value("url", "");
                        std::string sha = req.value("sha256", "");
                        std::string ver = req.value("version", "");
                        std::string pkg = req.value("pkg", "");
                        // Validate url against the manifest (and fill sha/ver).
                        bool known = false;
                        auto man = nlohmann::json::parse(
                            ds_str(ds, "cloud.firmware.manifest", "[]"));
                        if (man.is_array()) for (const auto& m : man) {
                            if (m.value("ipk_url", "") == url) {
                                known = true;
                                if (sha.empty()) sha = m.value("sha256",  "");
                                if (ver.empty()) ver = m.value("version", "");
                                if (pkg.empty()) pkg = m.value("pkg",     "");
                                break;
                            }
                        }
                        if (known && serials.is_array() && !url.empty()) {
                            auto epj = nlohmann::json::parse(
                                ds_str(ds, "cloud.endpoints", "[]"));
                            auto ep_known = [&epj](const std::string& s) {
                                if (epj.is_array()) for (const auto& e : epj)
                                    if (e.value("endpoint", "") == s) return true;
                                return false;
                            };
                            // Resolve a RELATIVE ipk_url (e.g. "/firmware/x.ipk")
                            // against the cloud's PUBLIC base so the download
                            // never depends on the VPN tunnel. Precedence:
                            //   1. explicit cloud.firmware.base.url, else
                            //   2. http://<host of cloud.dm.uri> — the same
                            //      public address the device already reaches for
                            //      DTLS (port 80, the published HTTP feed).
                            // An absolute ipk_url (has "://") is used verbatim
                            // (back-compat: an operator may still point at a CDN
                            // or, deliberately, the tunnel IP).
                            std::string abs = url;
                            if (url.find("://") == std::string::npos) {
                                std::string base =
                                    ds_str(ds, "cloud.firmware.base.url", "");
                                if (base.empty()) {
                                    std::string dm = ds_str(ds, "cloud.dm.uri", "");
                                    auto sp = dm.find("://");
                                    std::string host =
                                        (sp == std::string::npos) ? dm : dm.substr(sp + 3);
                                    auto c = host.find_first_of(":/");
                                    if (c != std::string::npos) host = host.substr(0, c);
                                    if (!host.empty()) base = "http://" + host;
                                }
                                while (!base.empty() && base.back() == '/')
                                    base.pop_back();
                                if (!base.empty())
                                    abs = base + (url.empty() || url[0] == '/'
                                                  ? url : "/" + url);
                            }
                            std::string fullUrl = abs +
                                (abs.find('?') == std::string::npos ? "?" : "&") +
                                "sha256=" + sha + "&version=" + ver;
                            // Campaign id: a monotonic per-push counter that
                            // stamps every job. lwm2m-dm keys "already pushed"
                            // on endpoint+cid, so re-pushing even the SAME
                            // version (fresh cid) re-sends — fixing the old
                            // grow-only endpoint@version guard that made a
                            // re-push a no-op until lwm2m-dm restarted. A
                            // persisted counter (not a clock) → unique across
                            // restarts and same-second double-pushes.
                            int cid = ds_int(ds, "cloud.update.seq", 0) + 1;
                            ds.set("cloud.update.seq",
                                   data_store::Value{static_cast<std::int32_t>(cid)});
                            nlohmann::json pending = nlohmann::json::array();
                            nlohmann::json status  = nlohmann::json::array();
                            for (const auto& s : serials) {
                                if (!s.is_string()) continue;
                                std::string serial = s.get<std::string>();
                                if (!ep_known(serial)) continue;
                                pending.push_back({{"endpoint", serial}, {"cid", cid},
                                    {"url", fullUrl}, {"sha256", sha}, {"version", ver},
                                    {"queued_at", std::chrono::duration_cast<
                                        std::chrono::seconds>(std::chrono::
                                        system_clock::now().time_since_epoch())
                                        .count()}});
                                // Snapshot the endpoint's current installed
                                // version: reconcile_registrations marks this job
                                // done (→100%) once /3/0/3 moves off this baseline,
                                // which is the only completion signal the cloud
                                // gets (the device restarts its reporter mid-apply).
                                const auto* cur = ep_reg.lookup_by_ep(serial);
                                status.push_back({{"serial", serial}, {"state", 1},
                                    {"result", 0}, {"version", ver}, {"pkg", pkg},
                                    {"ts", cid}, {"cid", cid},
                                    // Set by lwm2m-dm once the device answers.
                                    {"delivered", false},
                                    {"baseline", cur ? cur->installed_version
                                                     : std::string()}});
                            }
                            ds.set("cloud.update.pending",
                                   data_store::Value{pending.dump()});
                            ds.set("cloud.update.status",
                                   data_store::Value{status.dump()});
                            ACE_DEBUG((LM_INFO,
                                ACE_TEXT("%D cloudd:thread:%t %M %N:%l queued %u OTA "
                                         "job(s) ver=%C\n"),
                                static_cast<unsigned>(pending.size()), ver.c_str()));
                        } else {
                            ACE_ERROR((LM_ERROR,
                                ACE_TEXT("%D cloudd:thread:%t %M %N:%l OTA request "
                                         "rejected (unknown url or bad shape)\n")));
                        }
                    } catch (const std::exception& e) {
                        ACE_ERROR((LM_ERROR,
                            ACE_TEXT("%D cloudd:thread:%t %M %N:%l OTA request parse "
                                     "failed: %C\n"), e.what()));
                    }
                    ds.set("cloud.update.request", data_store::Value{std::string()});
                }
            } else if (ev.key == "cloud.update.abort") {
                // Cancel a stuck OTA campaign for one endpoint: drop its job from
                // cloud.update.pending (lwm2m-dm stops re-pushing Object 5) and
                // mark its status row cancelled (result 11). An in-flight opkg on
                // the device can't be interrupted — this stops the cloud
                // re-driving it and clears the stuck UI row.
                std::string serial;
                if (auto s = data_store::to_string(ev.value)) serial = *s;
                if (!serial.empty()) {
                    try {
                        auto pend = nlohmann::json::parse(
                            ds_str(ds, "cloud.update.pending", "[]"));
                        nlohmann::json np = nlohmann::json::array();
                        if (pend.is_array()) for (const auto& p : pend)
                            if (p.value("endpoint", std::string()) != serial)
                                np.push_back(p);
                        ds.set("cloud.update.pending", data_store::Value{np.dump()});

                        auto st = nlohmann::json::parse(
                            ds_str(ds, "cloud.update.status", "[]"));
                        bool ch = false;
                        if (st.is_array()) for (auto& row : st)
                            if (row.value("serial", std::string()) == serial &&
                                row.value("result", 0) == 0) {   // only in-flight
                                row["state"] = 0; row["result"] = 11;  // cancelled
                                ch = true;
                            }
                        if (ch) ds.set("cloud.update.status",
                                       data_store::Value{st.dump()});
                        ACE_DEBUG((LM_INFO,
                            ACE_TEXT("%D cloudd:thread:%t %M %N:%l OTA abort: %C\n"),
                            serial.c_str()));
                    } catch (const std::exception& e) {
                        ACE_ERROR((LM_ERROR,
                            ACE_TEXT("%D cloudd:thread:%t %M %N:%l OTA abort parse "
                                     "failed: %C\n"), e.what()));
                    }
                    ds.set("cloud.update.abort", data_store::Value{std::string()});
                }
            }
            // Sync after every event so the UI sees changes quickly, then
            // rebuild the DNAT ruleset from the fresh endpoint set (a
            // provision/deprovision/online-change may have added/removed a
            // device → its cloud:<proxy_port> mapping must follow).
            sync_endpoints_to_ds(ds, ep_reg);
            reconcile_routing(ds, tun_dev);
            sync_tick = 0;
        } else {
            // recv_event timed out — periodic housekeeping
            supervise_ovpn();   // restart on crash / honor enable flips

            // Publish which devices have a live VPN tunnel (from the openvpn
            // management interface). lwm2m-dm reads this and stops pushing the
            // cert once the device's tunnel is up — the end-goal "done" signal,
            // and it needs no server→device request.
            {
                auto ips = poll_vpn_client_ips(ovpn_cfg.mgmt_port);
                nlohmann::json arr = nlohmann::json::array();
                for (const auto& kv : ips) arr.push_back(kv.first);
                ds.set("cloud.vpn.connected", data_store::Value{arr.dump()});

                // Record each connected endpoint's REAL openvpn-assigned IP as
                // dev_tun_ip (the DNAT targets it), keeping the registry-
                // allocated tun_ip for reference. Both surface in the cloud UI.
                // Match the registry endpoint to a connected client via
                // sanitize_cn(endpoint) == CN serial.
                bool ip_changed = false;
                for (const auto& e : ep_reg.list_all()) {
                    auto it = ips.find(
                        server::openvpn::CertAuthority::sanitize_cn(e.ep));
                    if (it != ips.end()) {
                        ip_changed |= ep_reg.update_dev_tun_ip(e.ep, it->second.vip);
                    } else {
                        // Tunnel down for this endpoint — clear the stale
                        // assigned IP so the cloud UI gates Launch UI off and
                        // the DNAT stops targeting a dead vip (dev_tun_ip is
                        // the per-device "VPN up" signal the UI keys on).
                        ip_changed |= ep_reg.update_dev_tun_ip(e.ep, "");
                    }
                    // NOTE: wan_ip (public/ISP IP) is NOT touched here anymore.
                    // It now comes from the LwM2M registration peer (reconcile_
                    // registrations), so it is VPN-independent + retained across
                    // a tunnel drop. The OpenVPN real-addr is the same NAT IP.
                }
                if (ip_changed) {
                    sync_endpoints_to_ds(ds, ep_reg);
                    reconcile_routing(ds, tun_dev);
                }
            }

            if (++sync_tick >= 3) {
                sync_tick = 0;
                // Safety-net reconcile in case a watch notification was missed.
                reconcile_registrations(ds, ep_reg);
                sync_endpoints_to_ds(ds, ep_reg);
                // Safety-net DNAT rebuild — also picks up a live
                // cloud.proxy.device.ui.port change.
                reconcile_routing(ds, tun_dev);
                expire_updates(ds);
                ds.set("cloud.vpn.port.next",
                       data_store::Value{static_cast<std::uint32_t>(proxy_port_start)});
                g_log.apply_level(ds);
            }
        }
    }

    {
        auto rs = ds.set("services.cloud.iot.cloudd.state",
                         data_store::Value{std::string("exited")});
        if (!rs.ok) {
            ACE_ERROR((LM_ERROR,
                       ACE_TEXT("%D cloudd:thread:%t %M %N:%l set cloudd.state=exited"
                                " failed: %C\n"),
                       rs.err.c_str()));
        }
    }
    g_ovpn_stats.close();
    ovpn.stop();
    g_ovpn_pid.store(0);
    ds.set("services.cloud.openvpn.server.state",
           data_store::Value{std::string("exited")});
    ACE_DEBUG((LM_INFO,
               ACE_TEXT("%D cloudd:thread:%t %M %N:%l stopped\n")));
    g_log.close();   // stop flush timer + final flush (ds still alive)
    return 0;
}
