#!/usr/bin/env python3
"""Drives /dev/<ep>/ through iot-httpd and iot-relayd, as a browser and a
board would. Run by proxy_smoke.sh, inside the daemons' network namespace:
    proxy_smoke.py ask             check the switch and open the device
    proxy_smoke.py relay TOKEN     connect as the board and serve pages
"""
import http.client
import json
import sys

from smoke import check, connect_board, read_frame, send_frame

HTTP = ("127.0.0.1", 8080)


def request(method, path, body=None, cookie=None, headers=None, wait=True):
    conn = http.client.HTTPConnection(*HTTP, timeout=20)
    send = dict(headers or {})
    if cookie:
        send["Cookie"] = cookie
    if body is not None:
        send["Content-Type"] = "application/json"
    elif method == "POST":
        body = ""
    conn.request(method, path, body, send)
    if not wait:
        return conn
    reply = conn.getresponse()
    return reply.status, dict(reply.getheaders()), reply.read().decode()


def login():
    status, headers, _ = request("POST", "/api/v1/auth/login",
                                 json.dumps({"id": "admin",
                                             "password": "admin"}))
    check(status == 200, "the operator signs in")
    return headers["Set-Cookie"].split(";")[0]


def ask():
    cookie = login()
    status, headers, _ = request("GET", "/dev/aa/")
    check(status == 302, "without a session the device is not reachable")
    status, _, body = request("GET", "/dev/nobody/", cookie=cookie)
    check(status == 404, "an unknown device is not found")


    def switch(on):
        status, _, _ = request("POST", "/api/v1/cloud/relay", json.dumps(
            {"endpoint": "aa", "enabled": on}), cookie)
        check(status == 200, f"the relay is switched {'on' if on else 'off'}")
        _, _, body = request("GET", "/api/v1/cloud/relay", cookie=cookie)
        check(json.loads(body)["devices"][0]["enabled"] is on,
              "and reads back so")

    _, _, body = request("GET", "/api/v1/cloud/relay", cookie=cookie)
    check(json.loads(body)["devices"][0]["enabled"] is True,
          "the relay is on for a new device")
    switch(False)
    status, _, _ = request("GET", "/dev/aa/", cookie=cookie)
    check(status == 502, "with the relay off there is no route")
    switch(True)

    status, headers, body = request("GET", "/dev/aa/", cookie=cookie)
    check(status == 503 and headers.get("Refresh") == "2"
          and 'action="/dev/aa/__relay/cancel"' in body,
          "the operator waits, with a way to cancel")

    for method, path, payload in (
            ("POST", "/api/v1/db/get", {"keys": ["cloud.relay.wanted"]}),
            ("POST", "/api/v1/db/set", {"pairs": [
                {"key": "cloud.relay.wanted", "value": "[]"}]}),
            ("GET", "/api/v1/db/get?key=cloud.relay.wanted", None),
            ("GET", "/api/v1/db/get?key=cloud.relay.wanted&timeout=1", None)):
        status, _, body = request(method, path,
                                  payload and json.dumps(payload), cookie)
        check(status == 403 and "token" not in body,
              f"the web API refuses the tokens: {method} {path}")


def serve(board, reply):
    _, message = read_frame(board)
    send_frame(board, 0x2, message[:4] + reply)
    return message[4:]


def relay(token):
    cookie = login()
    board, head, _ = connect_board(token)
    check(head.startswith(b"HTTP/1.1 101"), "the board connects")

    page = b'<html><head><base href="/"></head></html>'
    conn = request("GET", "/dev/aa/", cookie=cookie + "; other=1",
                   headers={"X-Relay-Endpoint": "bb",
                            "X-Relay-Action": "cancel"}, wait=False)
    seen = serve(board, b"HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n"
                 b"Set-Cookie: s=1; Path=/\r\nContent-Length: "
                 b"%d\r\n\r\n%s" % (len(page), page))
    reply = conn.getresponse()
    body = reply.read().decode()
    check(reply.status == 200 and '<base href="/dev/aa/">' in body,
          "the board's page arrives, based at the device's path")
    check(reply.getheader("Set-Cookie") == "s=1; Path=/dev/aa/",
          "the board's cookie is scoped to the device")
    check(seen.startswith(b"GET / HTTP/1.1\r\n") and b"other=1" in seen
          and cookie.encode() not in seen and b"x-relay" not in seen.lower(),
          "the board sees neither the cloud session nor relay headers")

    board.close()
    status, _, _ = request("GET", "/dev/aa/", cookie=cookie)
    check(status == 503, "after the board drops, the operator waits again")
    status, _, body = request("POST", "/dev/aa/__relay/cancel",
                              cookie=cookie)
    check(status == 200 and "Cancelled." in body and 'href="/dev/aa/"' in body,
          "cancelling says so and offers to try again")


if __name__ == "__main__":
    ask() if sys.argv[1] == "ask" else relay(sys.argv[2])
