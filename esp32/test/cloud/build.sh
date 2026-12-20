#!/bin/sh
# Builds the cloud image that e2e.sh runs against. Takes a while the first time.
set -eu
cd "$(dirname "$0")/../../.."
if command -v podman >/dev/null 2>&1; then CE=podman
elif command -v docker >/dev/null 2>&1; then CE=docker
else echo "need podman or docker" >&2; exit 1; fi
"$CE" build -f apps/cloud/Dockerfile --target builder \
    -t localhost/iot-cloud-builder:m1 .
"$CE" build -f esp32/test/cloud/Dockerfile -t localhost/iot-cloud:m1 esp32/test/cloud
