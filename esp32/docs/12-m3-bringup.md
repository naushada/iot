# 12. M3 bring-up on ESP32 boards

Status: M3a to M3c are done; M3d is missing only the port forward test (see
Results). Written when the ESP32-S3 board was ordered and the ESP32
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

## Backing up a board

Take a copy before anything that erases it (a factory reset, a new partition
table, a test build). `esptool` restarts the board on each command. Use the
board's own port and `--chip esp32s3` for an S3.

```
esp() { esptool --chip esp32 --port /dev/cu.usbserial-0001 --baud 115200 "$@"; }

# Settings only (the config partition: users, Wi-Fi, LwM2M keys)
esp read-flash 0x290000 0x20000 config-backup.bin
esp verify-flash 0x290000 config-backup.bin

# NVS (the generated access point password)
esp read-flash 0x9000 0x6000 nvs-backup.bin

# Everything, firmware included (4 MB, several minutes)
esp read-flash 0x0 0x400000 flash-backup.bin
```

Restore by writing the file back to the same address:

```
esp write-flash 0x290000 config-backup.bin
```

The addresses are those of `ports/esp32/partitions.csv`. **The files hold
passwords and keys in clear text**: keep them outside the repository and delete
them when done.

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

### M3b: the DevKit runs the UI (2026-12-21, ESP32-D0WD-V3 rev 3.1, 4 MB)

Flashed with `esptool` from the Mac (`bootloader` 0x1000, `partition-table`
0x8000, `iot_esp32` 0x10000, `www` 0x190000) and joined the home Wi-Fi.

| check | result |
|---|---|
| joins Wi-Fi, gets an address | yes, about 2.6 s after reset |
| UI served gzip-compressed | yes (95 KB for the page, `Content-Encoding: gzip`) |
| login, `db/get`, `db/set`, `status` | yes |
| settings survive a reboot (serial, firewall rule) | yes |
| 15 requests for the 424 KB script in a row | all 200, heap steady |
| free heap, idle, UI served | about 155 KB (lowest seen 144 KB) |
| free heap at the start of `app_main` | 247 KB |

Four faults found on the board, all fixed:

1. **Busy wait in the HTTP loop.** The web side passed `-1` as the wake-up
   descriptor. lwIP's `poll()` reports an invalid descriptor at once instead of
   ignoring it, so the loop spun and the task never let the connection through.
   Descriptors below zero are now left out of the set.
2. **Stack overflow in the `web` task** (8 KB). The overflow corrupted memory and
   the `core` task crashed later in an unrelated mutex, which hid the cause. The
   web task now has 16 KB and uses about 8.6 KB; `core` has 16 KB and uses about
   3 KB while idle. Both log their unused stack once a minute (`iot: web stack:`).
3. The `umask` link error above.

4. **Settings could be saved only once.** The flash file system cannot rename
   onto an existing file, so every save after the first failed with
   `cannot store config`, and factory reset did nothing. Found by the Reboot and
   Factory Reset pages. The old file is now removed before the rename, and a
   finished `.tmp` copy is read back if power was lost in between. Checked on the
   board: three saves in a row survive a reboot, and factory reset clears them.

Lesson: a crash far from the cause usually meant the stack, and the line
`stack overflow in task <name> has been detected` in the console gave it away.
Not yet measured: `core` stack during a DTLS handshake (M3c).

### M3c: DTLS bootstrap and registration on the DevKit (2026-12-21)

Cloud: the production server binaries in podman on the dev Mac
(`esp32/test/cloud/board.sh start <mac-lan-ip>`), UDP 5684 (bootstrap) and 5683
(DM) published to the LAN. The board was given its serial, the bootstrap
address and the bootstrap key through its own UI API.

| check | result |
|---|---|
| bootstrap over DTLS-PSK (`TLS_PSK_WITH_AES_128_CCM_8`, mbedTLS) | yes |
| DM account pushed, second DTLS session, registration | yes: `registered`, version `0.2.0` read from `/3/0/3` |
| registration kept past 3 lifetimes (lifetime 300 s, Updates) | yes, `last_seen` advances |
| free heap, idle, no cloud session | about 152 KB |
| free heap with a DM session up | about 118 to 125 KB (lowest 106 KB) |
| cost of one DTLS session | about 30 KB of heap |
| `core` task stack, never used | 12.4 KB of 16 KB, handshake included |

So the DevKit's roughly 300 KB heap is enough for the UI server, the data
store and a DTLS session with about 100 KB to spare. Note it is one session at a
time: the bootstrap session closes before the DM session opens.

Verification evidence ([index in 13](13-flashing-and-verification.md)): `docs/verification/m3c/` has the tcpdump of both
handshakes, the two test keys and a `decode.sh` that decrypts it (the exchange
is readable end to end), the device's Logs page and both servers' logs. The
device log now records each step (bootstrap target, the DM account pushed,
DTLS up, registered) with the free heap at every state change.

Open: the first bootstrap attempt after each boot fails and the retry works
(see the evidence README). Objects `/3/0/0`, `/6` and `/33000` answer 4.04.

### M3d: drop rules, NAT and port forward (2026-12-21, in progress; NAT works)

| check | result |
|---|---|
| drop rule enforced in lwIP | **yes**: a `drop` rule on a TCP source port makes that connection time out; another source port is unaffected; removing the rule restores service |
| NAT switch, access point | the access point comes up and a phone joins and gets an address and gateway from the device's DHCP server |
| NAPT end to end | **yes**: a phone on the access point (got 192.168.4.2, gateway 192.168.4.1) loads `http://1.1.1.1`, a Cloudflare server on the internet, through the board |
| port forward | not yet tested (needs a second host on the access-point side) |

Found on the board:

1. ESP-IDF 5.4 has no Kconfig choice for the IPv4 input hook; use
   `ESP_IDF_LWIP_HOOK_FILENAME`. The hook must free the packet it drops.
2. In station mode only the station's network interface exists. The access
   point's has to be created before NAPT can be enabled on it; without it the
   radio beacons, clients join, and nobody gets an address.
3. Enabling NAPT right after the mode change fails until the interface is up, so
   it is retried every five seconds, and the access point is set up once (setting
   it up again restarts the DHCP server).
4. A client connecting from a Mac that is itself on Wi-Fi cannot be used to test
   NAT from the dev machine: joining the access point cuts the Mac's own network.
   Use a phone.

Settings and screens added in M3d: the access point's name, key and address
(`wifi.ap.*`, applied live, bad addresses refused: 8.8.8.8 "not a private
address" and 192.168.1.50 "overlaps the uplink network" were both refused on the
board), the Saved Networks table wired to `wifi.networks` (priority order, three
attempts per network, the build-time network kept last as a way back; a saved
list is applied without dropping a working connection) and the Routing, NAT tab.

Details of NAPT: [11, NAT in detail](11-routing-nat-services.md).
