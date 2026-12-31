#!/bin/sh
# Asks GitHub to build the ESP32-S3 firmware from main, by opening an issue with
# the firmware-build label (.github/workflows/esp32-firmware.yml). The download
# link is posted on that issue.
#
#   esp32/scripts/request-build.sh [why this build is wanted]
set -eu
cd "$(dirname "$0")/../.."
command -v gh >/dev/null 2>&1 || { echo "install the gh CLI first" >&2; exit 1; }

gh label create firmware-build --force --color 1d76db \
    --description "Build the ESP32-S3 firmware" >/dev/null
gh issue create --label firmware-build \
    --title "Firmware build request" \
    --body "${*:-Build the ESP32-S3 firmware from main.}"
