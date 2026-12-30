# ESP32-S3 support: specifications

Status on 2026-12-24: the firmware runs on the ESP32 DevKit over Wi-Fi (M1 to
M3, port forward untested). OTA, cellular, GPS and CAN are not built. Change
these specs until we agree.

## Status

| Milestone | State | Left to do |
|---|---|---|
| M1 Linux core | done | |
| M2 Web UI | done | |
| M2b Cloud VPN tab | done | |
| M2c Firewall engine | done | |
| M3a builds for esp32 and esp32s3 | done | |
| M3b DevKit runs the UI | done | |
| M3c bootstrap and registration | done | the first attempt after a boot fails, the retry works |
| M3d drop rules, NAT, port forward | partly | port forward not tested on a board |
| M4 OTA (06) | not started | needs the 16 MB ESP32-S3; 4 MB cannot hold two images |
| M5 cellular, GPS (05) | not started | needs a modem (Q1) |
| M6 CAN, LwM2M Send (05) | not started | needs a CAN transceiver for CAN; Send does not |

| Built beyond the milestones | Verified | Left to do |
|---|---|---|
| Setup access point, LAN page | DevKit | password from the LAN page, and joining after a router mode switch: not tried |
| Setup access point when the built-in network is gone | DevKit (#604) | |
| Host name field | DevKit | |
| Reset to defaults button | build only | try in a browser |
| Factory reset (03) | DevKit | |
| mDNS (17) | DevKit, from macOS and iPhone | Android, Windows, home network (#597) |
| HTTPS (16) | ESP32-S3 (18) | internal RAM low-water mark; intermittent failures on a weak signal (#596) |
| Diagnostics counters (14) | | report them to the cloud; keep them across a reboot |
| SSH and logs to the cloud (10) | not built | |

## Known problems

| Problem | Effect |
|---|---|
| Router mode can run out of memory under heavy traffic (DevKit) | the board restarts |
| Line queue drops the oldest lines when full (#589) | values lost or corrupted, silently |
| `wifi.networks` is not marked secret | any signed-in user can read Wi-Fi passwords |
| Default login `admin` / `admin` is not forced to change | anyone who reaches the UI is admin |
| The UI keeps showing "LIVE" after the device is gone | looks connected when it is not |
| Factory Reset reports "Request sent" on any error | a refused reset looks accepted |
| No CI builds or tests `esp32/` | breakage is found by hand |
| The DevKit app partition has about 4% free | little room for new features |

## Next, in this order

1. Try what is merged but untried (rows above), and the port forward: closes M3.
2. Router-mode memory, then #589: stability.
3. The two login and secret problems, then the two UI messages.
4. CI for `esp32/`.
5. With the ESP32-S3: #596, then M4 OTA.
6. With hardware: M5, M6.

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
| [18-s3-bringup.md](18-s3-bringup.md) | first run on an ESP32-S3: steps, boot log, HTTPS measurements |
| [19-release.md](19-release.md) | version numbers, building and releasing a firmware |
| [20-remote-ui-access.md](20-remote-ui-access.md) | opening the device UI from the cloud: the options and what was verified |
| [21-remote-ui-relay-spec.md](21-remote-ui-relay-spec.md) | the on-demand relay: flow, decisions, phases |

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
