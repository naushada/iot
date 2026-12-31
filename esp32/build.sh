#!/bin/sh
# esp32/build.sh linux   build and test in a container, copy binaries and the UI (www/) to dist/linux/
# esp32/build.sh lint    clang-format, cpplint, clang-tidy and Doxygen
# esp32/build.sh format  apply clang-format to the sources in place
# esp32/build.sh esp32 [chip]   firmware for esp32 (DevKit, default) or esp32s3,
#                               into dist/<chip>/ (docs/12-m3-bringup.md)
# Podman if present, else Docker; CONTAINER_ENGINE=docker|podman picks one.
# Nothing is compiled on the host.
set -eu
cd "$(dirname "$0")/.."
case "${1:-}" in
    linux|lint|format) ;;
    esp32) ;;
    *) echo "usage: esp32/build.sh linux|lint|format|esp32" >&2; exit 2 ;;
esac
if [ -n "${CONTAINER_ENGINE:-}" ]; then CE=$CONTAINER_ENGINE
elif command -v podman >/dev/null 2>&1; then CE=podman
elif command -v docker >/dev/null 2>&1; then CE=docker
else echo "need podman or docker" >&2; exit 1; fi

if [ "$1" = format ]; then
    "$CE" build -f esp32/Dockerfile.linux --target tools -t localhost/iot-esp32-tools:dev .
    "$CE" run --rm -v "$PWD/esp32:/w" -w /w localhost/iot-esp32-tools:dev \
        sh -c 'clang-format -i $(find core hal ports web test -name "*.h" -o -name "*.cc")'
    exit
fi

if [ "$1" = lint ]; then
    "$CE" build -f esp32/Dockerfile.linux --target lint .
    exit
fi

if [ "$1" = esp32 ]; then
    CHIP=${2:-esp32}
    case "$CHIP" in esp32|esp32s3) ;; *) echo "chip: esp32 or esp32s3" >&2; exit 2 ;; esac
    VERSION=$(sh esp32/scripts/version.sh)
    echo "Version $VERSION"
    # Optional bring-up Wi-Fi, kept out of the repo: IOT_WIFI_SSID, IOT_WIFI_PASSWORD.
    "$CE" build -f esp32/Dockerfile.idf --target firmware -t "localhost/iot-esp32-fw-$CHIP:dev" \
        --build-arg CHIP="$CHIP" \
        --build-arg IOT_BUILD_ID="$VERSION" \
        --build-arg IOT_WIFI_SSID="${IOT_WIFI_SSID:-}" \
        --build-arg IOT_WIFI_PASSWORD="${IOT_WIFI_PASSWORD:-}" .
    OUT="esp32/dist/$CHIP"
    rm -rf "$OUT"
    mkdir -p "$OUT"
    FW=$("$CE" create "localhost/iot-esp32-fw-$CHIP:dev")
    trap '"$CE" rm -f "$FW" >/dev/null' EXIT
    B=/src/esp32/ports/esp32/build
    # The ESP32-S3 has two UI partitions and records which slot boots.
    if [ "$CHIP" = esp32s3 ]; then
        WWW="www_0.bin ota_data_initial.bin"
    else
        WWW=www.bin
    fi
    for f in iot_esp32.bin $WWW bootloader/bootloader.bin partition_table/partition-table.bin flasher_args.json; do
        "$CE" cp "$FW:$B/$f" "$OUT/$(basename "$f")"
    done
    # The update package (docs/06-ota.md), for the chip that has two slots.
    if [ "$CHIP" = esp32s3 ]; then
        python3 esp32/scripts/package.py "$OUT" "$VERSION"
    fi
    echo "Firmware for $CHIP is in $OUT/ (flash with esptool using flasher_args.json)"
    exit
fi

IMAGE=localhost/iot-esp32-linux:dev
"$CE" build -f esp32/Dockerfile.linux --target build -t "$IMAGE" .
mkdir -p esp32/dist/linux
CID=$("$CE" create "$IMAGE")
trap '"$CE" rm -f "$CID" >/dev/null' EXIT
for program in esp32-core esp32-web; do
    "$CE" cp "$CID:/build/$program" "esp32/dist/linux/$program"
done
cp esp32/config/schema.lua esp32/dist/linux/schema.lua
"$CE" cp "$CID:/build/core_test" esp32/dist/linux/core_test
UID_=$("$CE" create "$("$CE" build -q -f esp32/Dockerfile.linux --target ui .)")
rm -rf esp32/dist/linux/www
"$CE" cp "$UID_:/ui/dist/iot-ui-esp32" esp32/dist/linux/www
"$CE" rm -f "$UID_" >/dev/null
echo "Linux binaries (run them in a Linux container) are in esp32/dist/linux/"
