/// Per-device UI reverse proxy (design: apps/docs/tdd-device-ui-path-proxy.md).
///
/// Serves each device's web UI through the cloud, proxied over the VPN tun to
/// dev_tun_ip:<ui_port> or through iot-relayd (relay_route.h).
///
/// With cloud.proxy.ui.domain set, each device has its own host, so its pages
/// cannot use the operator's console session
/// (apps/docs/tdd-device-ui-origin-isolation.md). /dev/<ep>/ on the console then
/// only hands the operator over to that host, where the device is served from /.
///
/// Without a domain it is refused, unless cloud.proxy.ui.shared.origin accepts
/// serving devices under /dev/<endpoint>/ on the console's origin.
///
/// Three rewrites make the device SPA (built with <base href="/">, empty
/// apiUrl, relative <script> tags) work under the prefix with no per-device
/// rebuild:
///   1. request path strip   /dev/<ep>/foo -> GET /foo upstream
///   2. <base href> inject    "/" -> "/dev/<ep>/"  (relative assets resolve back)
///   3. Set-Cookie Path       "/" -> "/dev/<ep>/"  (per-device cookie isolation)
///
/// Gated behind the cloud operator session and tenant; resolves <ep> ->
/// dev_tun_ip from cloud.endpoints (SSRF-safe: only known tunnel IPs, fixed
/// upstream port). A device with no tunnel but the relay not switched off is reached
/// through iot-relayd (relay_route.h).

#include "handler.hpp"
#include "router.hpp"
#include "auth.hpp"
#include "relay_route.h"
#include "tenant_scope.hpp"

#include <chrono>
#include <cctype>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <ace/INET_Addr.h>
#include <ace/Log_Msg.h>
#include <ace/SOCK_Connector.h>
#include <ace/SOCK_Stream.h>
#include <ace/Time_Value.h>

#include <nlohmann/json.hpp>

#include "data_store/client.hpp"
#include "data_store/value.hpp"

namespace http_server {

namespace {

using json = nlohmann::json;

constexpr const char* kPrefix = "/dev/";

// Percent-decode a URL path segment (the encoded endpoint name).
std::string url_decode(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size() &&
            std::isxdigit(static_cast<unsigned char>(s[i + 1])) &&
            std::isxdigit(static_cast<unsigned char>(s[i + 2]))) {
            auto hex = [](char c) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                return (c >= 'a') ? (c - 'a' + 10) : (c - '0');
            };
            out.push_back(static_cast<char>(hex(s[i + 1]) * 16 + hex(s[i + 2])));
            i += 2;
        } else if (s[i] == '+') {
            out.push_back(' ');
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

std::string ds_str(data_store::Client* ds, const std::string& key,
                   const std::string& dflt) {
    std::vector<data_store::Client::GetResult> got;
    if (ds && ds->get({key}, got).ok && !got.empty() && got[0].has_value)
        if (auto s = data_store::to_string(got[0].value)) return *s;
    return dflt;
}

int ds_int(data_store::Client* ds, const std::string& key, int dflt) {
    std::vector<data_store::Client::GetResult> got;
    if (ds && ds->get({key}, got).ok && !got.empty() && got[0].has_value)
        if (auto n = data_store::to_int32(got[0].value)) return *n;
    return dflt;
}

bool is_hop_header(const std::string& k) {
    return k == "host" || k == "connection" || k == "keep-alive" ||
           k == "proxy-connection" || k == "transfer-encoding" ||
           k == "upgrade" || k == "content-length";
}

// Drop the cloud session cookie from a Cookie header before forwarding upstream,
// so the operator's cloud session token never leaves the cloud for the device.
std::string strip_cookie(const std::string& cookie_hdr, const std::string& name) {
    std::string out;
    std::size_t i = 0;
    while (i < cookie_hdr.size()) {
        std::size_t semi = cookie_hdr.find(';', i);
        std::string pair = cookie_hdr.substr(i, semi == std::string::npos
                                                 ? std::string::npos : semi - i);
        // trim leading spaces
        std::size_t s = pair.find_first_not_of(' ');
        std::string trimmed = (s == std::string::npos) ? "" : pair.substr(s);
        std::size_t eq = trimmed.find('=');
        std::string key = (eq == std::string::npos) ? trimmed : trimmed.substr(0, eq);
        if (key != name && !trimmed.empty()) {
            if (!out.empty()) out += "; ";
            out += trimmed;
        }
        if (semi == std::string::npos) break;
        i = semi + 1;
    }
    return out;
}

// Open a connection to dev_tun_ip:port, send `request`, read the full response
// until EOF (we send Connection: close). Returns false on connect/timeout error.
bool upstream_exchange(const std::string& ip, std::uint16_t port,
                       const std::string& request, std::string& response,
                       std::chrono::seconds wait) {
    ACE_INET_Addr addr(port, ip.c_str());
    ACE_SOCK_Connector conn;
    ACE_SOCK_Stream stream;
    ACE_Time_Value ct(5, 0);   // connect timeout
    if (conn.connect(stream, addr, &ct) != 0) return false;

    if (stream.send_n(request.data(), request.size()) < 0) {
        stream.close();
        return false;
    }
    char buf[8192];
    ACE_Time_Value rt(static_cast<time_t>(wait.count()), 0);
    for (;;) {
        ssize_t n = stream.recv(buf, sizeof(buf), &rt);
        if (n > 0) { response.append(buf, static_cast<std::size_t>(n)); continue; }
        break;     // 0 = EOF (peer closed), <0 = timeout/error
    }
    stream.close();
    return !response.empty();
}

HttpResponse simple(int status, const std::string& ctype, const std::string& body) {
    HttpResponse r;
    r.status = status;
    r.content_type = ctype;
    r.body = body;
    return r;
}

HttpResponse redirect(const std::string& location) {
    HttpResponse r;
    r.status = 302;
    r.content_type = "text/plain";
    r.headers["Location"] = location;
    return r;
}

// A device's Set-Cookie kept to its own host: without Domain, and never one of
// the names this server uses. Nothing to set for those.
std::optional<std::string> host_only_cookie(const std::string& value) {
    std::string out;
    std::size_t i = 0;
    bool first = true;
    while (i <= value.size()) {
        std::size_t semi = value.find(';', i);
        if (semi == std::string::npos) semi = value.size();
        std::string part = value.substr(i, semi - i);
        const std::size_t s = part.find_first_not_of(' ');
        part = (s == std::string::npos) ? std::string() : part.substr(s);
        std::string key = part.substr(0, part.find('='));
        for (auto& c : key) c = static_cast<char>(
            std::tolower(static_cast<unsigned char>(c)));
        if (first && key.rfind("__host-", 0) == 0) return std::nullopt;
        if (!part.empty() && (first || key != "domain")) {
            if (!out.empty()) out += "; ";
            out += part;
        }
        first = false;
        i = semi + 1;
    }
    return out;
}

std::string url_encode(const std::string& s) {
    static constexpr char kDigits[] = "0123456789ABCDEF";
    std::string out;
    for (const char c : s) {
        const auto u = static_cast<unsigned char>(c);
        if (std::isalnum(u) || c == '-' || c == '_' || c == '.' || c == '~') {
            out += c;
        } else {
            out += '%';
            out += kDigits[u >> 4];
            out += kDigits[u & 0x0f];
        }
    }
    return out;
}

std::string header(const HttpParser::Request& req, const char* name) {
    const auto it = req.headers.find(name);
    return it == req.headers.end() ? std::string() : it->second;
}

// What the browser used. A proxy in front says so; otherwise it is our own.
std::string scheme(const HttpParser::Request& req, const origin::Config& config) {
    const std::string forwarded = header(req, "x-forwarded-proto");
    if (forwarded == "http" || forwarded == "https") return forwarded;
    return config.tls ? "https" : "http";
}

// The device whose host has this label, or empty.
std::string endpoint_for(data_store::Client* ds, const origin::Config& config,
                         const std::string& label) {
    const auto rows = json::parse(ds_str(ds, "cloud.endpoints", "[]"),
                                  nullptr, false);
    if (!rows.is_array()) return {};
    for (const auto& row : rows) {
        if (!row.is_object()) continue;
        const auto name = row.find("endpoint");
        if (name == row.end() || !name->is_string()) continue;
        const auto ep = name->get<std::string>();
        if (origin::Label(ep) == label) return ep;
    }
    return {};
}

relay::Route choose(data_store::Client* ds, const std::string& tenant,
                    const std::string& ep) {
    return relay::Choose(
        scope_endpoints_json(ds_str(ds, "cloud.endpoints", "[]"), tenant),
        ds_str(ds, relay::kDisabledKey, "[]"), ep);
}

HttpResponse no_route(const relay::Route& route, const std::string& ep) {
    return route.kind == relay::Route::Kind::kUnknown
               ? simple(404, "text/plain", "endpoint not found")
               : simple(502, "text/plain",
                        "device tunnel is down (no route to " + ep + ")");
}

bool reachable(const relay::Route& route) {
    return route.kind == relay::Route::Kind::kTunnel ||
           route.kind == relay::Route::Kind::kRelay;
}

// Send one request on to a device and rewrite its reply. `tail` is the path on
// the device and `prefix` the browser's path to the device's "/".
HttpResponse forward(const HttpParser::Request& req, data_store::Client* ds,
                     SessionStore* auth, const relay::Route& route,
                     const std::string& ep, const std::string& tail,
                     const std::string& prefix, bool isolated) {
        const bool relayed = route.kind == relay::Route::Kind::kRelay;
        const std::string ip = relayed ? "127.0.0.1" : route.tunnel_ip;
        const auto ui_port = static_cast<std::uint16_t>(
            relayed ? relay::kProxyPort
                    : ds_int(ds, "cloud.proxy.device.ui.port", 8080));
        const bool cancel =
            relayed && req.method == "POST" && tail == relay::kCancelPath;

        // ── build the upstream request ─────────────────────────────
        std::string out = req.method + " " + tail + " HTTP/1.1\r\n";
        out += "Host: " + ip + "\r\n";
        if (relayed) out += "X-Relay-Endpoint: " + ep + "\r\n";
        if (cancel) out += "X-Relay-Action: cancel\r\n";
        for (const auto& h : req.headers) {
            // A browser must not name the board or the action itself.
            if (is_hop_header(h.first) || relay::IsRelayHeader(h.first))
                continue;
            // They would name this device's host, which it does not know.
            if (isolated && (h.first == "origin" || h.first == "referer"))
                continue;
            if (h.first == "cookie") {
                std::string c = auth ? strip_cookie(h.second, auth->cookie_name())
                                     : h.second;
                c = strip_cookie(c, origin::kSessionCookie);
                if (!c.empty()) out += "Cookie: " + c + "\r\n";
                continue;
            }
            out += h.first + ": " + h.second + "\r\n";
        }
        out += "Connection: close\r\n";
        if (!req.body.empty())
            out += "Content-Length: " + std::to_string(req.body.size()) + "\r\n";
        out += "\r\n";
        out += req.body;

        // ── exchange ───────────────────────────────────────────────
        std::string raw;
        // Over the tunnel: longer than the longest device long-poll. Through
        // the relay nothing arrives until the whole reply has, which on a weak
        // link takes minutes: just over iot-relayd's own cap.
        const std::chrono::seconds wait{
            relayed ? ds_int(ds, "cloud.relay.answer.max.sec", 600) + 5 : 75};
        if (!upstream_exchange(ip, ui_port, out, raw, wait)) {
            return simple(504, "text/plain", "device UI did not respond");
        }

        if (cancel) {
            HttpResponse done = simple(200, "text/html; charset=utf-8",
                                       relay::CancelledPage(prefix));
            done.headers["Cache-Control"] = "no-store";
            return done;
        }

        // ── parse the upstream response ────────────────────────────
        std::size_t hdr_end = raw.find("\r\n\r\n");
        if (hdr_end == std::string::npos) {
            return simple(502, "text/plain", "bad upstream response");
        }
        std::string head = raw.substr(0, hdr_end);
        std::string body = raw.substr(hdr_end + 4);

        // status line
        int status = 200;
        std::size_t nl = head.find("\r\n");
        std::string status_line = head.substr(0, nl);
        {
            std::size_t sp = status_line.find(' ');
            if (sp != std::string::npos)
                status = std::atoi(status_line.c_str() + sp + 1);
        }

        // relayd is still waiting for the board: show our own page, which
        // knows the path its Cancel button needs. A board that faked
        // this would only make its own UI show the page.
        if (relayed && status == 503 &&
            head.find("\r\nX-Relay-State: waiting") != std::string::npos) {
            HttpResponse wait = simple(503, "text/html; charset=utf-8",
                                       relay::WaitingPage(prefix));
            wait.headers["Refresh"] = "2";
            wait.headers["Cache-Control"] = "no-store";
            return wait;
        }

        HttpResponse r;
        r.status = status;
        r.content_type = "application/octet-stream";

        // headers
        std::size_t pos = (nl == std::string::npos) ? head.size() : nl + 2;
        bool is_html = false;
        while (pos < head.size()) {
            std::size_t eol = head.find("\r\n", pos);
            std::string line = head.substr(pos, eol == std::string::npos
                                                ? std::string::npos : eol - pos);
            pos = (eol == std::string::npos) ? head.size() : eol + 2;
            std::size_t colon = line.find(':');
            if (colon == std::string::npos) continue;
            std::string key = line.substr(0, colon);
            std::string val = line.substr(colon + 1);
            if (!val.empty() && val[0] == ' ') val.erase(0, 1);
            std::string lkey = key;
            for (auto& c : lkey) c = static_cast<char>(
                std::tolower(static_cast<unsigned char>(c)));

            if (lkey == "content-length" || lkey == "connection" ||
                lkey == "transfer-encoding" || lkey == "keep-alive") {
                continue;   // recomputed by HttpResponse::to_string
            }
            if (lkey == "content-type") {
                r.content_type = val;
                if (val.find("text/html") != std::string::npos) is_html = true;
                continue;
            }
            // Each of these would reach beyond this device's host.
            if (isolated && (lkey == "clear-site-data" ||
                             lkey == "strict-transport-security" ||
                             lkey == "content-security-policy")) {
                continue;
            }
            if (lkey == "set-cookie" && isolated) {
                if (auto own = host_only_cookie(val)) r.headers["Set-Cookie"] = *own;
                continue;
            }
            if (lkey == "set-cookie") {
                // Rewrite Path so the device cookie is scoped to /dev/<ep>/.
                std::string nv = val;
                std::size_t pp = nv.find("Path=/");
                if (pp != std::string::npos) {
                    // replace the Path value up to the next ';' with our prefix
                    std::size_t pe = nv.find(';', pp);
                    std::string newpath = "Path=" + prefix;
                    nv = nv.substr(0, pp) + newpath +
                         (pe == std::string::npos ? "" : nv.substr(pe));
                } else {
                    nv += "; Path=" + prefix;
                }
                r.headers["Set-Cookie"] = nv;
                continue;
            }
            if (!isolated && lkey == "location" && !val.empty() && val[0] == '/' &&
                val.rfind(std::string(kPrefix), 0) != 0) {
                // prefix server-relative redirects
                r.headers["Location"] = prefix.substr(0, prefix.size() - 1) + val;
                continue;
            }
            r.headers[key] = val;
        }

        // ── base-href rewrite for the SPA index ────────────────────
        if (is_html) {
            const char* needles[] = { "<base href=\"/\">", "<base href='/'>" };
            for (const char* n : needles) {
                std::size_t bp = body.find(n);
                if (bp != std::string::npos) {
                    std::string rep = "<base href=\"" + prefix + "\">";
                    body.replace(bp, std::string(n).size(), rep);
                    break;
                }
            }
        }
        r.body = std::move(body);
        return r;
}

const char* const kRefusedPage =
    "<!doctype html><meta charset=\"utf-8\"><title>Not available</title>"
    "<p>This cloud does not open device pages: they would share its own web "
    "address, and a tampered device could then act as you.</p>"
    "<p>Set <code>cloud.proxy.ui.domain</code> and restart, or accept the risk "
    "with <code>cloud.proxy.ui.shared.origin</code>.</p>";

// /dev/<ep>/... on the console.
HttpResponse console_request(const HttpParser::Request& req,
                             data_store::Client* ds, SessionStore* auth,
                             const origin::Config& config,
                             origin::Handoff& handoff) {
    // ── cloud auth gate ────────────────────────────────────────
    // /dev/* is reachable on the public origin, so require a valid cloud
    // operator session (the browser already holds it from the cloud UI).
    std::string token;
    const bool gated = auth && auth->enabled();
    if (gated) {
        token = extract_session_cookie(req.headers, auth->cookie_name());
        if (token.empty() || !auth->validate(token)) {
            return redirect("/webui/");   // bounce to the cloud login
        }
    }
    if (!config.isolated() && !config.shared_allowed) {
        return simple(403, "text/html; charset=utf-8", kRefusedPage);
    }

    // ── split /dev/<epseg>/<tail> from the full request target ─
    // Use the raw (encoded) segment for the browser-facing prefix (base
    // href / cookie Path), and the decoded name for the cloud.endpoints
    // lookup.
    std::string after = req.url.substr(std::string(kPrefix).size());
    std::size_t slash = after.find('/');
    std::string epseg = (slash == std::string::npos) ? after
                                                      : after.substr(0, slash);
    std::string tail  = (slash == std::string::npos) ? "/"
                                                     : after.substr(slash);
    if (tail.empty()) tail = "/";
    if (epseg.empty()) return simple(404, "text/plain", "no endpoint");

    const std::string ep = url_decode(epseg);
    // Only the caller's tenant's devices: another's looks unknown.
    const std::string tenant =
        gated ? request_tenant(req.headers, auth) : std::string("*");
    const auto route = choose(ds, tenant, ep);
    if (!reachable(route)) return no_route(route, ep);

    if (!config.isolated()) {
        return forward(req, ds, auth, route, ep, tail,
                       std::string(kPrefix) + epseg + "/", false);
    }

    // ── hand the operator over to the device's host ────────────
    if (req.method != "GET") {
        return simple(405, "text/plain", "open the device with a GET");
    }
    const std::string label = origin::Label(ep);
    const std::string host = scheme(req, config) + "://" + label + "." +
                             config.domain +
                             origin::HostPort(header(req, "host"));
    HttpResponse r;
    if (gated) {
        const std::string code = handoff.Mint(
            {label, ep, tenant, token}, tail, std::chrono::steady_clock::now());
        r = redirect(host + origin::kSessionPath + "?code=" + code);
    } else {
        r = redirect(host + tail);
    }
    r.headers["Cache-Control"] = "no-store";
    return r;
}

// Any request for a name under the domain: the device, and nothing else.
HttpResponse device_request(const HttpParser::Request& req,
                            data_store::Client* ds, SessionStore* auth,
                            const origin::Config& config,
                            origin::Handoff& handoff) {
    const std::string host = header(req, "host");
    const std::string label = origin::HostLabel(host, config.domain);
    const auto now = std::chrono::steady_clock::now();
    const bool gated = auth && auth->enabled();

    if (req.path == origin::kSessionPath) {
        const auto code = req.query.find("code");
        const auto opened = code == req.query.end()
                                ? std::nullopt
                                : handoff.Redeem(code->second, label, now);
        if (!opened) {
            return simple(403, "text/plain",
                          "this link has been used or has expired: open the "
                          "device from the cloud again");
        }
        HttpResponse r = redirect(opened->path);
        r.headers["Set-Cookie"] =
            std::string(origin::kSessionCookie) + "=" + opened->token +
            "; Path=/; HttpOnly; Secure; SameSite=Strict";
        r.headers["Cache-Control"] = "no-store";
        return r;
    }

    std::string ep;
    std::string tenant = "*";
    if (gated) {
        const auto grant = handoff.Find(
            extract_session_cookie(req.headers, origin::kSessionCookie), label,
            now);
        if (grant && auth->validate(grant->console_token)) {
            ep = grant->endpoint;
            tenant = grant->tenant;
        } else {
            // A page load goes back to the console for a new session.
            const std::string known = endpoint_for(ds, config, label);
            if (!known.empty() && req.method == "GET" &&
                header(req, "accept").find("text/html") != std::string::npos) {
                return redirect(scheme(req, config) + "://" + config.domain +
                                origin::HostPort(host) + kPrefix +
                                url_encode(known) + req.url);
            }
            return simple(401, "application/json",
                          R"({"ok":false,"err":"open the device from the cloud"})");
        }
    } else {
        ep = endpoint_for(ds, config, label);
    }

    // Device hosts are one site to the browser, so another device's page
    // could post here with this session's cookie.
    if (req.method != "GET" && req.method != "HEAD" &&
        origin::ForeignOrigin(req.headers)) {
        return simple(403, "text/plain", "cross-origin request refused");
    }

    const auto route = choose(ds, tenant, ep);
    if (!reachable(route)) return no_route(route, ep);
    HttpResponse r = forward(req, ds, auth, route, ep, req.url, "/", true);
    r.headers["Content-Security-Policy"] = "frame-ancestors 'self'";
    return r;
}

} // namespace

void install_proxy_handler(Router& router, data_store::Client* ds,
                           SessionStore* auth, origin::Config config) {
    const auto shared = std::make_shared<const origin::Config>(std::move(config));
    const auto handoff = std::make_shared<origin::Handoff>();

    router.set_proxy(kPrefix, [ds, auth, shared, handoff](
                                  const HttpParser::Request& req) {
        return console_request(req, ds, auth, *shared, *handoff);
    });

    if (shared->isolated()) {
        router.set_device_hosts(
            [shared](const HttpParser::Request& req) {
                return origin::IsDeviceHost(header(req, "host"), shared->domain);
            },
            [ds, auth, shared, handoff](const HttpParser::Request& req) {
                return device_request(req, ds, auth, *shared, *handoff);
            });
        // Device hosts are the same site as the console, so SameSite does not
        // keep their pages out: refuse their changes, and framing.
        router.set_console_policy(
            [](const HttpParser::Request& req) {
                return req.method != "GET" && req.method != "HEAD" &&
                       origin::ForeignOrigin(req.headers);
            },
            {{"Content-Security-Policy", "frame-ancestors 'none'"}});
        // Asked by the TLS proxy before it gets a certificate for a host. A
        // request it forwarded from outside carries X-Forwarded-For.
        router.add("GET", "/internal/tls-ask",
                   [ds, shared](const HttpParser::Request& req) {
            const auto it = req.query.find("domain");
            const bool known =
                header(req, "x-forwarded-for").empty() &&
                it != req.query.end() &&
                origin::IsDeviceHost(it->second, shared->domain) &&
                !endpoint_for(ds, *shared,
                              origin::HostLabel(it->second, shared->domain))
                     .empty();
            return simple(known ? 200 : 404, "text/plain", "");
        });
    }

    ACE_DEBUG((LM_INFO, ACE_TEXT("%D httpd:thread:%t %M %N:%l device-UI reverse "
                                 "proxy at %C<ep>/, device hosts under '%C', "
                                 "shared origin %C\n"),
               kPrefix, shared->domain.c_str(),
               !shared->isolated() && shared->shared_allowed ? "allowed"
                                                             : "not used"));
}

} // namespace http_server
