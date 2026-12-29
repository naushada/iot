#!/bin/sh
# Prints the firmware version, release-platform.core.ui.build (docs/06-ota.md).
# Each call counts as one build: the last part goes up by one.
set -eu
cd "$(dirname "$0")/../.."
# Commits that changed any of the given folders.
count() {
    git rev-list --count HEAD -- "$@"
}
if [ "$(git rev-parse --is-shallow-repository)" = true ]; then
    echo "version.sh: shallow clone, the commit counts would be wrong" >&2
    exit 1
fi
platform=$(count esp32/ports/esp32)
core=$(count esp32/core esp32/web esp32/hal esp32/ports/posix apps/src apps/inc)
ui=$(count iot-ui esp32/config)
counter=esp32/.build-number  # Local to this machine; not in git.
build=$(($(cat "$counter" 2>/dev/null || echo 0) + 1))
echo "$build" > "$counter"
echo "$(cat esp32/VERSION)-$platform.$core.$ui.$build"
