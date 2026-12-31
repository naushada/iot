# How the cloud's device-UI proxy works

The cloud UI's **Launch UI** opens `/dev/{endpoint}/`. `iot-httpd` hands the
operator over to the device's own host name and forwards each request there to
the device's web server. The code is `modules/http-server/src/handler_proxy.cpp`,
`modules/http-server/inc/relay_route.h` and
`modules/http-server/inc/device_origin.h`.

Why each device has its own host, and the settings, are in
[tdd-device-ui-origin-isolation.md](tdd-device-ui-origin-isolation.md).
Background on the tunnel is in
[tdd-device-ui-path-proxy.md](tdd-device-ui-path-proxy.md), and on the relay in
[the relay spec](../../esp32/docs/21-remote-ui-relay-spec.md).

## Two ways to reach a device

| Route | Used when | `iot-httpd` connects to |
|---|---|---|
| VPN tunnel | the device has a `dev_tun_ip` | `dev_tun_ip:8080` |
| Relay | no tunnel, and the relay is not switched off (ESP32-S3) | `iot-relayd` on `127.0.0.1:8082` |

```mermaid
flowchart LR
    B["Operator's browser"] -->|HTTPS| C["Caddy :443"]
    C -->|"console: /dev/{ep}/<br/>device hosts: everything"| H["iot-httpd"]
    C -->|"/relay/*"| R["iot-relayd"]
    H -->|"tunnel: dev_tun_ip:8080"| V["Linux device<br/>web server"]
    H -->|"relay: 127.0.0.1:8082"| R
    E["ESP32-S3"] -->|"WebSocket, opened by the board"| C
    H -.->|cloud.endpoints| D[("data store")]
    R -.->|cloud.relay.wanted| D
```

## Opening a device

```mermaid
sequenceDiagram
    participant B as Browser
    participant C as iot-httpd, console host
    participant D as iot-httpd, device host
    B->>C: GET /dev/{ep}/ with the console cookie
    C->>C: check the session and that the tenant has this device
    C-->>B: 302 to {label}.{ui domain}/__session?code=...
    B->>D: GET /__session?code=...
    D->>D: use up the code (30 s, once)
    D-->>B: Set-Cookie __Host-iot-dev-session, 302 to /
    B->>D: GET /
    D-->>B: the device's page
```

`{label}` is `iot-` and the endpoint name. The device session ends when
the console session does, or after 8 hours. A page load without one goes back
through the console.

## What happens to each request

```mermaid
flowchart TD
    A["Request"] --> H{"Host under the UI domain?"}
    H -->|no, the console| F{"A change from<br/>another origin?"}
    F -->|yes| F1["403"]
    F -->|no| C{"Path /dev/{ep}/?"}
    C -->|no| API["Console UI and API"]
    C -->|yes| K["Check session and tenant,<br/>redirect to the device's host"]
    H -->|yes| S{"Session for this host?"}
    S -->|no| R["Page load: back to the console<br/>Anything else: 401"]
    S -->|yes| O{"A change from<br/>another origin?"}
    O -->|yes| F1
    O -->|no| U{"Has dev_tun_ip?"}
    U -->|yes| TUN["Upstream: the tunnel"]
    U -->|no| W{"Relay switched off<br/>for this device?"}
    W -->|yes| X["502"]
    W -->|no| REL["Upstream: iot-relayd"]
    TUN --> Q["Forward without cloud cookies,<br/>Origin, Referer and x-relay-* headers"]
    REL --> Q
    Q --> Y{"Reply in time?"}
    Y -->|no| G["504"]
    Y -->|yes| Z{"Relay, and the board<br/>has not connected yet?"}
    Z -->|yes| P["503 waiting page, reloads every 2 s"]
    Z -->|no| OUT["Reply, its cookies kept to this host"]
```

A device serves from `/` on its host, so nothing in its pages is rewritten. From
its replies the proxy removes what would reach other hosts: a cookie's `Domain`,
`__Host-` cookies, `Clear-Site-Data` and `Strict-Transport-Security`.

With no UI domain and `cloud.proxy.ui.shared.origin` set, the device is served
under `/dev/{ep}/` on the console's origin instead, and the proxy rewrites the
`<base href>`, cookie `Path` and `Location` to match. **This lets a device's
script act as the operator.** With neither set, `/dev/` is refused.

## Over the VPN tunnel

```mermaid
sequenceDiagram
    participant B as Browser
    participant H as iot-httpd, device host
    participant D as data store
    participant V as Device
    B->>H: GET / with the device-host session
    H->>D: read cloud.endpoints
    D-->>H: dev_tun_ip
    H->>V: GET / over the tunnel, cloud cookies removed
    V-->>H: index.html
    H-->>B: index.html
    B->>H: POST /api/v1/auth/login
    H->>V: POST /api/v1/auth/login
    V-->>H: Set-Cookie
    H-->>B: Set-Cookie, this host only
```

## Over the relay

The board is behind NAT with no tunnel, so the cloud asks it to connect. The
request waits until it does.

```mermaid
sequenceDiagram
    participant B as Browser
    participant H as iot-httpd, device host
    participant R as iot-relayd
    participant M as DM server
    participant E as ESP32-S3
    B->>H: GET /
    H->>R: GET / with X-Relay-Endpoint
    R->>R: queue the board with a one-time token
    R-->>H: 503, X-Relay-State waiting
    H-->>B: waiting page, reload in 2 s
    R->>M: cloud.relay.wanted (through the data store)
    M->>E: LwM2M Execute /33001/0/0 with the token
    E->>R: WebSocket over TLS, through Caddy at /relay/*
    B->>H: GET / (reload)
    H->>R: GET /
    R->>E: request id and HTTP request
    E-->>R: request id and HTTP response
    R-->>H: response
    H-->>B: response
```

**Cancel** on the waiting page posts to `/__relay/cancel`, which drops
the board from the queue. Only the proxy may set the `X-Relay-*` headers: it
removes any the browser sends.

## Settings

| Key | Meaning |
|---|---|
| `cloud.proxy.ui.domain` | the domain device hosts are under |
| `cloud.proxy.ui.shared.origin` | serve devices on the console's origin when there is no domain |
| `cloud.endpoints` | the devices, their tenant and `dev_tun_ip` |
| `cloud.proxy.device.ui.port` | the device's web server port over the tunnel (8080) |
| `cloud.relay.disabled.endpoints` | devices with the relay switched off |
| `cloud.relay.answer.max.sec` | the longest a relayed request waits |
