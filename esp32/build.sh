#!/bin/sh
# esp32/build.sh linux   build and test in a container, copy binaries and the UI (www/) to dist/linux/
# esp32/build.sh lint    clang-format, cpplint, clang-tidy and Doxygen
# esp32/build.sh format  apply clang-format to the sources in place
# esp32/build.sh esp32   not available until milestone M3
# Podman if present, else Docker. Nothing is compiled on the host.
set -eu
cd "$(dirname "$0")/.."
case "${1:-}" in
    linux|lint|format) ;;
    esp32) echo "the ESP32-S3 port is milestone M3; only 'linux' builds today" >&2; exit 1 ;;
    *) echo "usage: esp32/build.sh linux|lint|format|esp32" >&2; exit 2 ;;
esac
if command -v podman >/dev/null 2>&1; then CE=podman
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
