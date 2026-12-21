# Flashing and verification logs

## Flashing a board

The build runs in a container, which cannot reach USB, so flashing is done on
the host with `esptool` (`pip install esptool`, or the OS package).

```
esp32/build.sh esp32 [esp32|esp32s3]     # build; images go to esp32/dist/<chip>/
esp32/flash.sh [chip] [full|app|www|erase]
```

| `what` | Writes | Use it when |
|---|---|---|
| `full` | bootloader, partition table, app, www | the first flash of a board; the partition table changed |
| `app` (default) | `iot_esp32.bin`, the firmware: the core and the web server | any C++ change |
| `www` | `www.bin`: the UI, `schema.lua` and the default files | a UI or schema change |
| `erase` | wipes the whole flash, then does `full` | a clean start; this also deletes saved settings |

Saved settings are in a partition of their own, so `app` and `www` keep them.
A schema change needs `www` as well as `app`: the firmware reads `schema.lua`
from the `www` partition, so a new key does not exist until `www` is written.

Environment: `PORT` (default: the first USB serial port found) and `BAUD`
(default 460800; use `BAUD=115200` if a transfer hangs, which happened once on
the dev Mac).

The same by hand, for the DevKit (offsets are in `dist/esp32/flasher_args.json`):

```
cd esp32/dist/esp32
esptool --chip esp32 --port /dev/cu.usbserial-0001 --baud 460800 write-flash \
  --flash-mode dio --flash-size 4MB --flash-freq 40m \
  0x1000 bootloader.bin 0x8000 partition-table.bin \
  0x10000 iot_esp32.bin 0x190000 www.bin          # full
#  0x10000 iot_esp32.bin                          # app only
#  0x190000 www.bin                               # www only
esptool --chip esp32 --port /dev/cu.usbserial-0001 erase-flash   # wipe
```

For the ESP32-S3 the bootloader goes at `0x0`, not `0x1000`; `flash.sh` reads
the offsets from the build, so it needs no change.

Wi-Fi: `IOT_WIFI_SSID` and `IOT_WIFI_PASSWORD` given to `esp32/build.sh esp32`
are written into the image (bring-up only; keep the image private). Without
them the device starts its own access point `iot-<mac>`, with a password made
on first boot and printed on the serial console.

## Verification logs

Each milestone that runs on a board keeps its evidence in the repository, so a
result can be checked without repeating it.

| Milestone | Where | Contents |
|---|---|---|
| M3c: DTLS bootstrap and registration | [`esp32/test/cloud/evidence/m3c/`](../test/cloud/evidence/m3c/) | tcpdump of both handshakes, the two test keys, `decode.sh`, decoded transcripts, device log, server logs |

To read the M3c capture: `esp32/test/cloud/evidence/m3c/decode.sh` (needs
`tshark`), or open the pcap in Wireshark with the keys in that folder's
README. The keys are fixed test values, never used on a real device.

The device also keeps a rolling log of its own (Logs page, or
`GET /api/v1/log`): configuration changes, each connection step with the free
heap, firewall and router events. It holds no keys.
