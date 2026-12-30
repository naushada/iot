# 20. Remote access to the device UI

Status: 2026-12-30, **option B on demand was chosen, built and tried on a real
board**: the device UI opened in a browser through the cloud. It is not yet
reliable on a weak link (see "Verified" below). The build spec is
[21](21-remote-ui-relay-spec.md). ESP32-S3 only.

## Verified

On 2026-12-30: ESP32-S3 behind NAT with no VPN, router mode on, firmware
0.2-31.326.144.10, the cloud at a public host behind Caddy.

| What | Result |
|---|---|
| **Launch UI**, then the device UI in the browser | works |
| DM command to the board connected to the relay | 3.2 s, one sample |
| Request without a cloud session | refused (302 to the login) |
| Device API without a device login | refused by the board (401) |
| Upgrade on `/relay/v1` without a token | refused (401) |
| Web task stack never used | 6076 bytes of 16 KB |
| Firmware image | 1.67 MB of a 4 MB slot |

Seen going wrong on the same day, cause not yet known:

- A request through the open relay answered `502` after 35 s and the connection
  was lost. Another answered `504` after 70 s.
- After a restart of the board, several TLS connections to the cloud in a row
  failed at the 10 s limit, while LwM2M updates went on over DTLS.

The test board's Wi-Fi is weak (-83 dBm). Not measured: internal RAM with the
relay open, and local UI sessions at the same time.

The rest of this page is the proposal as it was compared; "What exists today"
describes the cloud before the relay.

Goal: **Launch UI** on the cloud Endpoints page opens an ESP32-S3's web UI,
though the board sits behind NAT.

## What exists today

- The cloud proxies `/dev/<endpoint>/` to `dev_tun_ip:<ui_port>` over the VPN
  (`modules/http-server/src/handler_proxy.cpp`). It checks the operator's
  session, sends one HTTP request, reads the whole reply and closes. It rewrites
  `<base href>` and the cookie path, so the UI needs no rebuild.
- `ui_port` is one key for every device, `cloud.proxy.device.ui.port`,
  default 8080. The ESP32 serves on 80 (`http.port`).
- The ESP32 has no VPN client and discards the certificates (04 section 6).
- With router mode on, `http.access` = `lan` refuses anyone who is not on the
  board's access point.

## Option A: OpenVPN client on the board

The board joins the VPN as a Raspberry Pi does, and the existing proxy works.

Board work:

1. An OpenVPN client: TCP, TLS with client certificates, AES-256-GCM,
   keepalive `10 60`, reconnect.
2. A tunnel network interface in lwIP, fed by that client.
3. Object 2048: store the CA, certificate and key, and apply them.
4. Let the tunnel interface past `http.access`, and serve plain HTTP to it when
   `http.secure` is on.
5. Publish the tunnel address so the cloud sees the device as reachable.

Cloud work: a UI port per device, or ESP32 boards moved to the shared port.
The VPN switch on the Features page already exists.

Risks:

- **No client to start from.** We know of no maintained OpenVPN client for
  ESP-IDF. The one found is a component of
  [Lua-RTOS-ESP32](https://github.com/whitecatboard/Lua-RTOS-ESP32/blob/master/components/openvpn/INSTALL),
  which looks old; its cipher support and memory use are unchecked.
- **Licence.** OpenVPN is GPLv2 and this repo is MIT. Porting its code into the
  firmware affects how the firmware may be distributed. Get this answered first.
- Memory and throughput are unmeasured.

WireGuard has usable ESP-IDF components, but the cloud speaks OpenVPN. It would
mean running a second VPN server and key system, so it is not considered here.

## Option B: the board dials out and relays UI requests

When an operator opens `/dev/<endpoint>/`, the board connects out to the cloud
over HTTPS. The cloud hands it the browser's requests on that connection, and the
board sends the replies back. No VPN and no network interface.

```
browser -> Caddy :443 -> iot-httpd /dev/<ep>/ -> relay <- HTTPS <- board
```

### Connect on demand

The board does not hold the connection all the time. The LwM2M session is
already up, so the cloud uses it to ask for one:

1. The operator clicks **Launch UI**.
2. The DM server executes a resource of a new custom object on the board, with a
   one-time token and an expiry.
3. The board connects to the relay and presents the token.
4. After some minutes without a request, the board closes the connection.

- The board connects only to the cloud host it is already configured with,
  never to an address taken from the command.
- The token travels over DTLS, is used once and expires. It replaces a signature
  with the DM PSK, so the relay needs no access to device credentials.
- An offline board: the cloud keeps the request, shows it as waiting, and sends
  it when the board registers again. It expires after a few minutes and the
  operator can cancel it, so no connection opens long after anyone wanted it.
- The cost is a delay on the first click: the command, then a TLS handshake.

### The exchange

A first version can use long-polling: the board asks `GET /relay/next`, gets a
request, and posts the reply. This suits the proxy, which already works with
whole requests and replies.

Board work:

1. A TLS client that verifies the cloud's certificate (ESP-IDF's certificate
   bundle; the clock is already set by SNTP).
2. A relay task that passes each request to the web server's own handlers,
   without a network socket, so `http.access` and `http.secure` stay as they are
   for the local network.
3. A new key to allow remote access, **off** by default.
4. Handle more than one request at a time: the UI holds long-polls open, and a
   single connection would stall every other request behind them.

Cloud work:

1. A small relay service, routed by Caddy. It should not live in `iot-httpd`,
   whose few worker threads would each be held by one waiting board.
2. The proxy chooses relay or VPN per device.
3. Issue the token, execute the command through the DM server, and hold it for
   a board that is offline. The relay accepts only that token for that board.
4. **Launch UI** enabled for relay devices, which have no `dev_tun_ip`.

Risks:

- New protocol and new internet-facing endpoint: it needs a security review.
- A second TLS session beside DTLS costs RAM (a server session measured about
  24 KB, see 18; a client session is unmeasured) and flash (the image is 1.57 MB
  of a 4 MB slot).
- Slower than a tunnel, and only HTTP: nothing else on the board is reachable.

## Both options

- A board left on `admin` / `admin` must not be reachable remotely. Require a
  changed password before remote access can be switched on.
- A weak Wi-Fi link makes either one slow. The test board has lost 30 to 85% of
  pings.
- The ESP32 DevKit is out: it has no memory for a second TLS session (16).

## Comparison

| | A: OpenVPN | B: relay |
|---|---|---|
| Existing cloud proxy | used as is | extended |
| New cloud service | no | yes |
| Board work | large, and depends on a port | moderate |
| Licence question | yes | no |
| Reaches | any port on the board | the web UI only |
| Same as the Raspberry Pi | yes | no |

## Recommendation

(Taken: option B.)

**Option B**, if the need is the web UI. It avoids the port and the licence
question, which are the two things that could stop option A. Choose A if other
services on the board must be reachable, or one mechanism for all devices
matters more than the work.

## Decided

1. The web UI is enough.
2. A WebSocket from the start, not long-polling.
3. The cloud's Features page switches the relay per device, on by default. The
   board's `iot.relay.enable` is also on by default, and it never connects while
   the `admin` password is the built-in one.

The RAM measurement proposed as the first step is in
[21](21-remote-ui-relay-spec.md).
