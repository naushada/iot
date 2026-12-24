# 05. Hardware and HAL

## HAL

| Interface | Linux emulation | ESP32-S3 |
|---|---|---|
| clock (`std::chrono`) | system | ESP timer, SNTP |
| datagram socket | POSIX | lwIP |
| storage | files | NVS |
| Wi-Fi | fake | `esp_wifi` |
| modem UART | pseudo-terminal or fake | UART |
| CAN | SocketCAN `vcan`, or fake | TWAI |
| firmware slots | files | `esp_ota` |
| line channel | pipes | queues |

A container may not offer `vcan`; the fake is the default in tests.

## Cellular Abstraction Layer (CAL)

The core talks only to the CAL. A vendor's module is added as a profile, without
changing the core.

```
core ──> CAL interface ──> 3GPP base (standard AT, PPP) ──> modem UART (HAL)
                               ^
                        vendor profile (Quectel, Semtech, ...)
```

| CAL operation | Base (standard) | Profile may override |
|---|---|---|
| power on, off, reset | none | pins and timing |
| identity (model, IMEI, ICCID) | yes | reply formats |
| SIM state and slot | state only | slot selection |
| registration, operator, signal | yes | extra detail |
| data up and down (PPP, APN) | yes, ESP-IDF `esp_modem` | dial quirks |
| GNSS start, fix | none | commands and format |
| SMS (version 2) | yes | quirks |

- A profile declares what it supports; a missing feature reports `error` in
  `state`, with the reason.
- The CAL sends AT commands one at a time and waits for each answer.
- The profile is a build setting in version 1.
- `cell.*` and `gps.*` keys are the same for every vendor.
- Tests run the CAL against a scripted fake modem.
- To check on each module: PPP over UART, sharing the UART between AT and data
  (CMUX), and reading GPS fixes while data is up.
- First test module (Q1): Quectel LTE Cat-1. The SIM tried on the WP7702 found
  no LTE-M or NB-IoT service.

## Network choice

Wi-Fi first, cellular as fallback. The active address goes to
`net.iface.active.ip`.

## Reaching the device UI

The UI is reached with a browser over HTTP, or HTTPS on the ESP32-S3 (16). SSH is in development firmware only (10).

- On the same Wi-Fi: `http://<device-ip>/`, or `http://iot-<serial>.local/` (mDNS, 17).
- First setup: an image with no Wi-Fi name built in starts its own access point
  `iot-<mac>`, with a password unique to the device printed on the serial
  console; a `wifi.ap.psk` set on the LAN page replaces it. A factory reset
  erases everything the device saved, so a new one is generated. The UI is at `http://192.168.4.1/`. It joins the saved networks next
  to the access point, which stays up.
- An image with a built-in network starts the same access point after 60 s
  without any network (router mode off), so another one can be saved on the WAN
  page. It stops once the device is connected and no client is on it.
- Saved networks are tried before the built-in one. A factory reset erases them,
  which leaves the built-in one.
- Over cellular the UI is not reachable until VPN is built.

## CAN

- TWAI controller with an external 3.3 V transceiver (for example SN65HVD230).
- Classic CAN, 500 kbit/s by default (`vehicle.can.bitrate`).
- OBD-II requests on `0x7DF`, replies `0x7E8` to `0x7EF`.
- As today: trouble codes from single frames only.
