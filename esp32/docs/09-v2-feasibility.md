# 09. Version 2 feasibility

A first look from the source layout and includes. Nothing was built or measured.

| Feature | Verdict | Basis and work |
|---|---|---|
| Sensors (I2C) | feasible, small | drivers sit behind an `I2cTransport` interface; write an ESP-IDF one. Board must carry the sensors |
| MQTT mirror | feasible, small | today uses `libmosquitto`, ACE and the data store; rewrite on ESP-IDF's MQTT client |
| SMS control | feasible, medium | parser and session logic are portable (OpenSSL hash to replace). Needs SMS while PPP is up, so CMUX on the chosen module |
| DDNS | feasible, medium, limited use | uses ACE processes and OpenSSL; replace the HTTP and signing parts. Carrier NAT on cellular usually blocks inbound access |
| Containers | not feasible | needs a Linux kernel and `crun`; ESP32-S3 runs neither |
| Remote shell from the cloud | partial | there is no shell on FreeRTOS. A local SSH console in development firmware is in 10 |
| VPN | unknown | needs a trial port; see the plan's OpenVPN notes |

Suggested order for version 2: VPN trial, SMS control, sensors, MQTT.

## OpenVPN notes

No maintained ESP-IDF client was found. Lua-RTOS-ESP32 carries an OpenVPN
component built on mbedTLS; its version, AES-256-GCM support and memory use are
unchecked, and OpenVPN is GPLv2 while this repo is MIT. The cloud uses TCP,
AES-256-GCM and per-device certificates.
