# ESP32-S3 support: specifications

Status: **draft for review**, with milestones M1 (Linux core) and M2 (web UI)
built and passing on Linux emulation (see 07). The ESP32 firmware, OTA, cellular,
GPS and CAN are not built yet. Change these until we agree.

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
| [11-routing-nat-services.md](11-routing-nat-services.md) | Routing and Services pages on lwIP and FreeRTOS |
| [12-m3-bringup.md](12-m3-bringup.md) | M3 on the ESP32 DevKit now, the ESP32-S3 later |
| [13-flashing-and-verification.md](13-flashing-and-verification.md) | flashing commands (full, app, www) and where the verification logs are |
| [14-diagnostics.md](14-diagnostics.md) | what production logs and counters must tell, and the debug build |
| [15-design.md](15-design.md) | diagrams: components, web to core, startup and cloud connection |
| [16-https.md](16-https.md) | HTTPS on the ESP32-S3, the certificate, and its memory use |
| [17-mdns.md](17-mdns.md) | reaching the device by name, iot.hostname |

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
- Boards: the ESP32 DevKit (WROOM-32) for M3 bring-up now; an ESP32-S3 is ordered and is the version 1 target. One source tree, one sdkconfig per chip (12).
- Firewall in version 1: a small lwIP-hook filter behind `net.custom.rules`; stateless, default accept.
- Routing and Services pages stay, filled from lwIP (NAPT, port maps, netifs) and FreeRTOS tasks; no nftables.

## Open

| # | Question | Draft assumes |
|---|---|---|
| Q1 | Which module is tested first? | a Quectel LTE Cat-1 module on UART |
| Q2 | VPN switch per device, or one for the whole fleet? | per device |
| Q3 | May viewers and engineers read `admin` keys? | yes |
| Q4 | First-time setup through the device's own access point? | yes |
| Q5 | Telemetry: 5 s minimum interval, offline samples dropped? | yes |
| Q7 | ~~lwIP-hook firewall~~ | decided: in version 1, same key and page as Linux (11) |
| Q8 | Revert a changed rule list if the browser does not come back within 60 s? | yes |
| Q6 | Registration lifetime and server count at large fleet sizes? | not needed for M1 |
