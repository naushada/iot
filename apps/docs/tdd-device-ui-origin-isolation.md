# TDD: give each device's UI its own origin

Status: **implemented, deployed and checked on a real board** (2026-12-31). Part of
the security review in #628. How the proxy works:
[device-ui-proxy.md](device-ui-proxy.md).


## The problem

Device pages are served from the cloud console's own origin, under
`/dev/{endpoint}/`. The browser therefore treats a device's script as the
console's script: a request it makes to `/api/v1/...` carries the operator's
session cookie. `HttpOnly` hides the cookie's value but does not stop this, and
the proxy stripping the cookie on the way to the device does not either.

```mermaid
sequenceDiagram
    participant O as Operator (admin)
    participant H as iot-httpd (console origin)
    participant X as Tampered device
    O->>H: Launch UI, GET /dev/{ep}/
    H->>X: GET /
    X-->>H: page with a script
    H-->>O: the page, on the console's origin
    O->>H: POST /api/v1/users, sent by the script with the operator's cookie
    H-->>O: 200, new platform administrator
    Note over X,H: whoever controls the device can now log in to the cloud
```

It applies to the tunnel and the relay alike, and crosses tenants: one tenant's
device can act with the rights of a platform operator who opens it.

**Test:** `modules/http-server/test/device_origin/run.sh` runs `ds-server`,
`iot-httpd`, Caddy and headless Chromium in Podman with a hostile device page.
With `SHARED=1` (devices on the console's origin, as before the fix) it fails:
the page creates a platform administrator, which then logs in. With device
hosts it passes, and the device UI still keeps its login and survives a reload.

Until this is deployed, open the UI only of devices you trust. Doing so while
logged in with a Viewer account limits what a script can change.

## Why the smaller fixes are not enough

| Idea | Why not |
|---|---|
| Check `Origin` or `Referer` on the API | the device script has the same origin as the console |
| CSP `sandbox` without `allow-same-origin` | the page gets an opaque origin, so the `SameSite=Strict` device login stops working |
| One separate origin shared by all devices | protects the console, but one device's script could still use another device's UI |
| Another port on the same host | cookies ignore the port |

## Design

Each device UI gets its own host name under the console's:
`{label}.{ui domain}`, for example `iot-0123456789ab.in-iot.duckdns.org`.

```mermaid
flowchart TD
    A["Request reaches iot-httpd"] --> H{"Which Host?"}
    H -->|console| C{"Path under /dev/{ep}/?"}
    C -->|yes| K["Check session and tenant,<br/>redirect to the device's host<br/>with a one-time code"]
    C -->|no| API["Console UI and API<br/>(Origin checked on changes)"]
    H -->|"{label}.{ui domain}"| S{"Session for this device?"}
    S -->|no| R["Redirect to the console"]
    S -->|yes| P["Proxy to the device only.<br/>No console API on this host"]
    H -->|anything else| N["404"]
```

```mermaid
sequenceDiagram
    participant B as Browser
    participant C as iot-httpd, console host
    participant D as iot-httpd, device host
    participant V as Device
    B->>C: GET /dev/{ep}/ with the console cookie
    C->>C: check session and tenant, make a code (30 s, single use)
    C-->>B: 302 to https://{label}.{ui domain}/__session?code=...
    B->>D: GET /__session?code=...
    D->>D: use up the code
    D-->>B: Set-Cookie for this host only, 302 to /
    B->>D: GET /
    D->>V: GET / (tunnel or relay)
    V-->>D: index.html
    D-->>B: index.html, unchanged
```

### Rules

The device hosts are still the same *site* as the console, so `SameSite=Strict`
alone does not separate them. All of these are needed.

| Rule | Stops |
|---|---|
| Console refuses a change whose `Origin` is not itself | a device page posting to the console |
| Console cookie is `__Host-` prefixed, `Secure`, no `Domain` | a device host setting or shadowing it |
| Proxy removes `Domain` from device `Set-Cookie` | a device setting cookies for its parent domain |
| Device-host session is valid for one device's host, never for the console API | reuse elsewhere |
| Device host refuses a change whose `Origin` is not itself | one device posting to another |
| Proxy strips the cloud's cookies before forwarding, as now | the device learning them |
| Console sends `frame-ancestors 'none'` | a device page framing the console |

`{label}` is `iot-` and the endpoint name, such as `iot-0123456789ab`, so an
operator can read it. Certificates are logged publicly, so **this publishes each
device's endpoint name** (its MAC address today, a serial number later). That
was accepted on 2026-12-31. A name that a host label cannot hold as it is gets
`--` and a hash, so no two devices share a host.

### Later: other host names

The name comes from one function, `origin::Label()`, so more sources can be
added: the serial number from the cloud's records, then a host name chosen in
the device UI. The device is what this design guards against, so for a chosen
name (agreed 2026-12-31):

- it is tied to the serial number the cloud has verified, never to one the
  device types in;
- a name another device already has is refused;
- the serial-based name keeps working, so a bad or duplicate name cannot lock
  the operator out.

Operator approval is optional: it controls what appears in the public
certificate logs. Every new name needs a certificate.

### Certificates

| | On-demand (proposed) | Wildcard |
|---|---|---|
| How | Caddy gets a certificate the first time a host is opened, after asking `iot-httpd` whether the label exists | one `*.{ui domain}` certificate by DNS-01 |
| Caddy image | the stock `caddy:2` that runs now | custom build with a DNS plugin |
| Secrets on the server | none new | DNS provider token |
| Limit | Let's Encrypt allows about 50 new certificates a week per registered domain | none |
| First open of a device | a few seconds longer | no delay |

On-demand is enough for a small fleet. Move to a wildcard before the number of
devices opened for the first time in a week gets near the limit. The limit and
whether `duckdns.org` names count separately should be checked before building.

DNS needs nothing: `x.in-iot.duckdns.org` already resolves to the cloud.

### Changes

| Where | Change |
|---|---|
| `iot-httpd` | route by `Host`; one-time codes and device sessions; `Origin` check; `__Host-` cookie; certificate check for Caddy, not reachable from outside |
| Data store | `cloud.proxy.ui.domain` |
| Caddy | a `*.{ui domain}` site with on-demand TLS |
| Cloud UI | none: Launch UI still opens `/dev/{ep}/` |
| Devices | none: they serve from `/` as they do on the LAN |

## Settings

Read by `iot-httpd` when it starts, so restart it after a change. The web API
cannot set them.

| Key | Meaning |
|---|---|
| `cloud.proxy.ui.domain` | device hosts are `{label}.` this. Also the argument `ui-domain=` |
| `cloud.proxy.ui.shared.origin` | without a domain, serve devices on the console's origin and accept the risk |

With a domain set:

- **Every name under it is a device host.** The console must not be served from
  one, `www.` included.
- **The console needs HTTPS.** Its cookie is `Secure`, so a login over plain
  HTTP, such as `http://<ip>:8080`, no longer works.
- Everyone signs in again once, because the cookie's name changes.

Without a domain and without `shared.origin`, **Launch UI is refused**. That
includes every cloud as it is configured today, so set one of them when
upgrading.

## Deploying

Done on 2026-12-31. For the cloud at `in-iot.duckdns.org`, add to its Caddyfile (the
global block goes first in the file):

```
{
    on_demand_tls {
        ask http://iot-cloudd:8080/internal/tls-ask
    }
}

*.in-iot.duckdns.org {
    tls {
        on_demand
    }
    handle /relay/* {
        respond 404
    }
    handle {
        reverse_proxy iot-cloudd:8080
    }
}
```

Then, with the new image:

```
docker exec iot-ds-server ds-cli --socket=/var/run/iot/data_store.sock \
    set cloud.proxy.ui.domain in-iot.duckdns.org
docker restart iot-httpd
```

Then check Launch UI with a real board, over both the tunnel and the relay. So far
it has been checked over the relay.

`duckdns.org` is on the Public Suffix List, so `in-iot.duckdns.org` counts as a
registered domain of its own with Let's Encrypt's limit of 50 new certificates
in 7 days ([rate limits](https://letsencrypt.org/docs/rate-limits/)). Renewals
of hosts already issued are not the concern; first opens of many new devices
are. A wildcard certificate removes the limit.

## Decisions

| Item | Choice |
|---|---|
| Certificates | on demand, so the shared `caddy:2` image is unchanged |
| Host names | readable, `iot-{endpoint}` |
| A cloud with no domain name | Launch UI refused unless `shared.origin` accepts the risk |
