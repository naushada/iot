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

## What relayd does, and what it does not

`iot-relayd` carries requests to a board that has no VPN tunnel. It has no part
in names or certificates: a device's host name works the same over the tunnel.

| Part | Does |
|---|---|
| Caddy | ends TLS for the console and every device host, gets and renews certificates |
| `iot-httpd` | sessions, tenant check, choosing the route, `/internal/tls-ask` |
| `iot-relayd` | holds the board's WebSocket, queues and matches requests, issues one-time tokens |
| DM server | tells the board to connect (LwM2M Execute with the token) |
| Board | connects out to Caddy, checking its certificate against the public CA list, and answers requests |

`iot-relayd` speaks plain HTTP inside the cloud: port 8081 for boards (reached
only through Caddy) and 8082 on loopback for `iot-httpd`. The relay is therefore
**not end to end**: Caddy and the cloud services see what passes between the
browser and the board, including the board's login.

## Certificates

Three different credentials are involved.

| Used for | Credential | Made by | Private key is on |
|---|---|---|---|
| Browser to `{label}.{ui domain}` | Let's Encrypt certificate, CN and SAN are that one host | Caddy | the cloud server |
| Browser to the board on the local network, HTTPS | self-signed certificate ([16](../../esp32/docs/16-https.md)) | the board | the board |
| Board to bootstrap and DM (DTLS) | pre-shared key, no certificate | provisioning | board and cloud |

A board needs nothing for the first: no certificate is sent to it, and it makes
none. The relay connection uses the console's certificate, not the device
host's.

### The first time a device is opened

Caddy has no certificate for a new host name. It asks `iot-httpd` whether it
should get one, so that a stranger cannot make it request certificates for any
name under the domain.

```mermaid
sequenceDiagram
    participant B as Browser
    participant C as Caddy
    participant H as iot-httpd
    participant L as Let's Encrypt
    B->>C: TLS hello for iot-{ep}.{ui domain}
    C->>H: GET /internal/tls-ask?domain=...
    H->>H: a device host of a device in cloud.endpoints?
    alt no
        H-->>C: 404
        C-->>B: handshake fails
    else yes
        H-->>C: 200
        C->>L: order a certificate for that host
        L->>C: challenge: prove you answer for the host
        C-->>L: answer
        L-->>C: certificate
        C-->>B: handshake completes
    end
```

Later visits use the stored certificate; Caddy renews it before it expires.
`/internal/tls-ask` answers 404 to anything Caddy forwarded from outside.

- **Public:** every certificate is listed in public certificate transparency
  logs, so a device's endpoint name (its serial) can be read by anyone. A
  certificate does not give access to the device.
- **Limit:** Let's Encrypt issues 50 new certificates in 7 days for one
  registered domain. A wildcard certificate, which needs DNS validation, removes
  the limit.
- **DNS:** every name under the domain must resolve to the cloud. DuckDNS does
  this for subdomains; another DNS provider needs a wildcard record.

## Checking a live cloud

Replace the names with yours.

```sh
# The certificate a device host presents
echo | openssl s_client -connect iot-SERIAL.DOMAIN:443 \
    -servername iot-SERIAL.DOMAIN 2>/dev/null |
    openssl x509 -noout -subject -issuer -dates -ext subjectAltName

# On the server: the setting, the registrations, the board's relay connection
docker exec iot-ds-server ds-cli --socket=/var/run/iot/data_store.sock \
    get cloud.proxy.ui.domain
docker exec iot-ds-server ds-cli --socket=/var/run/iot/data_store.sock \
    get cloud.lwm2m.registrations
docker logs iot-relayd --since 10m
```

| Seen | Likely cause |
|---|---|
| Launch UI answers 403 | neither `cloud.proxy.ui.domain` nor the shared origin is set |
| TLS error on a device host | the name is not a known device, the Caddy block is missing, or the certificate limit is reached (see Caddy's log) |
| "Waiting for the device to connect" stays | the board is offline or not registered, or `iot.relay.enable` is off, or it still has a default password |
| Board does not register; `refused ep=` in the DM or bootstrap log | its endpoint name does not belong to the PSK identity it used |

## Settings

| Key | Meaning |
|---|---|
| `cloud.proxy.ui.domain` | the domain device hosts are under |
| `cloud.proxy.ui.shared.origin` | serve devices on the console's origin when there is no domain |
| `cloud.endpoints` | the devices, their tenant and `dev_tun_ip` |
| `cloud.proxy.device.ui.port` | the device's web server port over the tunnel (8080) |
| `cloud.relay.disabled.endpoints` | devices with the relay switched off |
| `cloud.relay.answer.max.sec` | the longest a relayed request waits |
