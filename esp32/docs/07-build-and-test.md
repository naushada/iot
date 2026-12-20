# 07. Build and test

## build.sh

```
esp32/build.sh linux     build, run tests, copy binaries to esp32/dist/linux/
esp32/build.sh esp32     build firmware, copy images and OTA tar to esp32/dist/esp32s3/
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
| M2b | Cloud VPN tab | a device with VPN off receives no certificates; turning it on restores them |
| M3 | ESP32 on Wi-Fi | M1 and M2 on a real board; free RAM recorded |
| M4 | OTA | update succeeds; a bad image rolls back; a Pi package is refused |
| M5 | Cellular, GPS | registers over cellular; position shows on the cloud map |
| M6 | CAN, LwM2M Send | OBD-II changes reach the cloud map without waiting for a poll, with no device UI open |
| later | VPN | separate spec |

## What exists today (milestones M1 and M2)

| Command | What it does |
|---|---|
| `esp32/build.sh linux` | build, run unit tests, copy binaries to `esp32/dist/linux/` |
| `esp32/build.sh lint` | clang-format, cpplint, clang-tidy, Doxygen |
| `esp32/build.sh format` | apply clang-format |
| `esp32/test/cloud/e2e.sh` | emulated device against the real cloud servers |

The end-to-end test needs the cloud servers, built once with
`esp32/test/cloud/build.sh`. It commissions the device through the device UI's
HTTP API.

The emulation runs two processes: `esp32-core` starts `esp32-web` and restarts
it if it stops. In a Linux container:

```
esp32-core --schema schema.lua --data <dir> --web ./esp32-web --www <ui build>
```

The first login is `admin` / `admin`, as on the Linux device. The web UI itself
is not built by `build.sh` yet, and it still offers menus this device lacks.

It checks the `lwm2m-bs` and `lwm2m-dm` servers only. `iot-cloudd` is not run,
so the cloud UI's Endpoints page is not covered.
