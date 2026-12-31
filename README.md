# iot — OMA LwM2M 1.1.1 Stack

A C++17 implementation of the OMA Lightweight M2M (LwM2M) device
management protocol on top of CoAP / DTLS, and the system built around it:
a Linux gateway (Raspberry Pi 3B, mangOH Yellow), an ESP32-S3 port, and a
cloud that manages a fleet of both. The Linux I/O layer is built on ACE
(`ACE_Reactor`, `ACE_Task`, `ACE_SOCK_Dgram`).

> **License:** MIT — see [`LICENSE`](LICENSE). For a product overview,
> deployment fit, security posture, and an honest list of current
> limitations, see [`SALES.md`](SALES.md). (Distributed images bundle
> third-party components under their own licenses — see `SALES.md` §6.)

One binary, `lwm2m`, plays either role:

| Role     | Listens on                                  | Roughly speaking            |
|----------|---------------------------------------------|------------------------------|
| `server` | `local=` Bootstrap port + `:5683` DM port   | LwM2M Server + Bootstrap-Server |
| `client` | `local=` LwM2M Client port                  | LwM2M Client (device)        |

## Status (2026-12-31, release v1.6.0)

| Part | Where | What it does |
|------|-------|--------------|
| Linux device | `apps/`, `modules/` | LwM2M client plus small daemons around a shared data store |
| Cloud | `apps/cloud/` | Bootstrap and LwM2M servers, fleet UI, VPN, device-UI relay |
| ESP32-S3 device | `esp32/` | The same LwM2M client and device UI on FreeRTOS; see [`esp32/docs/`](esp32/docs/README.md) |

**Recently added**

- **Device UI without a VPN:** the board opens an on-demand WebSocket to
  `iot-relayd`, and the cloud's **Launch UI** reaches it over that
  ([design](esp32/docs/21-remote-ui-relay-spec.md)). Waits are settings, so a
  weak Wi-Fi link can finish a large page.
- **ESP32-S3 updates from the cloud** ([OTA](esp32/docs/06-ota.md)): download
  over HTTPS into the spare slot, resumed after a break, with live progress.
- **Cloud services without root:** `iot-httpd` and `ds-server` drop to their
  own users.

**Device daemons** (each is optional, and configured through the data store)

| Daemon | Purpose |
|--------|---------|
| `openvpn-client`, `net-router`, `wifi-client` | VPN, NAT and port forwards, Wi-Fi |
| `cellular-client` | Cellular WAN, GPS and SMS |
| `iot-sensord`, `iot-vehicled` | I²C sensors, CAN/OBD-II |
| `iot-mqttd`, `iot-ddnsd`, `iot-smsctld` | MQTT, Dynamic DNS, control by SMS |
| `iot-containerd` | On-device containers |

**Build history** of the core stack:

| Phase | Closes (RDD §6) | State |
|------:|-----------------|-------|
| L1 | ObjectStore + TLV codec carve-out | ✅ |
| L2 | link-format printer + Discover | ✅ |
| L3 | Registration Client + Server + ClientRegistry + mirror skeleton | ✅ |
| L4 | Bootstrap Client + Server FSMs (BUG-001 fixed) | ✅ |
| L5 | Read / Write / Create / Delete / Execute via Resource callbacks | ✅ |
| L6 | SenML JSON + CBOR codecs (BUG-002 fixed) | ✅ |
| L7 | Observe / Notify + threshold engine (D4 NON-default / CON-on-demand) | ✅ |
| L8 | Canonical objects + Linux platform readers + JSON-backed Device | ✅ |
| L9 | App-level wiring + Leshan interop harness + first pcap pass | ✅ |
| L10 | Data-store: typed values (variant), EMP framing, schema, live watch + hot-apply for `iot.{endpoint, lifetime, server.uri}` | ✅ |
| L11 | Packaging: systemd units, GNUInstallDirs install rules, OCI runtime image, end-to-end smoke, [`DEPLOY.md`](DEPLOY.md) | ✅ |
| L16 | `services.*.enable` control plane — per-daemon enable/state gate via ds-server | ✅ |
| L17 | Yocto / OpenEmbedded layer (`meta-iot`) — containerised multi-arch build (x86-64, ARM64, ARMv7) | ✅ |
| L17a | Dependency graph — `depends_on` schema, `DepWatch` helper, `gate.reason="dep_down:<name>"` | ✅ |
| L17b | Ephemeral disable — `ds-cli svc disable --until-boot`, in-memory volatile overlay | ✅ |
| L17c | Per-key ACL — `write_acl`/`read_acl` in schema, Unix peer credential enforcement | ✅ |
| L17d | Rate-limit + chaos coverage — set-rate throttling, random gate-flip harness | ✅ |
| L18 | HTTP REST API server (`iot-httpd`) — AF_UNIX data-store bridge, worker pool, TLS/mTLS, hot-reload | ✅ |
| L19 | Auth module — SHA-256 session cookies, role-based access control (Admin/Viewer), log ring buffer, keep-alive + idle timeout | ✅ |
| L20 | **IoT Manager UI** — Angular 14 SPA with Clarity Design System, collapsible sidebar, long-poll real-time updates, dark/light theme, Debug mode (reveals the data-store key + editable raw value under each form field) | ✅ |

All six binding decisions (D1–D6) are recorded in
[`apps/docs/lwm2m-rdd.md`](apps/docs/lwm2m-rdd.md#11-decisions-log) and
mirrored in [`apps/docs/lwm2m-design.md`](apps/docs/lwm2m-design.md#12-decisions).

## IoT Manager UI

The device's web UI, an Angular 14 and Clarity single-page app in `iot-ui/`,
served by `iot-httpd` (`--www-dir`) and, in a smaller build, by the ESP32-S3.
The cloud has its own UI in `apps/cloud/ui/`.

| Menu | Purpose |
|------|---------|
| Dashboard | Connection status (VPN, WiFi, WAN, LwM2M) and service overview |
| VPN, WAN, LAN, Routing, DDNS | Network configuration |
| LwM2M, HTTP, MQTT | Protocol settings |
| Sensors, Vehicle, Containers | Device features |
| Services, Logs, Terminal | Operation and diagnosis (the terminal is off by default) |
| Users, Software, System | Accounts, updates, storage and partitions |
| Advanced | Data-store keys |

Which menus appear depends on the target.

**Quick start:**
```sh
cd iot-ui && ./serve.sh          # http://localhost:4200
./serve.sh build                 # production build → dist/iot-ui/
```

## Cloud and ESP32-S3

```sh
apps/cloud/run.sh                 # the cloud, from the published image
esp32/build.sh esp32 esp32s3      # firmware and update package
```

See [`apps/cloud/INSTALL.md`](apps/cloud/INSTALL.md) and
[`esp32/docs/07-build-and-test.md`](esp32/docs/07-build-and-test.md).
Releases are `v*` git tags: they publish the RPi update bundle and the cloud
image (`naushada/iot-cloud:stable` and the version number).

## Build

Two paths land everything (`lwm2m` + `ds-server` + `ds-cli` +
`libdatastore_client.a` + tests):

- **Dev image** (`docker/Dockerfile` → `naushada/iot:latest`) — fat
  build environment with ACE_TAO 7.0.0, OpenSSL 3.1.1, mongo-c/cxx,
  tinydtls, gtest. Use this for compiling and running tests.
- **Runtime image** (`packaging/Containerfile` → `iot:l11`) — thin
  multi-stage image for deployment. ~119 MB. See
  [`packaging/README.md`](packaging/README.md).

For a full deploy walkthrough (container + bare-metal paths +
operator cookbook), see [`DEPLOY.md`](DEPLOY.md).

### Dev image (podman or docker)

```sh
podman build -t naushada/iot:latest -f docker/Dockerfile .
```

The image:
- `ubuntu:jammy` base.
- Steps 1–7 install ACE_TAO 7.0.0 to `/usr/local/ACE_TAO-7.0.0`.
- Steps 8–9 build OpenSSL 3.1.1 from `naushada/openssl` fork.
- Steps 10–11 build `mongo-c-driver r1.19` and `mongo-cxx-driver v3.6`.
- Steps 12–13 clone googletest + the project, build tinydtls via
  autoconf, then `cmake .. && make` for the `lwm2m` + `lwm2m_test`
  targets.

### Local (no container)

Needs the same deps installed on the host:

```sh
cd apps/3rdparty/tinydtls && autoconf && autoheader && ./configure && make
cd ../.. && mkdir -p build && cd build && cmake .. && make
```

For a packageable install:

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
make -C build -j"$(nproc)"
make -C build install DESTDIR=/tmp/staging   # or sudo make install for /
```

See [`DEPLOY.md`](DEPLOY.md) for the resulting layout + systemd
integration.

## Quick-start

Plain CoAP, server side:

```sh
./lwm2m local=coap://0.0.0.0:5783 role=server ep=urn:dev:client-1 \
        config=../config
```

Plain CoAP, client side (with auto-Register fallback for non-Bootstrap targets):

```sh
./lwm2m local=coap://0.0.0.0:56830 bs=coap://<server>:5683 role=client \
        ep=urn:dev:client-1 config=../config
```

PSK / DTLS variant — supply `identity=…` and `secret=…` (16-byte hex PSK):

```sh
./lwm2m local=coaps://0.0.0.0:5684 role=server \
        identity=97554878B284CE3B727D8DD06E87659A \
        secret=3894beedaa7fe0eae6597dc350a59525 \
        ep=urn:dev:client-1
```

> This shared `identity=/secret=` is a **manual dev/interop** override only. The
> cloud deployment hardcodes no PSK: each endpoint is provisioned with its own
> key in `cloud.endpoint.credentials`, and the server resolves it live from the
> data store at the handshake (identity derived from the serial). See
> `apps/cloud/CLAUDE.md` → *LwM2M CoAP Server*.

CLI flags:

| Flag       | Required | Meaning                                                                  |
|------------|:--------:|--------------------------------------------------------------------------|
| `local`    | yes      | `coap[s]://host:port` to bind                                            |
| `role`     | yes      | `server` or `client`                                                     |
| `bs`       | client   | `coap[s]://host:port` of the Bootstrap or LwM2M Server                   |
| `identity` | DTLS     | PSK identity (string)                                                    |
| `secret`   | DTLS     | PSK 16-byte key in hex (32 chars)                                        |
| `ep`       | no       | Endpoint name (defaults to `urn:dev:client-1`)                           |
| `config`   | no       | Directory containing `securityObject/`, `serverObject/`, `deviceObject/` |

## Tests

```sh
./apps/build/test/lwm2m_test                                 # core: codecs, FSMs, registry
podman build -f modules/server/relay/Dockerfile.test .       # relay: tests and lint
podman build -f modules/http-server/Dockerfile -t httpd-t .  # web server: builds only...
podman run --rm httpd-t                                      # ...this runs its tests
esp32/build.sh linux && esp32/build.sh lint                  # ESP32 core and web
```

`lwm2m_test` deliberately does not link tinydtls or ACE. Runtime regressions
for DTLS and network I/O are owned by the Leshan interop pass.

**CI does not run most of these.** Each module under `modules/` has its own
gtest suite, off by default (`-DBUILD_..._TESTS=ON`; see its `CMakeLists.txt`),
so run the ones for what you changed. The web handler tests skip themselves
unless `ds-server` is installed. As of v1.6.0 the data store's `LogBufferTest`
suite fails and crashes the test program.

## Yocto / OpenEmbedded build

A complete [Yocto](https://www.yoctoproject.org/) layer (`meta-iot`)
ships under `yocto/meta-iot/`. It builds a **full bootable distribution**
(`iot-image`) for the **Raspberry Pi 3B** — and the per-daemon `.ipk`
feed — with no host-side Yocto install. The entire build runs inside a
podman/docker container.

```sh
cd yocto
./build.sh                           # raspberrypi3-64 image (default)
MACHINE=qemuarm64 ./build.sh         # ARM64 qemu image
TARGET=packagegroup-iot ./build.sh   # just the .ipk feed, no image
./build.sh all                       # every supported machine
```

The host needs only **podman** or **docker**. The container image
clones poky + meta-openembedded + meta-raspberrypi at Scarthgap
(5.0 LTS), copies `meta-iot`, and runs `bitbake iot-image`. Output lands
in `yocto/build/<machine>/`:

- `images/<machine>/iot-image-*.wic.bz2` — flashable SD-card image
  (full gateway stack + kernel modules + Pi Wi-Fi/BT firmware + sshd + opkg).
  A stable `iot-image-<machine>.rootfs.wic.bz2` symlink alongside it always
  points at the newest build.
- `ipk/` — the `.ipk` feed for `opkg install` over ssh

Flash (find the SD device with `lsblk` / `diskutil list` first — write the
whole disk, not a partition), boot, ssh in, then push app updates over ssh:

```sh
bzcat yocto/build/raspberrypi3-64/images/raspberrypi3-64/iot-image-*.wic.bz2 \
  | sudo dd of=/dev/sdX bs=4M conv=fsync status=progress   # macOS: /dev/rdiskN
ssh root@<pi-ip>                                   # sshd baked in (debug-tweaks)
scp yocto/build/raspberrypi3-64/ipk/*/iot-*.ipk root@<pi-ip>:/tmp/   # later updates
ssh root@<pi-ip> 'opkg install /tmp/iot-*.ipk'
```

In the field, app updates ride **LwM2M Object 5 (Firmware Update)** instead of
the manual `scp`/`opkg` above: the cloud points the device at an `.ipk` (or a
`.tar.gz` bundle of every `iot-*.ipk`, for a whole-userspace upgrade) in its
firmware feed and the `iot-ota-stage` helper pulls + verifies (sha256) it
into a tmpfs spool and trips an inotify trigger; the separate `iot-swupdate`
service then installs it, runs config/schema migrations, and restarts or reboots
— decoupled so it survives replacing the running binaries. The download runs
**direct over the public WAN, not the VPN tunnel** (the sha256 arrives over the
trusted DTLS control plane, so the payload transport needn't be trusted), with
retry+resume — so OTA works even when the tunnel is down and a bundle can safely
replace the VPN client itself. See the OTA section in
[`yocto/meta-iot/README.md`](yocto/meta-iot/README.md#ota-updates-lwm2m-object-5)
and the design in [`apps/docs/tdd-yocto-swupdate.md`](apps/docs/tdd-yocto-swupdate.md).

Full docs: [`yocto/meta-iot/README.md`](yocto/meta-iot/README.md) ·
deploy walkthrough: [`DEPLOY.md`](DEPLOY.md) Path C.

### PACKAGECONFIG

| Option           | Default | Effect |
|------------------|---------|--------|
| `mongo`          | ON      | Links mongocxx/bsoncxx. RegistryMirror. Turn OFF for embedded IoT. |
| `gtest`          | OFF     | Builds unit-test binaries. |
| `bcm2837-selftest` | ON      | Builds the vendored bcm2837 driver gtest suite and ships it as the `iot-bcm2837-selftest` boot oneshot (pulls in `gtest`). Turn OFF to build only the `bcm2837_driver` library. |
| `systemd`        | ON      | Installs systemd units + env files. OFF for sysvinit images. |

Override in `local.conf` or via kas:

```
PACKAGECONFIG:remove:pn-iot = "mongo"
```

### Package split

| Package                 | Binary                 | Runtime deps |
|-------------------------|------------------------|-------------|
| `iot-ds-server`         | `/usr/bin/ds-server`   | ACE, Lua |
| `iot-ds-cli`            | `/usr/bin/ds-cli`      | ACE |
| `iot-lwm2m`             | `/usr/bin/lwm2m`       | ACE, Lua, OpenSSL, tinydtls, ±mongo |
| `iot-openvpn-client`    | `/usr/bin/openvpn-client` | ACE, openvpn |
| `iot-net-router`        | `/usr/bin/net-router`  | ACE, nftables, iproute2 |
| `iot-wifi-client`       | `/usr/bin/wifi-client` | ACE, wpa-supplicant, udhcpc |
| `iot-bcm2837-selftest`    | `/usr/bin/bcm2837_test`  | — (gtest, auto via shlibs) |
| `iot-config`            | `/etc/iot/`            | — |

Tiered `packagegroup-iot-{core,full,debug}` meta-packages pull in
what you need — from a minimal LwM2M device to a full gateway.
`iot-bcm2837-selftest` is part of `packagegroup-iot-full`.

### bcm2837 driver library + self-test

The [`naushada/rpi3B`](https://github.com/naushada/rpi3B) BCM2837 driver layer
(GPIO/CLOCK/IRQ/I2C/SPI) is vendored under `modules/bcm2837` (committed as a plain
tree, matching the `apps/3rdparty` convention so the plain `git://` fetch picks
it up) and built as the `bcm2837_driver` static library, linked into `lwm2m`. When
the `bcm2837-selftest` PACKAGECONFIG is on, its GoogleTest suite is built and
shipped as the **`iot-bcm2837-selftest`** systemd oneshot, which runs the
register-layout self-test once at boot and logs pass/fail to the journal:

```sh
systemctl status iot-bcm2837-selftest
journalctl -u iot-bcm2837-selftest
```

> **Build branch knob.** `IOT_BRANCH` selects the iot source branch the recipe
> fetches; it defaults to `main` (which carries the bcm2837 integration). Override
> for a release/feature image, e.g. in `local.conf`:
> `IOT_BRANCH = "release/v1.1.0"`.

## Leshan interop pass (NFR-INTEROP-001)

Full procedure and acceptance matrices are in
[`apps/docs/leshan-interop.md`](apps/docs/leshan-interop.md). Quick path:

```sh
bash log/L9/run-interop-001.sh
```

This:
1. Brings up `corfr/leshan` server on the `lwm2m-interop` podman network.
2. Attaches a `nicolaka/netshoot` tcpdump sidecar to the Leshan netns
   (capability `NET_RAW` + `NET_ADMIN`).
3. Starts our binary in client mode pointed at Leshan.
4. Lets the Register + initial-tick window run for 75 s.
5. Tears down and leaves the capture at `log/L9/nfr-001-coap.pcap`.

The captured pcap shows our `POST /rd?ep=…&lt=86400&lwm2m=1.1&b=U` with a
75-byte link-format payload, and Leshan's `2.01 Created` reply carrying
the `Location-Path: rd/<id>` option pair — wire compliance for REQ-REG-001
and REQ-REG-002.

NFR-INTEROP-002 (Leshan client ↔ our server) is deferred — Docker Hub
does not host a Leshan client demo image, so it would need the Maven JAR
to be built from source. See `apps/docs/leshan-interop.md` §2.

## Layout

```
apps/                LwM2M client + server binary (inc/, src/, test/, config/)
├── cloud/           cloud image, compose file, iot-cloudd, fleet UI
├── docs/            architecture, requirements, design and TDD documents
└── 3rdparty/        vendored tinydtls + nlohmann::json
modules/
├── data-store/      AF_UNIX KV store (ds-server, ds-cli, client library)
├── http-server/     iot-httpd: REST API, auth, device-UI proxy
├── server/          cloud side: LwM2M, VPN, DNAT, relay
├── net/ openvpn/ wan/                  networking daemons
└── sensors/ vehicle/ mqtt/ ddns/ smsctl/ containers/ bcm2837/
iot-ui/              device web UI
esp32/               ESP32-S3 port (core/, web/, hal/, ports/, docs/)
yocto/               meta-iot layer and image build
packaging/           systemd units, env templates, runtime container
docker/              dev build image, Leshan interop harness
log/                 per-phase notes, captures and smoke scripts
DEPLOY.md            deploy walkthrough
```

## Decisions (D1–D6)

These are binding; the docs and code reference them by ID.

| ID | Decision |
|----|----------|
| D1 | Target LwM2M 1.1.1 only — no 1.0 compatibility shim, no 1.2 features. |
| D2 | v1 ships single-server, but all per-server state keyed by Short Server ID from day one. |
| D3 | Hybrid in-memory + async MongoDB mirror for the server registry. |
| D4 | Notify defaults to Non-Confirmable; every 10th notify is promoted to CON. |
| D5 | The custom `/push`/`/set`/`/get`/`/execute` data plane is always compiled in. |
| D6 | Device Object reads `apps/config/deviceObject/0.json` with per-RID fallback to compiled-in constants; live RIDs always bind to Linux readers. |

Full rationale: [`apps/docs/lwm2m-rdd.md`](apps/docs/lwm2m-rdd.md#11-decisions-log).

## Known follow-ups

Open work is tracked in
[GitHub issues](https://github.com/naushada/iot/issues). The main ones:

- A cloud update command lost on the way is not resent (#643); CoAP CON
  messages are to be resent and operations queued until acknowledged (#636).
- Keeping settings safe across ESP32 firmware updates and rollbacks (#653).
- Updates over slow links such as NB-IoT (#647).
- Replacing the VPN with the relay for the device UI, and moving cloud
  configuration and telemetry to a database (#641).

L10 / L11 leftovers (data-store + packaging):

- **FUP-DS-1** — Profile the persistor's fsync cost under load. Move to
  a dedicated ACE_Task worker if it shows up in CoAP latency.
- **FUP-DS-12** — Live CoAPs DTLS rebind on `iot.server.uri` change.
  Today the peer is swapped but the DTLS session isn't re-handshaked.
  Opens only if a CoAPs deployment surfaces.
- **FUP-L11-1** — OCI image size shrink (119 MB → < 100 MB target).
  Routes in [`packaging/README.md`](packaging/README.md) §"Image size".

Older items still open from L9:

- **RegistryMirror activation** — the worker is built but not started by
  `main.cpp` because the Mongo schema PR is pending.
- **Leshan client-side interop** — needs the `leshan-client-demo` JAR
  built from source; no canonical image on Docker Hub. See
  [`apps/docs/leshan-interop.md`](apps/docs/leshan-interop.md) §8.
