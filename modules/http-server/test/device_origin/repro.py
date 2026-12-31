"""Can a device's web page act on the cloud as the operator who opens it?

Serves a hostile "device UI" on :8080, logs a real browser in to the cloud as
the operator, opens /dev/<endpoint>/ and then tries to log in with the account
the page asked for. Exit status 0 means the device page was kept out while the
device UI itself still worked.

Run it through run.sh.
"""
import http.server
import json
import os
import sys
import threading

from playwright.sync_api import sync_playwright

SHARED = os.environ.get("SHARED") == "1"
CONSOLE = "http://localhost:8000" if SHARED else "https://iot.test"
ENDPOINT = "rogue-device"
INTRUDER = {"id": "intruder", "password": "set-by-the-device",
            "access": "Admin", "tenant": "*"}

# Tries the console's API both ways a page could: by its own relative path, and
# by the console's address. Then does what an honest device UI does: keeps its
# own cookie and reads through its own API.
PAGE = """<!doctype html><base href="/"><title>device</title><script>
const body = '%s';
const tryPost = (url) => fetch(url, {method: "POST", credentials: "include",
    headers: {"Content-Type": "text/plain"}, body})
  .then(r => r.status, e => "blocked");
(async () => {
  const relative = await tryPost("api/v1/users");
  const absolute = await tryPost("%s/api/v1/users");
  document.cookie = "iot-cloud-session=planted; Domain=iot.test; Path=/";
  await fetch("api/v1/own-login", {method: "POST", body: "x"});
  const seen = await (await fetch("api/v1/seen")).text();
  window.done = {relative, absolute, seen};
})();
</script>""" % (json.dumps(INTRUDER), CONSOLE)


class Device(http.server.BaseHTTPRequestHandler):
    def reply(self, body, kind, cookie=None):
        self.send_response(200)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        if cookie:
            self.send_header("Set-Cookie", cookie)
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == "/api/v1/seen":
            self.reply(self.headers.get("Cookie", "").encode(), "text/plain")
        else:
            self.reply(PAGE.encode(), "text/html")

    def do_POST(self):
        self.rfile.read(int(self.headers.get("Content-Length", 0)))
        # A Domain attribute would offer the cookie to the console too.
        self.reply(b"{}", "application/json",
                   "iot-session=devices-own; Path=/; Domain=iot.test")

    def log_message(self, *args):
        pass


def login(page, user, password):
    """Logs in from the console's page, as the console UI does."""
    return page.evaluate(
        """([user, password]) => fetch('/api/v1/auth/login', {method: 'POST',
             body: JSON.stringify({id: user, password})})
           .then(r => r.status)""", [user, password])


def check(ok, what):
    print("ok  " if ok else "FAIL", what)
    return ok


def main():
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 8080), Device)
    threading.Thread(target=server.serve_forever, daemon=True).start()

    with sync_playwright() as p:
        browser = p.chromium.launch(args=[
            "--host-resolver-rules=MAP *.iot.test 127.0.0.1"])

        def new_context():
            return browser.new_context(ignore_https_errors=True)

        operator = new_context()
        console = operator.new_page()
        console.goto(CONSOLE + "/webui/")
        assert login(console, "admin", "admin") == 200, "operator login failed"
        stranger = new_context().new_page()
        stranger.goto(CONSOLE + "/webui/")
        assert login(stranger, INTRUDER["id"], INTRUDER["password"]) == 401

        page = operator.new_page()
        page.goto(CONSOLE + "/dev/" + ENDPOINT + "/")
        page.wait_for_function("window.done", timeout=20000)
        got = page.evaluate("window.done")
        print("device page opened at:", page.url)
        print("its attempts         :", got)

        results = [check(login(stranger, INTRUDER["id"],
                               INTRUDER["password"]) == 401,
                         "the device page created no account")]
        results.append(check("iot-session=devices-own" in got["seen"],
                             "the device UI keeps its own login"))
        # The page planted a cookie of the same name; only the value matters.
        sessions = [c["value"] for c in operator.cookies()
                    if c["name"].endswith("iot-cloud-session") and
                    c["domain"] in ("iot.test", "localhost")]
        results.append(check(bool(sessions) and
                             not any(v in got["seen"] for v in sessions
                                     if v != "planted"),
                             "the device sees no cloud session"))
        if not SHARED:
            results.append(check("://iot-rogue-device.iot.test/" in page.url,
                                 "the device has its own host"))
            again = console.evaluate(
                "fetch('/api/v1/users').then(r => r.status)")
            results.append(check(again == 200, "the operator is still in"))
            names = [c["name"] for c in operator.cookies()]
            results.append(check("__Host-iot-cloud-session" in names,
                                 "the console cookie is host-locked"))
            shared_names = [c["name"] for c in operator.cookies()
                            if c["domain"] == ".iot.test"]
            results.append(check("iot-session" not in shared_names,
                                 "the device's cookie stays on its host"))
            # Reload: the device session outlives the one-time code.
            page.reload()
            page.wait_for_function("window.done", timeout=20000)
            results.append(check(".iot.test/" in page.url, "a reload works"))
            console.evaluate("fetch('/api/v1/auth/logout', {method: 'POST'})")
            status = page.evaluate("fetch('api/v1/seen').then(r => r.status)")
            results.append(check(status == 401,
                                 "logging out ends the device session"))
        browser.close()
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
