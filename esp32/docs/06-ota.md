# 06. OTA

The existing path is used: upload in the cloud UI, push by LwM2M Object 5.

## Package

`iot-esp32s3-<version>.tar` (plain tar; the upload accepts `.tar`, not `.bin`):

1. `manifest.json` first: `{"chip":"esp32s3","board":"<name>","version":"1.0.0"}`
2. `firmware.bin`

The web UI assets are inside `firmware.bin`.

## Flow

1. The cloud writes `/5/0/1` with
   `http://<cloud>/firmware/<file>?sha256=<hex>&version=<v>` and executes `/5/0/2`.
2. The device downloads, resuming after a drop.
3. It checks `manifest.json` (chip and board) before writing anything.
4. It writes `firmware.bin` to the unused slot while hashing the whole tar.
5. Only if the hash matches does it select that slot and restart.
6. The new image confirms itself after it registers with the cloud. Otherwise the
   bootloader returns to the old one.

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
- The download is plain HTTP. The hash arrives over DTLS and protects integrity.
  Secure boot and flash encryption are not in version 1.

## Partitions (16 MB)

NVS, OTA data, two 4 MB application slots; the rest is unused for now.
