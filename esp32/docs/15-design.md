# 15. Design: components, web to core, startup

This describes the code as it is. Where it differs from an earlier spec, the
differences are listed at the end.

## Components

On the ESP32 the web side and the core are two tasks in one firmware. They share
no data: everything between them is a line of text in a queue (02).

```mermaid
flowchart LR
    browser["Browser: iot-ui"]

    subgraph firmware["ESP32 firmware"]
        subgraph web["web task"]
            http["HttpServer"]
            api["web::Api<br/>sessions, long-poll"]
            link["web::CoreLink"]
            http --> api --> link
        end

        toCore[["to_core LineQueue"]]
        toWeb[["to_web LineQueue"]]

        subgraph core["core task"]
            proto["ProtocolServer<br/>line dispatcher, no HTTP"]
            config["ConfigService"]
            store["DataStore"]
            publish["PublishUplink<br/>PublishServices"]
            fw["FirewallService"]
            proto --> config
            config -->|mirrors values| store
            publish --> store
            fw --> store
            store -.->|changed keys| proto
        end

        subgraph client["LwM2M client thread"]
            runner["DeviceRunner"]
            dc["DeviceClient"]
            channel["MbedtlsChannel"]
            runner --> dc --> channel
        end

        flash[("config partition<br/>config.lua")]
        www[("www partition<br/>UI and schema.lua")]
        net["esp_netif, Wi-Fi, lwIP"]
    end

    cloud["Cloud: bootstrap and DM servers"]

    browser <-->|HTTP| http
    link --> toCore --> proto
    proto --> toWeb --> link
    config <--> flash
    www --> http
    www --> config
    publish --> net
    runner -->|iot.conn.state, iot.dm.uri| store
    channel <-->|CoAP over DTLS| cloud
    net -->|packet filter hook| fw
```

In the Linux emulation the two sides are two processes, `esp32-core` and
`esp32-web`, and the two queues are pipes on the web process's stdin and stdout.
`ProtocolServer`, `CoreLink`, `Api` and `HttpServer` are the same code in both.

`HttpServer` is the only web server. `ProtocolServer` has no socket: it reads
request lines from `to_core` and writes reply and event lines to `to_web`. Its
paths, such as `/v1/session`, are names in that line protocol (02).

## How a password travels

| Hop | Form |
|---|---|
| Browser to `HttpServer` | plain text in the JSON body, over plain HTTP |
| `web::Api` to `to_core` | plain text |
| `ProtocolServer` to `users::Verify` | plain text |
| `users::Verify` | SHA-256 of it, compared with the stored hash |

After login the browser holds only a session cookie (`HttpOnly`,
`SameSite=Strict`). `web::Api` keeps the role and puts it on each line.

- Over plain HTTP, anyone who can capture the network traffic can read the
  password and the cookie. HTTPS (16, ESP32-S3 only) closes this.
- The stored hashes are one SHA-256 with no salt.
- `schema.lua` ships the hash of `admin` as the admin password. Change it.

## One pass of the core loop

```mermaid
flowchart TD
    start(["RunCore loop"]) --> cfg["Build RunnerConfig from config"]
    cfg --> up{"Uplink up?"}
    up -->|yes| conf["runner.Configure with the uplink"]
    up -->|no| idle["Clear the bootstrap URI<br/>so the client stays idle"]
    idle --> conf
    conf --> fw["Refresh firewall rules"]
    fw --> wifi["Apply saved Wi-Fi networks<br/>and the router setting"]
    wifi --> pub["PublishUplink, then PublishServices"]
    pub --> readings["Publish heap readings;<br/>once a second also stats,<br/>NAT flows and AP clients"]
    readings --> pop{"Line from to_core<br/>within 100 ms?"}
    pop -->|yes| handle["server.Handle: one request"]
    pop -->|no| flush
    handle --> flush["server.Flush: events for<br/>watched keys that changed"]
    flush --> start
```

## Publishing the uplink

```mermaid
flowchart TD
    pu["PublishUplink"] --> read["ReadNetifs"]
    read --> router{"Router running?"}
    router -->|no| drop["Leave out the access point"]
    router -->|yes| batch
    drop --> batch["One batch Set: net.iface.active,<br/>net.ifaces, net.routes, net.dns"]
    batch --> each{"For each netif"}
    each -->|wlan0| pw["PublishWifi: wifi.*"]
    each -->|eth0, wwan0| later["No publisher yet:<br/>added with the driver"]
```

## Startup

```mermaid
sequenceDiagram
    autonumber
    participant M as app_main
    participant F as Flash
    participant S as DataStore
    participant W as Wi-Fi and lwIP
    participant C as core task
    participant L as LwM2M thread
    participant H as web task

    M->>M: init NVS, netif and event loop
    M->>F: mount config and www
    M->>M: log the reset reason
    M->>S: create store, ConfigService and FirewallService
    M->>F: load schema.lua and saved config.lua
    M->>S: mirror config values, set iot.version
    M->>W: StartWifi
    M->>W: install the firewall hook
    M->>C: spawn core
    M->>H: spawn web

    par core task
        C->>L: DeviceRunner starts its thread
        L->>S: iot.conn.state = idle
        C->>S: ProtocolServer subscribes
        loop every pass, about 100 ms
            C->>L: Configure when settings or uplink change
            C->>W: read netifs and Wi-Fi state
            C->>S: publish uplink, bearer and service status
        end
    and web task
        H->>H: create CoreLink, Api and HttpServer
        H->>H: listen on the HTTP port
    end
```

The two tasks do not greet each other. A request that arrives before the core
loop is running waits in `to_core`, for at most the 5 s reply limit.

## Connecting to the cloud

The client thread starts at boot. It opens a session only once the serial,
bootstrap URI and PSK are set and an uplink is up.

```mermaid
sequenceDiagram
    autonumber
    participant L as LwM2M thread
    participant S as DataStore
    participant B as Bootstrap server
    participant D as DM server

    L->>S: bootstrapping
    L->>B: DTLS-PSK handshake, BS identity
    L->>B: POST /bs
    B->>L: write Security and Server objects, then finish
    L->>S: bootstrapped
    L->>S: dm-connecting
    L->>D: DTLS-PSK handshake, DM identity
    L->>S: dm-connected
    L->>D: POST /rd (register)
    D->>L: 2.01 Created
    L->>S: registered
    loop while registered
        L->>D: registration update (and ping if iot.nat.keepalive > 0)
        D->>L: read, write, observe
        L->>D: response
    end
```

```mermaid
stateDiagram-v2
    [*] --> idle
    idle --> bootstrapping: configured and uplink up
    bootstrapping --> bootstrapped: account received
    bootstrapped --> dm_connecting
    dm_connecting --> dm_connected: DTLS up
    dm_connected --> registered: registration accepted
    bootstrapping --> failed: no session or 30 s timeout
    bootstrapped --> failed: unusable account
    dm_connecting --> failed: no session
    dm_connected --> failed: refused or no answer
    registered --> failed: no answer or session closed
    failed --> bootstrapping: after 10 s
    registered --> idle: settings or uplink changed
```

`dm_connecting` and `dm_connected` are `dm-connecting` and `dm-connected` in
`iot.conn.state`. A change of settings or uplink returns any state to `idle`.

## Web to core: a request

`CoreLink` sends one request and waits for the reply with the same id. The web
task serves nothing else while it waits.

```mermaid
sequenceDiagram
    autonumber
    participant B as Browser
    participant A as web::Api
    participant K as CoreLink
    participant P as ProtocolServer
    participant G as ConfigService

    B->>A: POST /api/v1/auth/login
    A->>K: Call POST /v1/session
    K->>P: 1 POST /v1/session - {user, password}
    P->>G: verify the password
    P->>K: 1 200 {role}
    K->>A: reply
    A->>B: session cookie

    B->>A: POST /api/v1/db/set
    A->>K: Call PATCH /v1/config
    K->>P: 2 PATCH /v1/config engineer {key: value}
    P->>G: check role and value, save, mirror to the store
    P->>K: 2 202 {count}
    A->>B: {ok, changed}
```

A read (`/api/v1/db/get`, `/api/v1/status`) asks for `/v1/config` or
`/v1/state`. The core answers with one `* EVENT` line per key and then `200`.
The web side keeps no copy of the values.

## Web to core: live updates

```mermaid
sequenceDiagram
    autonumber
    participant B as Browser
    participant A as web::Api
    participant P as ProtocolServer
    participant S as DataStore
    participant X as A publisher

    B->>A: GET /api/v1/status?timeout=N
    opt first long-poll
        A->>P: POST /v1/watch ["/v1/state"]
        P->>A: snapshot events, then 200
    end
    Note over A: the request is held
    X->>S: Set
    S-->>P: subscriber records the key
    P->>A: * EVENT /v1/state/key {value}
    A->>P: GET /v1/state
    P->>A: events, then 200
    A->>B: fresh status
    Note over A,P: after 60 s without a long-poll
    A->>P: DELETE /v1/watch
```

On the ESP32 the web task looks for new lines every 200 ms; in the emulation the
pipe wakes it at once. If nothing changes, the held request is answered when its
timeout ends.

## Where the code differs from earlier specs

| Spec | Says | Code does |
|---|---|---|
| 02 | the watch covers `/v1/config` and `/v1/state`, sent when the first browser connects | watches `/v1/state` only, sent on the first long-poll |
| 02 | a full send queue replaces a waiting value with the newer one for that key | `LineQueue` drops the oldest lines past 24 KB, whatever they are |
| `ports/posix/http_server.h` | the ESP32 port uses `esp_http_server` | the firmware uses this same `HttpServer` |

The second row matters: a read can still answer `200` with values missing,
because the dropped lines are the oldest events of its snapshot ([#589](https://github.com/naushada/iot/issues/589)).
