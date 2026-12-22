# 01. Scope and architecture

## Version 1

In: Wi-Fi, cellular data, GPS, CAN/OBD-II telemetry, LwM2M bootstrap and
registration over DTLS-PSK, device web UI, OTA.

In (from lwIP and FreeRTOS, see 11): Routing (routes, interface priority, NAT, port
forwards), a stateless packet filter, and Services (task status and enable
switches).

Out: VPN (placeholder only), so "Launch UI" from the cloud does not work. Also
out: sensors, SMS control, containers, MQTT, DDNS and remote shell (version 2,
see 09), local firmware upload.

Users: admin, engineer and viewer roles (03), so user management is in version 1.
The existing device UI knows only Admin and Viewer. It needs a small change so an
engineer can edit settings, and so the Users page offers the engineer role.

Target: ESP32-S3, 16 MB flash and 8 MB PSRAM (suggested; ordered, variant to be
confirmed). Bring-up starts on an ESP32 DevKit (12). Linux emulation
builds the same core and UI.

The cloud UI gains one tab for the VPN switch (08).

## Folders

```
esp32/
  build.sh        build for linux or esp32
  core/           portable logic: config, LwM2M, CoAP, OTA, telemetry
  web/            web server and /api/v1 mapping (portable part)
  (no ui/)        the web assets are the existing `iot-ui` built with its `esp32`
                  configuration, into dist/<target>/www
  hal/            interfaces, plus hal/fakes for tests
  cal/            Cellular Abstraction Layer and modem profiles
  ports/linux/    emulation (processes and pipes)
  ports/posix/    sockets and the HTTP server, shared by Linux and ESP32 (lwIP)
  ports/esp32/    ESP-IDF project, drivers, partition table
  config/         Lua schema and defaults
  test/           GoogleTest
  scripts/        helpers
  docs/           these specs
```

## Parts

```
browser ── HTTP ──> web  ══ line protocol ══>  core ── DTLS ──> cloud
                                                |
                                               HAL: Wi-Fi, modem, CAN, flash
```

| | Linux | ESP32-S3 |
|---|---|---|
| web and core | two processes | two FreeRTOS tasks |
| channel | pipes | queues carrying the same lines |

The web part never touches hardware, config storage or the cloud. The core never
parses HTTP.

## Data store (publish and subscribe)

On the Linux device, daemons are separate processes that talk through
`ds-server`. On ESP32 they are tasks in one firmware, with an in-process data
store that keeps the same model:

- A module **publishes** by setting a key. Others **subscribe** to the keys they
  need. Modules do not call each other.
- Subscribers are notified as soon as the key is set. There is no timer and no
  delay.
- A module may set several keys in one call. They are written together, with one
  timestamp, and subscribers are then told of each changed key.
- By default a notification is sent only when the value changes, as `ds-server`
  does today. A key marked `notify = "every"` (periodic readings) is sent on every
  publish.
- The store holds the current value of each key. No other copy is kept.
- There are two independent subscribers for leaving the device:
  - the **LwM2M uploader** pushes telemetry to the cloud with LwM2M Send (04),
    whether or not anyone has the device UI open;
  - the **line protocol** serves the web side only while a browser is connected.

## Code reuse

The current stack depends on ACE and on a data-store daemon. Neither exists on
ESP32. C++17, so that sources can be shared with `apps/`.

| Existing code | Plan |
|---|---|
| LwM2M codecs, object store, registration and bootstrap state machines | reuse; replace ACE logging with a small shim. Portability is to be checked file by file |
| OBD-II decoder, AT and NMEA parsers | reuse |
| tinydtls, `dtls_adapter` | not used; a new DTLS layer on mbedTLS from ESP-IDF |
| `udp_adapter`, `main.cpp` wiring | rewrite |
| CoAP adapter | decide after checking its ACE use |
| data-store server and client | replace with an in-process store that keeps the same key names |

Shared files are compiled from their present location, not copied. Any change to
them must keep the Linux device and cloud builds working.
