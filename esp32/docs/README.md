# ESP32-S3 support: specifications

Status: **draft for review**. No code exists yet. Change these until we agree.

| Spec | Covers |
|---|---|
| [01-scope-and-architecture.md](01-scope-and-architecture.md) | version 1 scope, folders, processes, code reuse |
| [02-line-protocol.md](02-line-protocol.md) | web server to core, and the HTTP API mapping |
| [03-config.md](03-config.md) | Lua config, per-entry state, storage |
| [04-cloud-contract.md](04-cloud-contract.md) | what the unchanged cloud expects from a device |
| [05-hardware.md](05-hardware.md) | HAL, cellular, GPS, CAN |
| [06-ota.md](06-ota.md) | firmware update through LwM2M Object 5 |
| [07-build-and-test.md](07-build-and-test.md) | `build.sh`, emulation, acceptance |
| [08-cloud-vpn-feature.md](08-cloud-vpn-feature.md) | new cloud UI tab to enable VPN per device |
| [09-v2-feasibility.md](09-v2-feasibility.md) | what could come in version 2 |
| [10-logs-and-debug.md](10-logs-and-debug.md) | SSH in development firmware, logs to the cloud |

## Decided

- Lua: a `config` container, mirrored under a `state` container.
- Cloud UI: a new tab to enable VPN, disabled by default.
- DTLS: mbedTLS as provided by ESP-IDF, not tinydtls.
- Cellular sits behind a Cellular Abstraction Layer (CAL); any vendor.
- Line protocol: versioned and REST-like.
- Sensors, SMS control, containers, MQTT, DDNS, remote shell: feasibility now,
  version 2 later.
- Roles: admin, engineer, viewer; each key has an `access` label.
- Telemetry: LwM2M Send from the core; the device UI only while a browser is open.
- Logs: own endpoint into Elasticsearch; default address in Lua, on/off and
  override from the cloud.
- SSH: development firmware only.

## Open

| # | Question | Draft assumes |
|---|---|---|
| Q1 | Which module is tested first? | a Quectel LTE Cat-1 module on UART |
| Q2 | VPN switch per device, or one for the whole fleet? | per device |
| Q3 | May viewers and engineers read `admin` keys? | yes |
| Q4 | First-time setup through the device's own access point? | yes |
| Q5 | Telemetry: 5 s minimum interval, offline samples dropped? | yes |
| Q6 | Registration lifetime and server count at large fleet sizes? | not needed for M1 |
