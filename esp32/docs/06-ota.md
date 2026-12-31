# 06. OTA

The existing path is used: upload in the cloud UI, push by LwM2M Object 5.

## Package

`iot-esp32s3-<version>.tar` (plain tar; the upload accepts `.tar`, not `.bin`):

1. `manifest.json` first: `{"chip":"esp32s3","board":"<name>","version":"1.0.0"}`
2. `firmware.bin`
3. `www.bin`, the web UI and the schema, written to the slot's own partition.

`esp32/build.sh esp32 esp32s3` writes the package to `dist/esp32s3/`. The
board is `esp32s3-n16r8`. `core/ota/update_package.h` reads it: the manifest
must come first, so that nothing is written for another board, and the new slot
is selected only after the whole package has checked out.

### `manifest.json`

A JSON object. The package script (`esp32/scripts/package.py`) writes it:

```json
{"chip": "esp32s3", "board": "esp32s3-n16r8", "version": "0.2-33.330.147.15"}
```

| Field | Type | Meaning | The device refuses it when |
|---|---|---|---|
| `chip` | string | Chip the firmware is built for | it is not its own chip |
| `board` | string | Board, including flash and PSRAM size | it is not its own board |
| `version` | string | Version built into `firmware.bin` (`scripts/version.sh`) | it is missing or empty |

All three are required. Other fields are ignored. The file is at most 1024
bytes. It carries no checksum: the SHA-256 covers the whole package and comes
with the request (`?sha256=` from the cloud).

### The tar

- ustar format, without extended headers.
- Regular files only, none of them empty.
- `manifest.json` first, then `firmware.bin` and `www.bin`, each exactly once.
  Any other file, a missing one or a cut-off package is refused.

| Refusal | Reason given in `/5/0/26` |
|---|---|
| not such a tar, bad or missing manifest, file missing or unexpected | not a complete update package |
| `chip` or `board` differs | package is for another board |
| an image is larger than its partition | image does not fit this board |

## Flow

1. The cloud writes `/5/0/1` with
   `http://<cloud>/firmware/<file>?sha256=<hex>&version=<v>` and executes `/5/0/2`.
2. The device downloads, resuming after a drop.
3. It checks `manifest.json` (chip and board) before writing anything.
4. It writes `firmware.bin` and `www.bin` to the unused slot and its UI
   partition while hashing the whole tar.
5. Only if the hash matches does it select that slot and restart.
6. The new image confirms itself after it registers with the cloud. Otherwise the
   bootloader returns to the old one.

The cloud sends the two requests one at a time and resends each until the
device answers: after 2, 4, 8 and 16 s, then again when the device next sends a
registration update. Until then the job shows as **queued**. The device answers
a repeated request without carrying it out again. A job ends as a success only
when the reported version changes.

| Outcome | `/5/0/5` |
|---|---|
| success | 1 |
| rolled back | 2 |
| hash mismatch | 5 |
| bad URL or download failed | 8 |
| wrong chip, board or package | 9 |

`/5/0/26` carries the reason in words.

## Rules

- `/3/0/3` must report a plain version. The cloud does not push a version that is
  equal to or older than the installed one.
- The cloud does not check the hardware type, so the device must.
- The hash arrives over DTLS and protects integrity, so the download may be
  plain HTTP. A cloud behind a TLS proxy serves it over HTTPS
  (`cloud.firmware.base.url`).
  Secure boot and flash encryption are not in version 1.

## Upload over the local network

The same package can be uploaded from the device's Software page.

- Admin only, over HTTPS only, and refused while the password is the default.
- The page sends the package to `/api/v1/update` in 32 KB pieces. The web task
  passes them to the core over the line protocol (`POST /v1/update`), and the
  core checks the user and writes the flash, so any front end gets the same
  rules.
- Progress comes from the core (`GET /v1/update`, "progress"): source, stage,
  package size, bytes received and bytes written to flash. The page draws it
  for any source.
- The core saves when an update was installed (`update.last.time`), if the
  clock has been set from the network.
- One update at a time. Each upload has an ID; while one is under way every
  other sender, from any source, gets "another update is in progress". After
  60 s without a piece it can be replaced. LwM2M reports the refusal in its
  Update Result.
- LwM2M (step 4, `core/ota/cloud_update.h`): the download feeds the same
  service, so the same progress applies. It accepts http and https, follows
  redirects and resumes with a Range request.
- The cloud observes `/5/0/27` ("received/total" in bytes). The board notifies
  at most every 2 s while it changes.
- The board restarts 3 s after a pushed package is installed. It keeps the new
  image only once it has registered.
- A new image that serves nothing within 10 minutes is rolled back.
- Packages are not signed in version 1: whoever may upload may install anything.
- The image is confirmed once the device has joined a network and served the
  web UI. A cloud-pushed image still has to register.

## Measured: a pushed update on a weak link

One run on an ESP32-S3 (N16R8), 2026-12-30, from `0.2-33.328.146.12.1` to
`0.2-33.330.147.14`, downloading over HTTPS from a cloud behind Caddy. Times
are UTC, from the cloud's logs.

| Measure | Value |
|---|---|
| Package | 3,819,520 bytes |
| Command sent to accepted | about 1 s (Write and Execute both answered first time) |
| Command sent to new version reported | about 14.6 minutes (13:57:27 to 14:12:04, sampled every 20 s) |
| Average rate over that time | about 4.4 KB/s (35 kbit/s) |
| Ping from a computer on the same network, at the start | average 51 ms, 10% loss |
| Signal at the access point | not read during this run; -86 dBm about 2 hours earlier, before the board was moved |
| Result | installed, registered, kept |

The average includes the time lost to dropped connections, restart and
registration, so it is not the speed of the link.

The proxy logged three connections it had to give up on (`i/o timeout`: the
board stopped receiving). Each next request asked with `Range` to continue,
but the server at that time ignored it and answered `200` with the whole file,
so **each attempt started again from byte 0**. The package arrived in the
attempt that was not cut.

| Given up at | That request had asked to start at byte |
|---|---|
| 14:00:48 | 0 |
| 14:04:56 | 1,822,617 (48%) |
| 14:06:43 | 2,098,065 (55%) |

The board's earlier firmware did not report progress, so the cloud page showed
a fixed 30% throughout.

### What a download survives

| Interruption | What happens |
|---|---|
| The connection drops | resumes from the last byte received, if the server answers `Range` with `206` (the cloud does); otherwise starts again |
| The LwM2M session drops | the download carries on; it has its own connection |
| The board restarts or loses power | starts from the beginning |
| 8 attempts in a row bring nothing | the update fails; a new push starts from the beginning |

The position and the running hash are kept only in memory.

Not measured: rollback, a restart during a download, and links slower than this.

## Partitions (16 MB, ESP32-S3)

`ports/esp32/partitions_s3.csv`: NVS, OTA data, two 4 MB application slots, a
2 MB UI partition for each, and the settings. The rest is unused. The ESP32
DevKit (4 MB) has one slot and no OTA.

The bootloader rolls back an image that does not confirm itself. Moving a board
from the 4 MB layout takes one USB flash, and its settings move from `0x290000`
to `0xc20000` (13).

Version numbers and how to cut a build: [19-release.md](19-release.md).

The System page shows these under "Flash partitions": a donut of how the flash is divided and, per
partition, its size and how much is occupied (`GET /api/v1/storage`, any signed-in
user). Firmware slots report the image's length, the file systems their used
bytes and NVS its used entries. The spare web partition is measured once at
start, and shows as unknown after an update has written it.
