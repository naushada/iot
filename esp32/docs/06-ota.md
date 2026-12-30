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

## Partitions (16 MB, ESP32-S3)

`ports/esp32/partitions_s3.csv`: NVS, OTA data, two 4 MB application slots, a
2 MB UI partition for each, and the settings. The rest is unused. The ESP32
DevKit (4 MB) has one slot and no OTA.

The bootloader rolls back an image that does not confirm itself. Moving a board
from the 4 MB layout takes one USB flash, and its settings move from `0x290000`
to `0xc20000` (13).

Version numbers and how to cut a build: [19-release.md](19-release.md).
