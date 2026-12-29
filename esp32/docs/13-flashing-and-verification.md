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

### Partitions: what each one is and how to program it

The 4 MB DevKit layout (`ports/esp32/partitions.csv`) has five partitions. Two
more regions hold the bootloader and the partition table themselves, so there
are seven in all. Offsets are for the ESP32; the S3 puts the bootloader at `0x0`.

| # | Region | Offset | Size | Holds | Programmed by | Command |
|---|---|---|---|---|---|---|
| 1 | bootloader | `0x1000` | | second-stage boot loader | `full` | `esp32/flash.sh esp32 full` |
| 2 | partition table | `0x8000` | `0x1000` | this table | `full` | `esp32/flash.sh esp32 full` |
| 3 | `nvs` | `0x9000` | `0x6000` | Wi-Fi calibration, the AP password | the firmware, at run time | not flashed; `erase` wipes it |
| 4 | `phy_init` | `0xf000` | `0x1000` | radio calibration | the firmware, at run time | not flashed; `erase` wipes it |
| 5 | `factory` (app) | `0x10000` | `0x180000` | `iot_esp32.bin`: core, web server, DTLS | `app` | `esp32/flash.sh esp32 app` |
| 6 | `www` | `0x190000` | `0x100000` | the UI, `schema.lua`, default files | `www` | `esp32/flash.sh esp32 www` |
| 7 | `config` | `0x290000` | `0x20000` | saved settings (networks, users, firewall) | the firmware, at run time | not flashed; clear it with the command below |

Only rows 1, 2, 5 and 6 come from a build; the others are written by the board
while it runs, which is why `app` and `www` keep your settings.

By hand, one partition at a time (run in `esp32/dist/esp32`):

| Goal | Command |
|---|---|
| firmware only | `esptool --chip esp32 --port $PORT write-flash 0x10000 iot_esp32.bin` |
| UI and schema only | `esptool --chip esp32 --port $PORT write-flash 0x190000 www.bin` |
| bootloader | `esptool --chip esp32 --port $PORT write-flash 0x1000 bootloader.bin` |
| partition table | `esptool --chip esp32 --port $PORT write-flash 0x8000 partition-table.bin` |
| clear saved settings only | `esptool --chip esp32 --port $PORT erase-region 0x290000 0x20000` |
| wipe everything | `esptool --chip esp32 --port $PORT erase-flash` |

A changed partition table moves things: flash with `full` afterwards, not `app`.

Wi-Fi: `IOT_WIFI_SSID` and `IOT_WIFI_PASSWORD` given to `esp32/build.sh esp32`
are written into the image (bring-up only; keep the image private). Without
them the device starts its own access point `iot-<mac>`, with a password made
on first boot and printed on the serial console.

## Verification logs

Each milestone that runs on a board keeps its evidence in the repository, so a
result can be checked without repeating it.

| Milestone | Where | Contents |
|---|---|---|
| M3c: DTLS bootstrap and registration | [`esp32/docs/verification/m3c/`](verification/m3c/) | tcpdump of both handshakes, the two test keys, `decode.sh`, decoded transcripts, device log, server logs |

To read the M3c capture: `esp32/docs/verification/m3c/decode.sh` (needs
`tshark`), or open the pcap in Wireshark with the keys in that folder's
README. The keys are fixed test values, never used on a real device.

The device also keeps a rolling log of its own (Logs page, or
`GET /api/v1/log`): configuration changes, each connection step with the free
heap, firewall and router events. It holds no keys.

## Moving an ESP32-S3 to the 16 MB layout

Once, for a board flashed before #617. This keeps the settings; NVS does not
move.

```
esptool --port <port> read-flash 0x290000 0x20000 settings.bin
esp32/flash.sh esp32s3 full
esptool --port <port> write-flash 0xc20000 settings.bin
```

`settings.bin` holds Wi-Fi passwords and users: delete it afterwards.
