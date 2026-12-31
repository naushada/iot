/// iot-httpd — HTTP REST API server for the iot data store (L18/D5).
///
/// Binds a listening socket on the configured ip:port, dispatches
/// connections to HttpSession instances registered with the reactor.
/// Handlers run inline on the reactor thread (v1 — ACE_Task pool is
/// FUP for long-poll / heavy handlers).
///
/// CLI:
///   iot-httpd [ds-socket=<path>] [http-ip=<ip>] [http-port=<N>]
///            [http-scheme=http|https]
///            [http-cert=<pem>] [http-key=<pem>] [http-ca=<pem>]
///
/// With http-scheme=https the server terminates TLS itself (cert + key
/// required; a CA bundle switches on mutual-TLS). Otherwise it speaks
/// plain HTTP/1.1, as before.

#include "auth.hpp"
#include "handler.hpp"
#include "router.hpp"
#include "session.hpp"
#include "shell.hpp"
#include "tls.hpp"
#include "worker.hpp"

#include "data_store/client.hpp"
#include "data_store/value.hpp"

#include <atomic>
#include <csignal>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>

#include <ace/INET_Addr.h>
#include <ace/Log_Msg.h>

#include "data_store/log_buffer.hpp"
#include "data_store/stats_publisher.hpp"
#include <ace/OS_NS_unistd.h>
#include <ace/Reactor.h>
#include <ace/SOCK_Acceptor.h>
#include <ace/Time_Value.h>

namespace {

std::atomic<bool> g_stop{false};

// ── Log ring buffer ────────────────────────────────────────────────
// Captures ACE log output → ds log.text for the cloud UI.
data_store::LogBuffer g_log("httpd", "log.text", "log.level.httpd");

void on_signal(int /*sig*/) {
    g_stop.store(true);
    ACE_Reactor::instance()->end_reactor_event_loop();
}

std::string arg_value(int argc, char** argv, std::string_view key) {
    for (int i = 1; i < argc; ++i) {
        std::string_view a{argv[i]};
        if (a.size() > key.size() + 1 &&
            a.substr(0, key.size()) == key &&
            a[key.size()] == '=') {
            return std::string(a.substr(key.size() + 1));
        }
    }
    return {};
}

// Raw snapshot of the hot-reloadable http.* keys (empty string = unset).
// Used to detect operator changes made via ds-cli at runtime (FUP-L18-2).
struct DsHttpCfg {
    std::string ip, port, scheme, cert, key, ca;
};

DsHttpCfg read_ds_http_cfg(data_store::Client& ds) {
    DsHttpCfg c;
    std::vector<data_store::Client::GetResult> got;
    auto rs = ds.get({"http.listen.ip", "http.listen.port", "http.listen.scheme",
                      "http.tls.cert", "http.tls.key", "http.tls.ca"}, got);
    if (rs.ok) {
        for (const auto& g : got) {
            if (!g.has_value) continue;
            if (g.key == "http.listen.ip") {
                if (auto s = data_store::to_string(g.value)) c.ip = *s;
            } else if (g.key == "http.listen.port") {
                if (auto n = data_store::to_uint32(g.value))
                    c.port = std::to_string(*n);
            } else if (g.key == "http.listen.scheme") {
                if (auto s = data_store::to_string(g.value)) c.scheme = *s;
            } else if (g.key == "http.tls.cert") {
                if (auto s = data_store::to_string(g.value)) c.cert = *s;
            } else if (g.key == "http.tls.key") {
                if (auto s = data_store::to_string(g.value)) c.key = *s;
            } else if (g.key == "http.tls.ca") {
                if (auto s = data_store::to_string(g.value)) c.ca = *s;
            }
        }
    }
    return c;
}

// cloud.proxy.ui.*, with `domain_arg` (ui-domain=) ahead of the stored domain.
http_server::origin::Config read_ui_origin(data_store::Client& ds,
                                           const std::string& domain_arg,
                                           bool tls) {
    namespace origin = http_server::origin;
    origin::Config c;
    c.tls = tls;
    std::string domain = domain_arg;
    std::vector<data_store::Client::GetResult> got;
    if (ds.get({origin::kDomainKey, origin::kSharedKey}, got).ok) {
        for (const auto& g : got) {
            if (!g.has_value) continue;
            if (g.key == origin::kDomainKey && domain.empty()) {
                if (auto s = data_store::to_string(g.value)) domain = *s;
            } else if (g.key == origin::kSharedKey) {
                if (auto b = data_store::to_bool(g.value)) c.shared_allowed = *b;
            }
        }
    }
    c.domain = origin::HostName(domain);
    return c;
}

} // namespace

int main(int argc, char** argv) {
    // ── Config: CLI args > data-store http.* keys > defaults ──
    std::string dsPath = arg_value(argc, argv, "ds-socket");
    if (dsPath.empty()) dsPath = "/var/run/iot/data_store.sock";

    std::string httpIpCli = arg_value(argc, argv, "http-ip");
    std::string httpIp = httpIpCli.empty() ? "0.0.0.0" : httpIpCli;

    std::string httpPortStr = arg_value(argc, argv, "http-port");
    int httpPort = 8080;
    if (!httpPortStr.empty()) {
        httpPort = std::atoi(httpPortStr.c_str());
    }

    // TLS config (CLI > data-store http.tls.* > off). https requires
    // cert + key; a CA bundle additionally enables mutual-TLS.
    std::string httpScheme = arg_value(argc, argv, "http-scheme");
    std::string tlsCert    = arg_value(argc, argv, "http-cert");
    std::string tlsKey     = arg_value(argc, argv, "http-key");
    std::string tlsCa      = arg_value(argc, argv, "http-ca");

    // Handler thread pool size (FUP-L18-1). 0 = run handlers inline on the
    // reactor thread (default; original behaviour). >0 off-loads handlers
    // so a blocking long-poll can't stall other connections.
    std::string workersStr = arg_value(argc, argv, "http-workers");
    int httpWorkers = 0;

    // ── Connect to ds-server ──────────────────────────────────
    // Register ACE log callback now that ACE is initialised
    g_log.start();

    // Retry the ds-server connect instead of exiting immediately. On a
    // host/daemon restart (where compose `depends_on` ordering is NOT
    // honored) httpd can come up before ds-server's socket exists; rather
    // than crash-restart-looping, wait for it. After ~60s of failures we
    // give up with exit 1 so Docker's restart policy surfaces a genuinely
    // dead ds-server.
    data_store::Client ds;
    {
        constexpr int kMaxAttempts = 60;  // ~60 × 1s
        int attempt = 0;
        for (;;) {
            auto cs = ds.connect(dsPath);
            if (cs.ok) {
                if (attempt > 0)
                    ACE_DEBUG((LM_INFO,
                               ACE_TEXT("%D httpd:thread:%t %M %N:%l ds-server "
                                        "connected after %d retr%C\n"),
                               attempt, attempt == 1 ? "y" : "ies"));
                break;
            }
            if (++attempt >= kMaxAttempts) {
                ACE_ERROR((LM_ERROR,
                           ACE_TEXT("%D httpd:thread:%t %M %N:%l ds-server connect "
                                    "to %C failed after %d attempts: %C\n"),
                           dsPath.c_str(), attempt, cs.err.c_str()));
                return 1;
            }
            ACE_DEBUG((LM_WARNING,
                       ACE_TEXT("%D httpd:thread:%t %M %N:%l ds-server connect to %C "
                                "not ready (%C); retry %d/%d in 1s\n"),
                       dsPath.c_str(), cs.err.c_str(), attempt, kMaxAttempts));
            ACE_OS::sleep(ACE_Time_Value(1));
        }
    }

    // Read http.* from data store (schema defaults apply if unset).
    // Only fill a field the CLI didn't already set (CLI takes precedence).
    {
        std::vector<data_store::Client::GetResult> got;
        auto rs = ds.get({"http.listen.ip", "http.listen.port",
                          "http.listen.scheme", "http.tls.cert",
                          "http.tls.key", "http.tls.ca", "http.workers"}, got);
        if (rs.ok) {
            for (const auto& g : got) {
                if (!g.has_value) continue;
                if (g.key == "http.listen.ip" && httpIpCli.empty()) {
                    if (auto s = data_store::to_string(g.value)) httpIp = *s;
                } else if (g.key == "http.listen.port" && httpPortStr.empty()) {
                    if (auto n = data_store::to_uint32(g.value))
                        httpPort = static_cast<int>(*n);
                } else if (g.key == "http.listen.scheme" && httpScheme.empty()) {
                    if (auto s = data_store::to_string(g.value)) httpScheme = *s;
                } else if (g.key == "http.tls.cert" && tlsCert.empty()) {
                    if (auto s = data_store::to_string(g.value)) tlsCert = *s;
                } else if (g.key == "http.tls.key" && tlsKey.empty()) {
                    if (auto s = data_store::to_string(g.value)) tlsKey = *s;
                } else if (g.key == "http.tls.ca" && tlsCa.empty()) {
                    if (auto s = data_store::to_string(g.value)) tlsCa = *s;
                } else if (g.key == "http.workers" && workersStr.empty()) {
                    if (auto n = data_store::to_uint32(g.value))
                        httpWorkers = static_cast<int>(*n);
                }
            }
        }
    }
    if (httpScheme.empty()) httpScheme = "http";
    if (!workersStr.empty()) httpWorkers = std::atoi(workersStr.c_str());
    if (httpWorkers < 0) httpWorkers = 0;

    // A redirect-only instance (redirect-https-port set) is by definition a
    // plain-http :80 listener that 301-redirects to https — it never terminates
    // TLS itself. Force scheme=http so it doesn't inherit http.listen.scheme=
    // https from the shared data store (the main https server's setting) and
    // then crash-loop demanding a cert/key it has no reason to hold.
    if (!arg_value(argc, argv, "redirect-https-port").empty())
        httpScheme = "http";

    // ── TLS context (shared by every https session) ───────────
    http_server::TlsContext tlsCtx;
    const http_server::TlsContext* tlsPtr = nullptr;
    if (httpScheme == "https") {
        if (tlsCert.empty() || tlsKey.empty()) {
            ACE_ERROR((LM_ERROR,
                       ACE_TEXT("%D httpd:thread:%t %M %N:%l https requires "
                                "http.tls.cert + http.tls.key\n")));
            return 1;
        }
        if (!tlsCtx.load_server(tlsCert, tlsKey, tlsCa)) {
            ACE_ERROR((LM_ERROR,
                       ACE_TEXT("%D httpd:thread:%t %M %N:%l TLS init failed: %C\n"),
                       tlsCtx.err().c_str()));
            return 1;
        }
        tlsPtr = &tlsCtx;
    } else if (httpScheme != "http") {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D httpd:thread:%t %M %N:%l unknown http.listen.scheme "
                            "'%C' (expected http|https)\n"),
                   httpScheme.c_str()));
        return 1;
    }

    // ── Auth ──────────────────────────────────────────────────
    http_server::SessionStore auth_store;

    // Load auth enable flag + admin password from data store.
    {
        std::vector<data_store::Client::GetResult> got;
        auto rs = ds.get({"http.auth.enabled"}, got);
        if (rs.ok && !got.empty() && got[0].has_value) {
            if (auto b = data_store::to_bool(got[0].value))
                auth_store.set_enabled(*b);
        }
    }

    // Session cookie name (http.auth.cookie.name). MUST differ between two
    // iot-httpd instances on the same host/domain but different ports (the
    // cloud UI and a device UI reverse-proxied through it) — cookies ignore
    // ports, so a shared name makes logging into one clobber the other. The
    // cloud seeds "iot-cloud-session"; device keeps the default "iot-session".
    {
        std::vector<data_store::Client::GetResult> got;
        auto rs = ds.get({"http.auth.cookie.name"}, got);
        if (rs.ok && !got.empty() && got[0].has_value) {
            if (auto s = data_store::to_string(got[0].value))
                auth_store.set_cookie_name(*s);
        }
    }

    // ── Device UI hosts (apps/docs/tdd-device-ui-origin-isolation.md) ──
    // Read once: the login check and the router must agree on which hosts are
    // devices'.
    const http_server::origin::Config ui_origin = read_ui_origin(
        ds, arg_value(argc, argv, "ui-domain"), httpScheme == "https");
    if (ui_origin.isolated()) {
        auth_store.set_cookie_name("__Host-" + auth_store.cookie_name());
    }

    // ── Remote shell (device-ui Terminal) ─────────────────────
    // forkpty-backed shell behind /api/v1/shell/* (Admin-gated + the
    // http.shell.enabled master switch, both re-checked per request). The
    // manager owns live PTY sessions + an idle reaper; read its two
    // tunables now (operator changes are re-applied on each /shell/open).
    int shellIdleSec = 300;
    std::size_t shellMaxSessions = 4;
    {
        std::vector<data_store::Client::GetResult> got;
        auto rs = ds.get({"http.shell.idle.sec",
                          "http.shell.max.sessions"}, got);
        if (rs.ok) {
            for (const auto& g : got) {
                if (!g.has_value) continue;
                if (g.key == "http.shell.idle.sec") {
                    if (auto n = data_store::to_uint32(g.value))
                        shellIdleSec = static_cast<int>(*n);
                } else if (g.key == "http.shell.max.sessions") {
                    if (auto n = data_store::to_uint32(g.value))
                        if (*n > 0) shellMaxSessions =
                            static_cast<std::size_t>(*n);
                }
            }
        }
    }
    http_server::ShellManager shell_mgr(shellMaxSessions, shellIdleSec);

    // ── Static file serving (SPA) ─────────────────────────────
    std::string wwwDir = arg_value(argc, argv, "www-dir");
    if (wwwDir.empty()) {
        // Default: look for iot-ui/dist/iot-ui relative to the
        // http-server binary, or next to the repo root.
        wwwDir = "/usr/share/iot/www";
    }

    // ── Firmware feed (OTA .ipk) ──────────────────────────────
    // Optional: serve a firmware directory at /firmware/ so devices can
    // pull .ipk packages over the VPN tunnel (cloud role). Off by default.
    std::string fwDir = arg_value(argc, argv, "firmware-dir");

    // ── Router + handlers ─────────────────────────────────────
    http_server::Router router;
    if (!wwwDir.empty()) router.set_static_dir(wwwDir);
    if (!fwDir.empty()) router.set_firmware_dir("/firmware/", fwDir);
    http_server::install_handlers(router, &ds, &auth_store, fwDir);

    // ── Telemetry history spool (cloud-only, §3b) ─────────────
    // Mirror each cloud.vehicle.telemetry snapshot to an append-only NDJSON
    // spool that the iot-telemetry-ingest sidecar bulk-loads into Mongo (the
    // 60-day store). One doc per poll cycle — {ts, endpoints:[...]} — built by
    // string-wrapping the raw ds array value, so no JSON re-parse here. The key
    // exists only on the cloud, so on a device this watch simply never fires
    // (same binary, no #ifdef). The callback runs on the ds listener thread;
    // each fire opens+appends+closes (O_APPEND), so the sidecar can safely
    // rename the spool out from under us between fires.
    data_store::Client::WatchHandle wh_telem = data_store::Client::kInvalidHandle;
    ds.watch(std::string("cloud.vehicle.telemetry"),
        [](const data_store::Client::Event& e) {
            auto sv = data_store::to_string(e.value);
            if (!sv || sv->empty() || *sv == "[]") return;  // skip empties
            std::ofstream f("/var/lib/iot/telemetry-spool/spool.ndjson",
                            std::ios::app);
            if (f) f << "{\"ts\":" << static_cast<long>(::time(nullptr))
                     << ",\"endpoints\":" << *sv << "}\n";
        }, &wh_telem);

    // Per-device UI reverse proxy at /dev/<ep>/ (cloud-only effect; on a device
    // there is no cloud.endpoints so any /dev/ hit just 502s).
    http_server::install_proxy_handler(router, &ds, &auth_store, ui_origin);
    // Device-ui Terminal: /api/v1/shell/* (Admin + http.shell.enabled gated).
    http_server::install_shell_handlers(router, &ds, &auth_store, &shell_mgr);

    // Optional HTTPS-redirect mode: when redirect-https-port is set, this
    // (plain-http) instance 301-redirects every request to https://<host>:
    // <port>. Used by the :80 redirector container that bounces clients to
    // the :443 https server.
    {
        std::string rport = arg_value(argc, argv, "redirect-https-port");
        if (!rport.empty()) {
            int p = std::atoi(rport.c_str());
            if (p > 0) router.set_https_redirect(p);
        }
    }

    // ── Handler thread pool (FUP-L18-1) ───────────────────────
    // 0 workers → handlers run inline on the reactor thread (default).
    http_server::WorkerPool pool(static_cast<std::size_t>(httpWorkers));
    pool.start();

    // ── Acceptor ──────────────────────────────────────────────
    // Hand-rolled accept loop rather than ACE_Acceptor<HttpSession>: the
    // latter requires a default-constructible session, but HttpSession needs
    // the router (and TLS context). We open a plain ACE_SOCK_Acceptor and
    // poll it non-blocking in the event loop below, constructing each session
    // with its dependencies.
    ACE_INET_Addr addr(httpPort, httpIp.c_str());
    ACE_SOCK_Acceptor sock_acceptor;
    if (sock_acceptor.open(addr, 1) == -1) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D httpd:thread:%t %M %N:%l bind %C:%d failed "
                            "(errno=%d)\n"),
                   httpIp.c_str(), httpPort, errno));
        return 1;
    }

    ACE_DEBUG((LM_INFO,
               ACE_TEXT("%D httpd:thread:%t %M %N:%l listening on %C://%C:%d "
                        "ds=%C%C workers=%d\n"),
               httpScheme.c_str(), httpIp.c_str(), httpPort, dsPath.c_str(),
               (tlsPtr && tlsCtx.mtls()) ? " (mTLS)" : "", httpWorkers));

    // Self-report running state to ds so the Services page shows live status.
    {
        auto rs = ds.set("services.cloud.iot.httpd.state",
                         data_store::Value{std::string("running")});
        if (!rs.ok) {
            ACE_ERROR((LM_ERROR,
                       ACE_TEXT("%D httpd:thread:%t %M %N:%l set httpd.state=running"
                                " failed: %C\n"),
                       rs.err.c_str()));
        }
    }

    // Publish the baked-in release version so the UI can show what's running.
    // After an OTA, iot-swupdate restarts iot-httpd and the new binary writes
    // its new version here — so iot.version always reflects what's installed.
#ifndef IOT_VERSION
#define IOT_VERSION "unknown"
#endif
    ds.set("iot.version", data_store::Value{std::string(IOT_VERSION)});
    ACE_DEBUG((LM_INFO, ACE_TEXT("%D httpd:thread:%t %M %N:%l iot.version=%C\n"),
               IOT_VERSION));

    // Push startup logs immediately so the cloud UI can tail them.
    g_log.flush(ds);
    // Periodic log flush via LogBuffer's own ACE reactor timer (same
    // pattern as StatsPublisher) instead of flushing from the loop below.
    g_log.open(ds, 10, 200);

    // ── Resource telemetry (L22) ──────────────────────────────────
    // Publish this container's CPU/mem/fd/threads every 10s. iot-httpd
    // already pumps the singleton reactor in the loop below, so the timer
    // fires there — no extra thread (run_reactor_thread=false).
    data_store::StatsPublisher g_stats(
        "services.cloud.iot.httpd",
        [&ds](const std::vector<data_store::KV>& kv) { ds.set(kv); });
    if (g_stats.open(data_store::StatsPublisher::STATS_FLUSH_SEC,
                     /*run_reactor_thread=*/false) != 0) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D httpd:thread:%t %M %N:%l stats publisher "
                            "open failed\n")));
    }

    // The SAME binary serves the cloud and the device, but the two UIs read
    // different key namespaces: the cloud Services page reads the flat
    // services.cloud.iot.httpd.* above, while the DEVICE Services page reads
    // the nested services.<name>.* block. Publish under the device name too, so
    // the web server appears on its own Services page instead of being the one
    // daemon that is invisible there. Cheap: 5 extra keys every 10s.
    ds.set(std::string("services.httpd.state"),
           data_store::Value{std::string("running")});
    data_store::StatsPublisher g_stats_device(
        "services.httpd",
        [&ds](const std::vector<data_store::KV>& kv) { ds.set(kv); });
    if (g_stats_device.open(data_store::StatsPublisher::STATS_FLUSH_SEC,
                            /*run_reactor_thread=*/false) != 0) {
        ACE_ERROR((LM_ERROR,
                   ACE_TEXT("%D httpd:thread:%t %M %N:%l device stats publisher "
                            "open failed\n")));
    }

    // The listening socket is polled directly via non-blocking accept() in
    // the loop below; only the per-connection sessions are registered with
    // the reactor (for their READ events).
    ::signal(SIGINT,  on_signal);
    ::signal(SIGTERM, on_signal);
    ::signal(SIGPIPE, SIG_IGN);

    // ── Hot-reload (FUP-L18-2) ────────────────────────────────
    // Poll the hot-reloadable http.* keys; when an operator changes one via
    // ds-cli at runtime, apply it without a restart. ds values are
    // authoritative at runtime (CLI args are startup defaults). http.workers
    // is NOT hot-reloadable — resizing the pool needs a restart.
    DsHttpCfg lastDs = read_ds_http_cfg(ds);

    // Rebuild the TLS context from the current effective scheme/cert/key/ca.
    // On https, SSL_new() in live TlsConns holds a ref to the old SSL_CTX, so
    // swapping tlsCtx is safe: existing connections keep their cert until they
    // close; new ones use the rotated cert. A failed load keeps the old.
    auto reload_tls = [&]() {
        if (httpScheme == "https") {
            if (tlsCert.empty() || tlsKey.empty()) {
                ACE_ERROR((LM_ERROR,
                           ACE_TEXT("%D httpd:thread:%t %M %N:%l reload: https needs "
                                    "cert+key — keeping current\n")));
                return;
            }
            http_server::TlsContext fresh;
            if (!fresh.load_server(tlsCert, tlsKey, tlsCa)) {
                ACE_ERROR((LM_ERROR,
                           ACE_TEXT("%D httpd:thread:%t %M %N:%l reload: TLS load "
                                    "failed: %C — keeping current\n"),
                           fresh.err().c_str()));
                return;
            }
            tlsCtx = std::move(fresh);
            tlsPtr = &tlsCtx;
            ACE_DEBUG((LM_INFO,
                       ACE_TEXT("%D httpd:thread:%t %M %N:%l TLS reloaded "
                                "(mtls=%d)\n"), tlsCtx.mtls()));
        } else {
            tlsPtr = nullptr;
            ACE_DEBUG((LM_INFO,
                       ACE_TEXT("%D httpd:thread:%t %M %N:%l scheme=http — TLS off "
                                "for new connections\n")));
        }
    };

    // Re-bind the listening socket to a new ip:port. Open the new one first
    // and only swap on success, so a failed bind (e.g. port in use) leaves
    // the current listener serving.
    auto rebind = [&]() {
        ACE_INET_Addr na(httpPort, httpIp.c_str());
        ACE_SOCK_Acceptor fresh;
        if (fresh.open(na, 1) == -1) {
            ACE_ERROR((LM_ERROR,
                       ACE_TEXT("%D httpd:thread:%t %M %N:%l reload: bind %C:%d "
                                "failed (errno=%d) — keeping current\n"),
                       httpIp.c_str(), httpPort, errno));
            return;
        }
        sock_acceptor.close();
        sock_acceptor.set_handle(fresh.get_handle());
        fresh.set_handle(ACE_INVALID_HANDLE);
        ACE_DEBUG((LM_INFO,
                   ACE_TEXT("%D httpd:thread:%t %M %N:%l re-bound to %C:%d\n"),
                   httpIp.c_str(), httpPort));
    };

    int reload_tick = 0;
    constexpr int kReloadEvery = 40;  // 40 * 50ms ≈ 2s
    while (!g_stop.load()) {
        // Reset each iteration: handle_events() decrements the timeout in place
        // (ACE_Countdown_Time), so a shared value drains to zero and the reactor
        // then busy-spins at ~100% CPU.
        ACE_Time_Value tv(0, 50 * 1000);  // 50ms tick for accept
        // Accept pending connections
        ACE_SOCK_Stream stream;
        ACE_INET_Addr peer;
        ACE_Time_Value accept_tv(0, 0);  // non-blocking
        if (sock_acceptor.accept(stream, &peer, &accept_tv) != -1) {
            auto* session =
                new http_server::HttpSession(router, tlsPtr, &pool,
                                             &auth_store);
            session->set_handle(stream.get_handle());
            stream.set_handle(ACE_INVALID_HANDLE);
            if (ACE_Reactor::instance()->register_handler(
                    session, ACE_Event_Handler::READ_MASK) == -1) {
                delete session;
            }
        }

        // Run reactor event loop (one tick)
        int rc = ACE_Reactor::instance()->handle_events(tv);
        if (rc < 0 && errno != EINTR) {
            ACE_ERROR((LM_ERROR,
                       ACE_TEXT("%D httpd:thread:%t %M %N:%l handle_events "
                                "rc=%d errno=%d\n"), rc, errno));
            break;
        }

        // Deliver any worker-computed responses on this (the reactor) thread.
        // Workers queue a deliver_response() callback per finished request;
        // draining here is the reliable handoff that replaced the lossy
        // reactor notify() dispatch. No-op when running inline (0 workers).
        pool.drain_reactor();

        // ~Every 2s, check for operator config changes via the data store.
        // Also sweep expired sessions and reload auth config every ~60s.
        if (++reload_tick >= kReloadEvery) {
            reload_tick = 0;
            static int auth_tick = 0;
            if (++auth_tick >= 30) {  // ~60s
                auth_tick = 0;
                auth_store.sweep_expired();
                // Reload auth.enabled
                std::vector<data_store::Client::GetResult> got;
                auto rs = ds.get({"http.auth.enabled"}, got);
                if (rs.ok && !got.empty() && got[0].has_value) {
                    if (auto b = data_store::to_bool(got[0].value))
                        auth_store.set_enabled(*b);
                }
                // Reload the session cookie name (the cloud seeds a distinct
                // name; pick it up regardless of cloudd/httpd start order).
                std::vector<data_store::Client::GetResult> cgot;
                auto crs = ds.get({"http.auth.cookie.name"}, cgot);
                if (crs.ok && !cgot.empty() && cgot[0].has_value) {
                    if (auto s = data_store::to_string(cgot[0].value))
                        auth_store.set_cookie_name(*s);
                }
                // Password hash is reloaded on each login attempt
                // (stateless — no cache to invalidate).

                g_log.apply_level(ds);
            }
            DsHttpCfg cur = read_ds_http_cfg(ds);
            bool tlsDirty = false, listenDirty = false;
            // Update the effective values for keys the operator changed.
            // A non-empty scheme/ip/port is required to take effect; tls
            // paths may change freely (reload_tls validates).
            if (cur.scheme != lastDs.scheme && !cur.scheme.empty()) {
                httpScheme = cur.scheme; tlsDirty = true;
            }
            if (cur.cert != lastDs.cert) { tlsCert = cur.cert; tlsDirty = true; }
            if (cur.key  != lastDs.key)  { tlsKey  = cur.key;  tlsDirty = true; }
            if (cur.ca   != lastDs.ca)   { tlsCa   = cur.ca;   tlsDirty = true; }
            if (cur.ip != lastDs.ip && !cur.ip.empty()) {
                httpIp = cur.ip; listenDirty = true;
            }
            if (cur.port != lastDs.port && !cur.port.empty()) {
                httpPort = std::atoi(cur.port.c_str()); listenDirty = true;
            }
            lastDs = cur;
            if (tlsDirty) reload_tls();
            if (listenDirty) rebind();

            // http.workers can't be hot-resized (the pool is fixed-size), so
            // apply an operator change by cleanly self-restarting — the new
            // process rebuilds the pool at the new size. The cloud httpd restarts
            // via compose `restart: unless-stopped`; the device unit uses
            // Restart=always. The UI's long-poll reconnects after the ~2s cycle.
            {
                std::vector<data_store::Client::GetResult> wgot;
                auto wrs = ds.get({"http.workers"}, wgot);
                if (wrs.ok && !wgot.empty() && wgot[0].has_value) {
                    if (auto n = data_store::to_int32(wgot[0].value);
                        n && *n >= 0 &&
                        static_cast<std::size_t>(*n) != pool.size()) {
                        ACE_DEBUG((LM_INFO,
                                   ACE_TEXT("%D httpd:thread:%t %M %N:%l "
                                            "http.workers %u->%d changed; "
                                            "restarting to apply\n"),
                                   static_cast<unsigned>(pool.size()), *n));
                        g_stop.store(true);
                    }
                }
            }
        }
    }

    ACE_DEBUG((LM_INFO,
               ACE_TEXT("%D httpd:thread:%t %M %N:%l shutting down\n")));
    {
        auto rs = ds.set("services.cloud.iot.httpd.state",
                         data_store::Value{std::string("exited")});
        if (!rs.ok) {
            ACE_ERROR((LM_ERROR,
                       ACE_TEXT("%D httpd:thread:%t %M %N:%l set httpd.state=exited"
                                " failed: %C\n"),
                       rs.err.c_str()));
        }
    }
    g_log.close();   // stop flush timer + final flush (ds still alive)
    // Join the workers before tearing down the reactor/sessions so no
    // in-flight handler is left holding a session that's about to vanish.
    pool.stop();
    sock_acceptor.close();
    return 0;
}
