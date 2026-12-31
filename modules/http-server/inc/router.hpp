#ifndef __http_server_router_hpp__
#define __http_server_router_hpp__

#include "parser.hpp"

#include <functional>
#include <map>
#include <string>
#include <utility>

namespace http_server {

struct HttpResponse {
    int         status = 200;
    std::string content_type = "application/json";
    std::string body;
    /// Extra response headers (e.g. Set-Cookie). Emitted after
    /// Content-* headers in to_string().
    std::map<std::string, std::string> headers;

    /// Serialise to a full HTTP/1.1 response string.  When
    /// `keep_alive` is true the Connection header is "keep-alive";
    /// otherwise it is "close" (the default).
    std::string to_string(bool keep_alive = false) const;
};

class Router {
public:
    using HandlerFn = std::function<HttpResponse(
        const HttpParser::Request&)>;

    /// Register a handler for (method, path).
    void add(std::string method, std::string path, HandlerFn fn);

    /// Set the directory from which static files are served.  When a
    /// request doesn't match any registered handler, the router tries
    /// `static_dir + path`.  SPA fallback: paths without a file
    /// extension return `static_dir/index.html`.  Empty → no static
    /// serving (API-only mode, the default).
    void set_static_dir(std::string dir);

    /// Serve files under `dir` for GET requests whose path starts with
    /// `url_prefix` (e.g. "/firmware/"). Unlike set_static_dir there is
    /// NO SPA fallback (a missing file returns 404) and `..` path
    /// traversal is rejected. Used for the OTA .ipk firmware feed.
    void set_firmware_dir(std::string url_prefix, std::string dir);

    /// Register a prefix-matched handler (e.g. "/launch/") for ALL methods,
    /// dispatched after exact-match routes but before firmware/static serving.
    /// Used for the per-device UI reverse proxy. Empty prefix → disabled.
    void set_proxy(std::string url_prefix, HandlerFn fn);

    /// Requests `is_device` claims (by Host) go to `handler` and reach nothing
    /// else: no console route, login or file.
    void set_device_hosts(
        std::function<bool(const HttpParser::Request&)> is_device,
        HandlerFn handler);

    /// Whether a request is for a device host. Such a host has its own
    /// sessions, so the console's login check does not apply to it.
    bool is_device_host(const HttpParser::Request& req) const;

    /// Answer 403 to console requests `refuses` picks, and add `headers` to
    /// the other console replies.
    void set_console_policy(
        std::function<bool(const HttpParser::Request&)> refuses,
        std::map<std::string, std::string> headers);

    /// Enable HTTPS-redirect mode. When `https_port > 0`, EVERY request
    /// is answered with a 301 to `https://<Host>:<https_port><path>`,
    /// taking precedence over all other routing. Used to run a plain-http
    /// listener on :80 that bounces clients to the https listener (:443).
    void set_https_redirect(int https_port);

    /// Dispatch a request. Returns 404 if no handler matches.
    HttpResponse route(const HttpParser::Request& req) const;

private:
    HttpResponse route_console(const HttpParser::Request& req) const;

    std::function<bool(const HttpParser::Request&)> m_is_device;
    HandlerFn m_device_fn;
    std::function<bool(const HttpParser::Request&)> m_refuses;
    std::map<std::string, std::string> m_console_headers;

    using Key = std::pair<std::string, std::string>;  // (method, path)
    std::map<Key, HandlerFn> m_routes;
    std::string m_static_dir;
    std::string m_fw_prefix;
    std::string m_fw_dir;
    std::string m_proxy_prefix;        // e.g. "/launch/"; empty = disabled
    HandlerFn   m_proxy_fn;
    int         m_https_redirect = 0;  // 0 = off; else the https port
};

} // namespace http_server

#endif
