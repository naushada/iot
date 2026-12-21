# 12. M3 bring-up on ESP32 boards

Status: **draft**; M3a is done (see Results). Written when the ESP32-S3 board was ordered and the ESP32
DevKit V1 (WROOM-32) from `esp-p2p-phone` was the only board at hand.

## Boards

| | ESP32 DevKit V1 (now) | ESP32-S3 (ordered) |
|---|---|---|
| role | bring-up of M3 | the version 1 target |
| IDF target | `esp32` | `esp32s3` |
| flash | 4 MB | 16 MB suggested (to confirm for the ordered variant) |
| PSRAM | none | 8 MB suggested (to confirm) |
| CPU | 2 x LX6, 240 MHz | 2 x LX7, 240 MHz |
| USB | UART bridge | native USB and UART |

One source tree builds for both. The chip is a build argument, and each has its
own `sdkconfig.<chip>` and partition table. Nothing in `core/` or `web/` may
depend on the chip.

## What the DevKit cannot prove

- **RAM.** About 300 KB of heap is left once Wi-Fi is up. The core, the HTTP
  server, mbedTLS and Lua have to fit in it. M3 records the free heap. If it does
  not fit on the DevKit, that is a result, not a failure: the S3 with PSRAM is the
  target.
- **OTA (M4).** A 4 MB part cannot hold two firmware slots, the UI and a data
  partition. OTA is validated on the S3 only.
- **Cellular and CAN (M5, M6).** Any pins work on either chip; they are tested on
  the S3.

## Flash layout on the DevKit

| Partition | Size | Holds |
|---|---|---|
| nvs | 24 KB | Wi-Fi credentials, small values |
| factory | 1.5 MB | firmware |
| www | 1 MB | the UI, gzip-compressed (about 0.6 MB; 2.7 MB uncompressed) |
| config | 128 KB | `config.lua`, users |

The web server sends each file from `www` with `Content-Encoding: gzip`. The
Linux emulation keeps serving the plain files.

## Steps

| Step | Done when |
|---|---|
| M3a | `esp32/build.sh esp32` compiles and links the firmware for `esp32` and `esp32s3` in the `espressif/idf:v5.4` container, and prints the image size |
| M3b | on a board: joins Wi-Fi, the UI loads, login works, settings persist across a reset |
| M3c | on a board: bootstraps and registers with the cloud over DTLS; free heap recorded |
| M3d | NAT and a port forward work; a drop rule stops traffic (spec 11) |

M3a needs no board. M3b to M3d need one; they are run by hand on the board and
the results are written here.

## Results

### M3a: builds for both chips (2026-12-21)

`esp32/build.sh esp32 esp32` and `esp32/build.sh esp32 esp32s3` compile and link
in `espressif/idf:v5.4`; the same sources, no chip `#ifdef`s. Every source file
of the core, the web side and the shared LwM2M code compiled for Xtensa; the only
code change needed was `umask`, which does not exist there.

| | ESP32 (DevKit) | ESP32-S3 |
|---|---|---|
| firmware image | 1,410,878 bytes | 1,401,458 bytes |
| in the 1.5 MB `factory` partition | 90 % full | 89 % full |
| static DRAM (`.data` + `.bss`) | 42 KB of 176 KB | (DIRAM 108 KB of 334 KB, incl. code) |
| `www` image | 698,710 bytes of 1,048,576 (31 files) | same |

Things this shows:

- **The firmware is large for a 1.5 MB slot.** About 160 KB is left on the DevKit.
  Wi-Fi, lwIP and mbedTLS are most of it. The 16 MB S3 has room; on a 4 MB board
  the `factory` slot would have to grow by shrinking `www` or `config`.
- **Not measured:** free heap at run time, and whether the DTLS handshake and the
  HTTP server fit in it together. That needs a board (M3b, M3c).
- Wi-Fi comes from `IOT_WIFI_SSID` and `IOT_WIFI_PASSWORD` when building (written
  into the image, so keep it private); with neither, the device starts an access
  point named `iot-<mac>` whose password is made on first boot and printed on the
  serial console.
- The schema is shipped in the `www` partition as `/www/schema.lua`.
- The Linux emulation and the firmware share `ports/posix/` (HTTP server and UDP
  socket on BSD sockets, which lwIP provides). The server now streams files in
  2 KB pieces and serves `name.gz` with `Content-Encoding: gzip`, so the 424 KB
  script never has to fit in RAM.

### M3b to M3d

_(not run: no board yet)_
