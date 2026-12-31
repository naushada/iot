#include "auth.hpp"
#include "session.hpp"

#include <ace/Log_Msg.h>
#include <ace/Reactor.h>
#include <ace/Time_Value.h>

#include <cstring>
#include <memory>
#include <utility>

namespace http_server {

HttpSession::HttpSession(const Router& router, const TlsContext* tls,
                         WorkerPool* pool, SessionStore* auth)
    : m_router(router), m_pool(pool), m_auth(auth) {
    if (tls && *tls) {
        m_tls = std::make_unique<TlsConn>(*tls);
    }
    // No parser handler: the session drives routing itself (inline or, with
    // a worker pool, off the reactor thread). The parser just parses.
}

int HttpSession::handle_input(ACE_HANDLE /*fd*/) {
    // Idle timeout for keep-alive connections: close if no request arrives
    // within kIdleTimeoutSec of the last response.  First-request connections
    // that haven't completed a response yet get the full timeout.
    auto now = std::chrono::steady_clock::now();
    if (m_keep_alive &&
        now - m_last_active > std::chrono::seconds(kIdleTimeoutSec)) {
        return -1;  // close idle keep-alive connection
    }

    char buf[4096];
    ACE_Time_Value tv(0, 100 * 1000);  // 100ms timeout for keep-alive
    ssize_t n = peer().recv(buf, sizeof(buf), &tv);

    if (n <= 0) {
        if (n == 0 || (errno != ETIME && errno != ETIMEDOUT && errno != EAGAIN)) {
            return -1;  // close
        }
        return 0;  // timeout — stay registered
    }

    // Data is flowing — refresh activity so a long request BODY (e.g. a multi-MB
    // OTA .ipk/.tar.gz drag-drop upload, streamed over many 4 KiB recv()s) is
    // never idle-closed mid-transfer. m_last_active is otherwise only bumped on a
    // completed response (finish_response), so a slow/large upload that takes
    // longer than kIdleTimeoutSec between chunk responses would trip the idle
    // check at the top of this handler and drop the connection mid-body.
    m_last_active = now;

    // Turn this read into plaintext application bytes. On https the bytes
    // off the wire are ciphertext: feed them to the TLS engine, advance the
    // handshake, then decrypt. On plain HTTP the bytes are the request.
    std::string app;
    if (m_tls) {
        m_tls->feed_ciphertext(buf, static_cast<std::size_t>(n));

        if (!m_tls->handshake_done()) {
            int hs = m_tls->handshake();
            // Flush handshake output (ServerHello, certificate, …) to the peer.
            std::string out;
            if (m_tls->drain_outgoing(out)) peer().send_n(out.data(), out.size());
            if (hs < 0) {
                ACE_DEBUG((LM_WARNING,
                           ACE_TEXT("%D httpd:thread:%t %M %N:%l TLS handshake "
                                    "failed\n")));
                return -1;
            }
            if (hs == 0) return 0;  // need more handshake bytes — stay registered
            // hs == 1: handshake done — fall through to read any early app data
        }

        if (m_tls->read_plaintext(app) < 0) {
            return -1;  // close_notify or fatal TLS error
        }
        if (app.empty()) return 0;  // nothing decrypted yet — stay registered
    } else {
        app.assign(buf, static_cast<std::size_t>(n));
    }

    m_parser.feed(app.data(), app.size());

    if (m_parser.error()) {
        ACE_DEBUG((LM_WARNING,
                   ACE_TEXT("%D httpd:thread:%t %M %N:%l parse error: %C\n"),
                   m_parser.error_msg().c_str()));
        const char* bad =
            (m_parser.error_status() == 411)
                ? "HTTP/1.1 411 Length Required\r\n"
                  "Content-Length: 0\r\nConnection: close\r\n\r\n"
                : "HTTP/1.1 400 Bad Request\r\n"
                  "Content-Length: 0\r\nConnection: close\r\n\r\n";
        send_bytes(bad, std::strlen(bad));
        return -1;
    }
    if (!m_parser.done()) return 0;  // partial request — wait for more

    // ── Complete request ──────────────────────────────────────────────
    // Copy it out (the worker outlives this stack frame), capture the
    // keep-alive decision, and ready the parser for the next request.
    HttpParser::Request req = m_parser.request();
    auto it = req.headers.find("connection");
    m_keep_alive = (it != req.headers.end() && it->second == "keep-alive");
    m_parser.reset();

    // ── Auth check (L19/D1) ───────────────────────────────────────────
    // When auth is enabled, protect all /api/v1/* routes except /api/v1/auth/*.
    // 401 responses are short-lived and sent inline even when a worker pool is
    // configured — no point off-loading them.
    if (m_auth && m_auth->enabled() && !is_public_route(req.path) &&
        !m_router.is_device_host(req)) {
        // Use the configured cookie name (e.g. the cloud's "iot-cloud-session"),
        // not the default — else the gate looks for the wrong cookie and 401s
        // every /api/* request even with a valid session.
        std::string token = extract_session_cookie(req.headers,
                                                    m_auth->cookie_name());
        if (token.empty() || !m_auth->validate(token)) {
            HttpResponse unauth;
            unauth.status = 401;
            unauth.body   = R"({"ok":false,"err":"authentication required"})";
            m_response = unauth.to_string(false);
            return finish_response();
        }
    }

    if (m_pool && m_pool->size() > 0) {
        // Off-load the whole response to a worker. Suspend reads so no other
        // request (or close) is dispatched on this connection while the
        // worker owns it; the worker routes, sends the response, then hands
        // the connection back through the pool's completion queue. Sending
        // here keeps a slow receiver from stalling the reactor thread.
        //
        // We deliberately do NOT use reactor()->notify(this, EXCEPT_MASK) to
        // drive handle_exception(): that dispatch dropped ~half its wakeups
        // under load, leaving the client hung. The
        // completion queue (drained every reactor tick) is reliable; the bare
        // notify() below only wakes the reactor so the drain runs promptly,
        // and is harmless if coalesced or lost.
        if (reactor()) reactor()->suspend_handler(this);
        m_pool->submit([this, req = std::move(req)]() mutable {
            auto route_resp = m_router.route(req);
            m_response = route_resp.to_string(m_keep_alive);
            const bool sent = send_response();
            m_pool->post_to_reactor([this, sent]() { complete_response(sent); });
            if (reactor()) reactor()->notify();  // wake; not a handler dispatch
        });
        return 0;
    }

    // Inline (no pool): route + send on the reactor thread, as before.
    m_response = m_router.route(req).to_string(m_keep_alive);
    return finish_response();
}

void HttpSession::complete_response(bool sent) {
    // Runs on the reactor thread (invoked from WorkerPool::drain_reactor),
    // so it is safe to change the registration and to tear ourselves down
    // here. Exactly one complete_response() is queued per request.
    m_last_active = std::chrono::steady_clock::now();
    if (sent && m_keep_alive) {
        if (reactor()) reactor()->resume_handler(this);  // keep-alive: re-arm
        return;
    }
    // Close: detach from the reactor without a second callback (DONT_CALL),
    // then run our own close — which closes the socket and deletes us. After
    // this returns, `this` is gone; touch no members.
    if (ACE_Reactor* r = reactor()) {
        r->remove_handler(this, ACE_Event_Handler::READ_MASK |
                                ACE_Event_Handler::DONT_CALL);
    }
    handle_close(ACE_INVALID_HANDLE, ACE_Event_Handler::READ_MASK);
}

bool HttpSession::send_response() {
    const bool sent = send_bytes(m_response.data(), m_response.size());
    std::string().swap(m_response);  // a firmware response is megabytes
    return sent;
}

int HttpSession::finish_response() {
    const bool sent = send_response();
    m_last_active = std::chrono::steady_clock::now();
    return sent && m_keep_alive ? 0 : -1;
}

bool HttpSession::send_bytes(const char* data, std::size_t len) {
    std::string out;
    if (m_tls) {
        // Encrypt then flush the resulting ciphertext to the socket.
        if (m_tls->write_plaintext(data, len) != 0) return false;
        if (!m_tls->drain_outgoing(out)) return true;
        data = out.data();
        len = out.size();
    }
    // The limit applies to each wait for room, not to the whole transfer.
    const ACE_Time_Value stall(
        static_cast<time_t>(
            std::chrono::seconds(kSendStallLimit).count()));
    if (peer().send_n(data, len, &stall) != static_cast<ssize_t>(len)) {
        ACE_DEBUG((LM_WARNING,
                   ACE_TEXT("%D httpd:thread:%t %M %N:%l send of %B bytes "
                            "incomplete: %p\n"),
                   len, ACE_TEXT("send_n")));
        return false;
    }
    return true;
}

int HttpSession::handle_close(ACE_HANDLE /*fd*/, ACE_Reactor_Mask /*mask*/) {
    if (m_tls) {
        // Best-effort close_notify so the client sees a clean shutdown.
        m_tls->shutdown();
        std::string out;
        // Never wait here: this runs on the reactor thread.
        if (m_tls->drain_outgoing(out)) {
            peer().send_n(out.data(), out.size(), &ACE_Time_Value::zero);
        }
    }
    peer().close();
    delete this;
    return 0;
}

} // namespace http_server
