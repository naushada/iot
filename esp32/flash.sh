#!/bin/sh
# Flashes a board from the host with esptool (the container cannot reach USB).
#
#   esp32/flash.sh [chip] [what]            chip: esp32 (default) | esp32s3
#
#   what:
#     full   bootloader + partition table + app + www   first flash of a board
#     app    the firmware ("core" and web server)       code changes only
#     www    the UI, the schema and the default files   UI or schema changes
#            (on the esp32s3 "app" and "www" both write firmware and UI)
#     erase  wipe the whole flash (also the saved settings), then run "full"
#
# Settings live in their own partition, so "app" and "www" keep them; "full"
# keeps them too unless the partition table changed. Use "erase" to start clean.
#
# PORT   serial port (default: the first /dev/cu.usbserial*, /dev/cu.usbmodem*
#        or /dev/ttyUSB*, /dev/ttyACM*)
# BAUD   default 460800; use 115200 if the transfer hangs
#
# Build first: esp32/build.sh esp32 [chip]
set -eu
CHIP=${1:-esp32}
WHAT=${2:-app}
DIST="$(cd "$(dirname "$0")" && pwd)/dist/$CHIP"
BAUD=${BAUD:-460800}
[ -f "$DIST/flasher_args.json" ] || { echo "build first: esp32/build.sh esp32 $CHIP" >&2; exit 1; }

PORT=${PORT:-$(ls /dev/cu.usbserial* /dev/cu.usbmodem* /dev/ttyUSB* /dev/ttyACM* 2>/dev/null | head -1)}
[ -n "$PORT" ] || { echo "no serial port found; set PORT=" >&2; exit 1; }

# Offsets come from the build, so a changed partition table needs no edit here.
offset_of() {
    python3 - "$DIST/flasher_args.json" "$1" <<'PY'
import json, os, sys
files = json.load(open(sys.argv[1]))["flash_files"]
for offset, path in files.items():
    if os.path.basename(path) == sys.argv[2]:
        print(offset)
        break
else:
    sys.exit("no %s in flasher_args.json" % sys.argv[2])
PY
}
args() {
    python3 - "$DIST/flasher_args.json" <<'PY'
import json, sys
# esptool 5 spells options with dashes; the build file still has underscores.
print(" ".join(a.replace("_", "-") if a.startswith("--") else a
               for a in json.load(open(sys.argv[1]))["write_flash_args"]))
PY
}

pair() { printf '%s %s ' "$(offset_of "$1")" "$DIST/$1"; }
# Two firmware slots (ESP32-S3): USB always writes the first, so it also writes
# the record of which slot boots, and firmware and UI together.
if [ -f "$DIST/ota_data_initial.bin" ]; then
    APP="$(pair ota_data_initial.bin)$(pair iot_esp32.bin)$(pair www_0.bin)"
    WWW=$APP
else
    APP="$(pair iot_esp32.bin)"
    WWW="$(pair www.bin)"
fi
case $WHAT in
    full)
        FILES="$(pair bootloader.bin)$(pair partition-table.bin)$APP"
        [ -f "$DIST/ota_data_initial.bin" ] || FILES="$FILES$(pair www.bin)" ;;
    app)   FILES=$APP ;;
    www)   FILES=$WWW ;;
    erase) esptool --chip "$CHIP" --port "$PORT" --baud "$BAUD" erase-flash
           exec "$0" "$CHIP" full ;;
    *) echo "what: full | app | www | erase" >&2; exit 2 ;;
esac

echo "flashing $WHAT to $CHIP on $PORT at $BAUD baud"
# shellcheck disable=SC2086  # one argument per word
esptool --chip "$CHIP" --port "$PORT" --baud "$BAUD" write-flash $(args) $FILES
