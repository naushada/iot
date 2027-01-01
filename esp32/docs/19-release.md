# 19. Versions and releases

## Version number

`release-platform.core.ui.build`, for example `0.2-14.52.31.108`.

| Part | Counts | Comes from |
|---|---|---|
| release | decided by hand | `esp32/VERSION` |
| platform | commits to `esp32/ports/esp32` (drivers, partitions, SDK settings) | git |
| core | commits to `esp32/core`, `esp32/web`, `esp32/hal`, `esp32/ports/posix`, `apps/src`, `apps/inc` | git |
| ui | commits to `iot-ui`, `esp32/config` (pages, settings schema) | git |
| build | firmware builds on this machine | `esp32/.build-number` |

Reading it: compare two versions part by part. `0.2-14.52.31.108` to
`0.2-14.53.31.110` means the core changed, the platform and the UI did not.

- Core, web server and platform code are linked into one binary, and the UI is
  a second image. A package installs both, so the parts say which source
  changed, not what was flashed.
- The git parts count commits. Uncommitted changes move only the build number.
- A commit that touches several areas moves several parts.
- The build number is local: two machines count separately. Build releases on
  one machine.
- At most 31 characters, the limit of the ESP32 image header.

## Where it appears

- the device UI: the footer and the Firmware page (running and other slot)
- the package name, `iot-esp32s3-<version>.tar`, and its `manifest.json`
- the firmware version the device reports over LwM2M

The Linux emulation is not numbered this way.

## Making a build

1. To start a new release, edit `esp32/VERSION` and commit it.
2. Commit everything that belongs in the build, so the git parts describe it.
3. `esp32/build.sh esp32 esp32s3` (or `esp32` for the DevKit). It prints the
   version and needs a full clone: in a shallow one the counts would be wrong,
   so the build stops.
4. Test: `esp32/build.sh lint` and `esp32/build.sh linux`.
5. Install, either over USB (`esp32/flash.sh esp32s3 app`) or, on the S3, by
   uploading `esp32/dist/esp32s3/iot-esp32s3-<version>.tar` on the Firmware
   page ([06](06-ota.md)).

USB flashing starts the board from slot `ota_0`; an upload switches to the
other slot.

## Release builds on GitHub

`.github/workflows/esp32-firmware.yml` builds the ESP32-S3 package on every `v*`
tag and attaches it, with its `.sha256`, to the release. It can also be started
by hand. No Wi-Fi network is built in. Its build numbers start at 1001, so they
are told apart from local ones.

To ask for a build through an issue, run `esp32/scripts/request-build.sh` (it
needs the `gh` CLI, logged in), or add the `firmware-build` label to any issue.
It builds `main`, posts the download link on the issue and closes it.

## After a release

Replace `test/released_schema.lua` with the released `config/schema.lua`,
keeping the comment at the top, and empty the retired keys in
`test/config_test.cc`. The test then guards the settings saved by that release
([03](03-config.md)).
