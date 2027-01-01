# 02. Line protocol (web to core), version 1

REST-like: method, versioned path, status code, JSON body. No HTTP headers.

## Framing

- UTF-8, one message per line, `\n` terminated, at most 512 bytes.
- Fields are separated by one space. A JSON body always comes last.

```
request : <id> <METHOD> <path> <role> [<body>]
response: <id> <status> [<body>]
event   : * EVENT <path> <body>
```

`id` is 1 to 65535, chosen by the web side. `role` is `-`, `viewer`, `engineer` or `admin`,
taken from the web session. The version is the first path segment.

## Resources

| Method and path | Meaning |
|---|---|
| `GET /version` | supported versions, e.g. `{"versions":["v1"]}` |
| `POST /v1/session` | body `{"user":..,"password":..}`; returns the role |
| `GET /v1/config` | all config entries the role may read, one `* EVENT` line each, then 200 |
| `GET /v1/config/<key>` | one entry |
| `PUT /v1/config/<key>` | set; body is the value |
| `PATCH /v1/config` | set several: `{"<key>":value,..}`, all or nothing |
| `DELETE /v1/config/<key>` | back to the default |
| `GET /v1/state`, `GET /v1/state/<key>` | reported state and readings, sent the same way |
| `POST /v1/watch` | body: list of keys or containers; adds them, sends their values, then changes |
| `DELETE /v1/watch` | body: list of paths to stop; no body stops everything |
| `POST /v1/actions/<name>` | `reboot`, `factory-reset`, `wifi-scan` |
| `POST /v1/actions/ui-served` | sent by the web side once it has served the UI; keeps a newly updated image |
| `GET /v1/update` | firmware version and slots |
| `POST /v1/update` | one piece of an update package: `{"offset":n,"last":false,"data":"<base64>","upload":"<id>"}`; admin only, not with the default password. 409 carries `"expected"` |
| `GET /v1/log` | recent log lines, `{"text":..}` |
| `GET /v1/users` | accounts without hashes |
| `POST /v1/users` | create or update one: `{"id":..,"password":..,"access":..}`; admin only |
| `DELETE /v1/users/<id>` | remove one; admin only |

Firmware goes in pieces of at most 8 KB (before base64), one at a time, each
after the reply to the one before. Offset 0 starts again.

A request is one line, so it can be longer than 512 bytes (up to the 16 KB body
limit); the core does not yet join `PART` lines in requests.

## Status codes

200 OK, 202 accepted (in effect later), 204 done with no body, 400 bad request,
401 bad credentials, 403 forbidden, 404 unknown path or key, 409 busy, 413 too
large, 500 internal. An error body is `{"error":"<text>"}`.

## Snapshot and updates

The cloud path does not use this protocol. The web side sends the watch when the
first browser connects, and `DELETE /v1/watch` after the last one has gone (no
request for 60 s). With no watch, the core sends no events.

The watch is one request:

```
1 POST /v1/watch admin ["/v1/config","/v1/state"]
* EVENT /v1/config/cell.apn {"value":"example.apn"}
* EVENT /v1/state/cell.apn {"value":"example.apn"}
* EVENT /v1/state/vehicle.speed {"value":"42","updated":1790000000}
  ... one line per entry ...
1 200 {"count":3}
```

- The core first sends every entry as an event, then the 200 reply. No entry is
  missed between the snapshot and later changes.
- One line per entry means neither side buffers the whole snapshot.
- After the 200, each update is sent as soon as it is published: on change, or
  every time for `notify = "every"` keys. No rate limit and no batching.
- The web side keeps no copy of values. It asks the core each time.
- The one exception is a reader that falls behind: a value still waiting to be
  sent is replaced by the newer one for that key, so the queue stays bounded and
  no key is lost. A value is never cut: its `PART` lines go or stay together.
- Requests and replies are not replaced. On the ESP32, more than 64 KB of them
  waiting drops the oldest ones whole, and the log counts them.
- After either side restarts, the web side sends the watch again.

## What can be watched

A path is a container (`/v1/config`, `/v1/state`) or one key
(`/v1/state/vehicle.speed`), in any mix. The web side can watch only what the
open pages need, and change the list as the user moves between them.

```
4 POST /v1/watch viewer ["/v1/state/vehicle.speed","/v1/state/vehicle.rpm"]
9 DELETE /v1/watch viewer ["/v1/state/vehicle.rpm"]
```

The web side watches the union of what all connected browsers need. An update
goes to the web side and to the LwM2M uploader independently: a slow or closed
browser does not delay the cloud.

## Long bodies

A single entry that does not fit in one line is split: one or more
`<id> PART <text-json>` lines (`* PART` for events), then the final line with
body `""`. The receiver joins the parts and parses the result. Parts of two
messages are never interleaved. Maximum joined body: 16 KiB.

## Example

```
7 PUT /v1/config/cell.apn admin "example.apn"
7 202 {"key":"cell.apn"}
* EVENT /v1/state/cell.apn {"value":"example.apn"}
```

## Rules

- The core checks the role against the key's `access` label (03) on every
  request and replies 403 if it is too low.
- Secret keys can be written but not read.
- A new version adds a path prefix (`/v2`). Within a version, changes only add.
- If the channel closes, the core keeps running; the web side restarts.

## HTTP mapping

The browser keeps today's `/api/v1` calls, so the Angular services do not change.

| HTTP (as `iot-httpd` today) | Line protocol |
|---|---|
| `POST /api/v1/auth/login` | `POST /v1/session` |
| `POST /api/v1/auth/logout` | handled in the web side |
| `POST /api/v1/db/get` | `GET /v1/config`, `GET /v1/state`, filtered by the web side |
| `POST /api/v1/db/set` | `PATCH /v1/config` |
| `GET /api/v1/status?timeout=N` | held open until a watch event, then read fresh with `GET` |
| `GET /api/v1/log` | `GET /v1/log` |
| `POST /api/v1/wifi/scan` | `POST /v1/actions/wifi-scan` |
| `POST /api/v1/system/reboot`, `factory` | `POST /v1/actions/...` |

Other paths return 404. Menu entries for missing features are hidden.
