#!/bin/sh
# Runs repro.py against a cloud image: ds-server, iot-httpd, Caddy and a browser
# in one pod.
#
#   podman build -t localhost/iot-cloud:origin -f apps/cloud/Dockerfile .
#   sh modules/http-server/test/device_origin/run.sh localhost/iot-cloud:origin
set -eu
here=$(cd "$(dirname "$0")" && pwd)
image=${1:-localhost/iot-cloud:origin}
browser=mcr.microsoft.com/playwright/python:v1.49.0-noble
caddy=docker.io/library/caddy:2
pod=iot-device-origin
sock=/var/run/iot/data_store.sock

cleanup() {
    podman pod rm -f "$pod" >/dev/null 2>&1 || true
    podman volume rm -f "$pod-run" >/dev/null 2>&1 || true
}
trap cleanup EXIT
cleanup

ds() { podman exec "$pod-ds" ds-cli --socket=$sock "$@"; }

podman pod create --name "$pod" --add-host iot.test:127.0.0.1 >/dev/null
podman run -d --pod "$pod" --name "$pod-ds" -v "$pod-run:/var/run/iot" "$image" \
    ds-server --socket=$sock --schema-dir=/etc/iot/ds-schemas \
    --persist-dir=/var/lib/iot ds-socket-group=cloud-svc >/dev/null
sleep 2
ds set cloud.endpoints \
    '[{"endpoint":"rogue-device","dev_tun_ip":"127.0.0.1","tenant":"acme"}]'
# Read by iot-httpd when it starts. The cloud's cookie name is its own.
ds set http.auth.cookie.name iot-cloud-session
ds set cloud.proxy.ui.domain iot.test
podman run -d --pod "$pod" --name "$pod-httpd" -v "$pod-run:/var/run/iot" \
    "$image" iot-httpd ds-socket=$sock http-port=8000 http-scheme=http >/dev/null
podman run -d --pod "$pod" --name "$pod-caddy" \
    -v "$here/Caddyfile:/etc/caddy/Caddyfile:ro" "$caddy" >/dev/null
sleep 4
status=0
podman run --rm --pod "$pod" -v "$here:/test:ro" \
    "$browser" sh -c \
    'pip install -qqq --root-user-action=ignore playwright==1.49.0 2>/dev/null
     python3 /test/repro.py' || status=$?
if [ "$status" != 0 ]; then
    podman logs "$pod-httpd" 2>&1 | tail -15
fi
exit $status
