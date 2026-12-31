# 21. Remote UI relay: build spec

Status: **built (phases 1 to 5) and tried on a board**, 2026-12-30; phase 6 is
open. Results are in [20](20-remote-ui-access.md). Background and the
rejected VPN option: [20](20-remote-ui-access.md). ESP32-S3 only.

## Flow

```
browser -> iot-httpd (device host) -> iot-relayd <-- WebSocket over TLS -- board
                                      |
                              ds: cloud.relay.wanted
                                      |
                              DM server -- Execute /33001/0/0 (DTLS) --> board
```

1. A request on the host of a relay device goes to `iot-relayd` instead of a tunnel IP.
2. With no board connected, relayd adds `{endpoint, token, expires}` to
   `cloud.relay.wanted` and answers a "waiting for device" page that reloads.
   Only `iot-relayd` writes this key: the board writes nothing to the data store.
3. The DM server executes `/33001/0/0` with the token, when the board is
   registered. An offline board gets it on its next registration.
4. The board connects to `wss://<cloud host>/relay/v1`, sending its endpoint
   and the token. The host is the one in its DM URI.
5. relayd passes browser requests down and replies back, matched by an id.
6. After 5 minutes without a browser request, relayd closes the connection.

In the cloud the relay is on for every device; the Features tab switches it off
per device (`cloud.relay.disabled.endpoints`). It is used when the device has no
tunnel; a tunnel, when up, is used instead. The board's own `iot.relay.enable`
still decides whether it connects.

## Cloud deployment

`iot-relayd` runs from the cloud image in `iot-cloudd`'s network namespace (see
`apps/cloud/docker-compose.yml`) and publishes no port. The TLS proxy in front
must send `/relay/*` to it. With Caddy on a network shared with `iot-cloudd`:

```
in-iot.duckdns.org {
    handle /relay/* {
        reverse_proxy iot-cloudd:8081
    }
    handle {
        reverse_proxy iot-cloudd:8080   # iot-httpd, HTTP_PORT
    }
}
```

Device hosts need a second block: see
[the deployment steps](../../apps/docs/tdd-device-ui-origin-isolation.md).

The device's host name, its certificate and the Caddy block it needs are in
[how the proxy works](../../apps/docs/device-ui-proxy.md).

## Components

Solid lines carry data. Dotted lines are the data store.

```mermaid
flowchart LR
    B["Operator's browser"]
    subgraph cloud["Cloud"]
        C["Caddy :443"]
        H["iot-httpd<br/>login, device-host proxy"]
        R["iot-relayd (new)<br/>queue, tokens, framing"]
        S["DM server (lwm2m-dm)"]
        D[("data store")]
    end
    subgraph board["ESP32-S3, behind NAT"]
        L["LwM2M client<br/>Object 33001 (new)"]
        T["Relay task (new)"]
        W["Web server handlers<br/>API and UI files"]
    end

    B -- "HTTPS, device host" --> C
    C -- "device hosts" --> H
    C -- "/relay/*" --> R
    H -- "HTTP, inside the cloud" --> R
    R -. "cloud.relay.wanted" .-> D
    D -. "read every tick" .-> S
    L -- "DTLS :5683, opened by the board" --> S
    T -- "WebSocket over TLS :443, opened by the board" --> C
    L -- "token" --> T
    T -- "in memory" --> W
```

The server's Execute and the browser's requests travel back over connections
the board opened.

## Interaction

```mermaid
sequenceDiagram
    autonumber
    actor O as Operator
    participant H as iot-httpd
    participant R as iot-relayd
    participant S as data store
    participant D as DM server
    participant L as Board LwM2M
    participant T as Board relay task
    participant W as Board web handlers

    Note over L,D: Already registered, updates every 60 s
    O->>H: GET / on the device host, with its session cookie
    H->>H: check session and tenant
    H->>R: pass the request on
    R->>S: write {endpoint, token, expires} to cloud.relay.wanted
    R-->>O: "waiting for device" page, reloads itself
    D->>S: read cloud.relay.wanted (every tick)
    S-->>D: {endpoint, token, expires}
    D->>L: Execute /33001/0/0 (token)
    L-->>D: 2.04 Changed
    L->>T: open with token
    T->>R: TLS and WebSocket upgrade on /relay/v1 (endpoint, token)
    R->>R: check token, mark it used
    R->>S: remove the entry from cloud.relay.wanted
    R-->>T: 101 Switching Protocols

    O->>H: page reloads
    H->>R: pass the request on
    R->>T: frame [id 1, HTTP request]
    T->>W: handle in memory
    W-->>T: response
    T-->>R: frame [id 1, HTTP response]
    R-->>H: response
    H-->>O: page

    Note over R,T: A held long-poll does not block other ids
    Note over R,T: 5 minutes without a browser request
    R->>T: close
```

## When it goes wrong

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Waiting: operator opens the device
    Waiting --> Open: board connects with a valid token
    Waiting --> Idle: 5 minutes pass, or the operator cancels
    Open --> Idle: 5 minutes without a request
    Open --> Waiting: connection drops while the operator is still there
```

| Case | What happens |
|---|---|
| Board offline | stays `Waiting`; the command goes at the next registration |
| Execute lost | the DM server sends it again after 5 s |
| Execute answered, board does not connect | sent again every 30 s while waited for; the board ignores a repeat it is already acting on |
| Token wrong, used or expired | relayd refuses the upgrade |
| Connection drops | a new token and a new Execute |
| Relay disabled on the board | the Execute is refused; the DM server logs it (the page does not say so yet) |

## Waits on a weak link

A large file can take minutes to leave a board on poor Wi-Fi, so each side
gives up on a lack of progress, not on the time taken. All are settings:

| Key | Where | Default | Meaning |
|---|---|---|---|
| `iot.relay.stall.sec` | board | 120 | the connection takes nothing for this long |
| `cloud.relay.answer.sec` | cloud | 70 | none of a reply arrives for this long |
| `cloud.relay.answer.max.sec` | cloud | 600 | a request's longest wait in all; iot-httpd waits 5 s more |

A request waiting on a board holds one iot-httpd worker, which is why
`http.workers` defaults to 16.

## Decisions

| Item | Choice | Why |
|---|---|---|
| Transport | one WebSocket | the UI holds long-polls, so several requests must be open at once, on one TLS session |
| Service | `iot-relayd`, own container in `iot-cloudd`'s network | an `iot-httpd` worker is held for each waiting request |
| Token | 32 random bytes, one connection, one board | no device key leaves the DM path |
| Queue | expires 5 minutes after the last click; the operator can cancel | nothing connects long after anyone wanted it |
| Cloud host | from the DM URI, never from the command | a bad command cannot redirect the board |
| Board switch | `iot.relay.enable`, default `true`; never connects while a default password is set | the UI must be reachable from the cloud; a default password must not be |

## Messages

Binary WebSocket frames: a 4-byte request id, then the raw HTTP/1.1 request or
response bytes. To the board at most 40 KB, which covers its 16 KB body and
32 KB upload limits; from the board at most 1 MB. Firmware upload does not go
through the relay (06 covers updates).

`cloud.relay.wanted` holds live tokens. Only `cloud-svc` processes may read it.
Commissioning mode bypasses that rule, and is on unless both `cloud.dev.mode`
and `iot.dev.mode` (also loaded on the cloud) are false. So `iot-httpd` must
also refuse the key in `db/get` and `db/set` for every user (phase 2).

## Object 33001, Relay

| Resource | Operation | Content |
|---|---|---|
| 0 Open | execute | the token |
| 1 State | read | `off`, `idle`, `connecting`, `open`, `failed` |

## Phases, one pull request each

1. `iot-relayd`: queue, tokens, expiry and framing, with unit tests.
2. Proxy routes to relayd; **Launch UI** and the waiting state in the cloud UI;
   compose service and Caddy route for `/relay/*`.
3. DM server sends the command from `cloud.relay.wanted`.
4. Board: Object 33001 and `iot.relay.enable`.
5. Board: relay task; requests go to the web server's handlers in memory.
6. End to end on the S3, then a security review before it stays enabled.

## Measured: one TLS connection while registered

ESP32-S3, 2026-12-30, router mode on. A temporary build held one TLS connection
to the cloud (certificate verified) for 10 minutes and fetched a 1.4 KB file on
it every 30 s.

| Measure | Before | Connection held | After closing |
|---|---|---|---|
| Free internal RAM, KB (1024) | 172 to 173 | 149 to 159 | 171 |
| Lowest internal RAM since boot, KB | 155 | 141 | 141 |
| Largest free internal block, KB | 76 to 78 | 52 to 64 | 68 |

- 20 of 20 requests succeeded on one connection; no reconnect.
- One registration throughout; updates continued; no LwM2M or DTLS failure.
- First request, with the handshake: 2.8 s. Later ones: from 91 ms.
- An 8 KB task left 4.6 KB of stack unused.
- The HTTPS client added 115 KB to the image.

Every sample, the request times and the patch used are in
[verification/relay-probe](verification/relay-probe/README.md).

Not measured: a WebSocket, large or parallel requests, and local UI sessions at
the same time. Phase 5 measures these.
