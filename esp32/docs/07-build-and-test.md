# 07. Build and test

## build.sh

```
esp32/build.sh linux     build, run tests, copy binaries to esp32/dist/linux/
esp32/build.sh esp32 [chip]  build firmware for esp32 (DevKit, default) or esp32s3,
                         copy the images to esp32/dist/<chip>/ (see 12)
```

- Podman if present, else Docker. Nothing is compiled on the host.
- ESP32 uses the `espressif/idf:v5.4` image, as `esp-p2p-phone` does.
- A failing test fails the Linux build.
- The build context is the repo root, because sources are shared with `apps/`
  and `modules/`.
- The UI is built in a Node 16 container.
- Flashing stays a separate script.

## Milestones and acceptance

| # | Milestone | Done when |
|---|---|---|
| M1 | Linux core | emulated device bootstraps and registers to a test cloud over DTLS, and shows online |
| M2 | Web UI | log in, set the BS URI and PSK, see the connection state change |
| M2c | Firewall engine | rule list parsed and matched by host unit tests; the Firewall Rules tab saves and reads back in emulation; bad lists are refused |
| M2b | Cloud VPN tab | **built**: a device with VPN off receives no certificates; turning it on restores them (checked by `e2e.sh`) |
| M3 | ESP32 on Wi-Fi (steps M3a to M3d in 12) | M1 and M2 on a real board; free RAM recorded; NAT and a port forward work; a drop rule stops traffic on the board |
| M4 | OTA | update succeeds; a bad image rolls back; a Pi package is refused |
| M5 | Cellular, GPS | registers over cellular; position shows on the cloud map |
| M6 | CAN, LwM2M Send | OBD-II changes reach the cloud map without waiting for a poll, with no device UI open |
| later | VPN | separate spec |

## Commands

Milestone status is in the [index](README.md#status).

| Command | What it does |
|---|---|
| `esp32/build.sh linux` | build, run unit tests, build the UI, copy binaries and `www/` to `esp32/dist/linux/` |
| `esp32/build.sh esp32 [esp32\|esp32s3]` | M3a: build the firmware in the ESP-IDF container, copy the images to `esp32/dist/<chip>/` |
| `esp32/build.sh lint` | clang-format, cpplint, clang-tidy, Doxygen |
| `esp32/build.sh format` | apply clang-format |
| `esp32/test/cloud/e2e.sh` | emulated device against the real cloud servers |

The end-to-end test needs the cloud servers, built once with
`esp32/test/cloud/build.sh`, and the UI from `esp32/build.sh linux`. It checks
that the device serves the esp32 UI build, then commissions the device through
the device UI's HTTP API.

The emulation runs two processes: `esp32-core` starts `esp32-web` and restarts
it if it stops. In a Linux container:

```
esp32-core --schema schema.lua --data <dir> --web ./esp32-web --www <ui build>
```

The first login is `admin` / `admin`, as on the Linux device.

M2c: `core/net/firewall.*` parses and matches the rule list, and
`FirewallService` applies `net.custom.rules` and publishes `net.state`,
`net.rules.applied.count` and `net.last.apply.unix`. A bad list is refused when
saved (400 with the reason). The emulation has no packets to filter, so the
matcher is covered by host unit tests; the lwIP hook that calls
`FirewallService::Filter` comes with M3. The e2e test saves rules through the
API, reads them back, and checks that a rule cutting the web port is refused.

## The device UI

`iot-ui` is built with `ng build --configuration esp32` (Node 16 container, run
by `build.sh`). That configuration swaps in `environment.esp32.ts`, which:

- hides the menus this device lacks: VPN, HTTP, MQTT, DDNS, Containers, Terminal;
  Routing and Services stay (11);
- hides the Sensors tab (GPS stays) and the Advanced > Transfer tab;
- offers the enable switch on every service but `httpd`;
- offers the Engineer role on the Users page, and lets an Engineer change
  settings (`SessionService.canEdit`). Users and Containers stay Admin-only.

The default (Linux device) build is unchanged: `canEdit` equals `isAdmin` there.
Clicking through the pages in a browser is not automated; the e2e test checks
the served bundle, not the rendered menus.

It checks the `lwm2m-bs` and `lwm2m-dm` servers only. `iot-cloudd` is not run,
so the cloud UI's Endpoints page is not covered.
