#!/bin/sh
# Smoke test of /dev/<ep>/ through iot-httpd and iot-relayd, once with device
# hosts and once on the console's own origin. From the repo root:
#   podman build -t localhost/iot-cloud:relayd -f apps/cloud/Dockerfile .
#   sh modules/server/relay/test/proxy_smoke.sh localhost/iot-cloud:relayd
set -eu
image=$1
engine=${ENGINE:-podman}
name=relay-proxy-smoke-$$
if [ -z "${UI_DOMAIN+x}" ]; then
  UI_DOMAIN=ui.test ENGINE="$engine" "$0" "$image"
  UI_DOMAIN= ENGINE="$engine" "$0" "$image"
  exit 0
fi
echo "--- device UIs under '${UI_DOMAIN:-the console origin}'"
here=$(cd "$(dirname "$0")" && pwd)

# iot-httpd reads cloud.proxy.ui.* when it starts, and runs as in the cloud.
"$engine" run -d --name "$name" -e UI_DOMAIN="$UI_DOMAIN" \
  --entrypoint sh "$image" -c '
  ds-server --socket=/var/run/iot/data_store.sock \
    --schema-dir=/etc/iot/ds-schemas --persist-dir=/var/lib/iot \
    ds-socket-group=cloud-svc &
  sleep 2
  ds="ds-cli --socket=/var/run/iot/data_store.sock"
  if [ -n "$UI_DOMAIN" ]; then
    $ds set cloud.proxy.ui.domain "$UI_DOMAIN"
  else
    $ds set cloud.proxy.ui.shared.origin true
  fi
  $ds set iot.dev.mode false
  $ds set cloud.dev.mode false
  setpriv --reuid=cloud-svc --regid=cloud-svc --clear-groups \
    iot-relayd ds-socket=/var/run/iot/data_store.sock &
  exec setpriv --reuid=cloud-web --regid=cloud-web --init-groups \
    iot-httpd ds-socket=/var/run/iot/data_store.sock http-port=8080 \
    www-dir=/usr/share/iot/cloud-www' >/dev/null
trap '"$engine" rm -f "$name" >/dev/null' EXIT
sleep 5

client() {
  "$engine" run --rm --network "container:$name" -v "$here:/t:ro" \
    -e UI_DOMAIN="$UI_DOMAIN" \
    docker.io/library/python:3-slim python3 /t/proxy_smoke.py "$@"
}
ds() {
  user=$1
  shift
  "$engine" exec -u "$user" "$name" ds-cli \
    --socket=/var/run/iot/data_store.sock "$@" 2>&1 || true
}

ds cloud-svc set cloud.endpoints '[{"endpoint":"aa"}]' >/dev/null

client ask
token=$(ds cloud-svc get cloud.relay.wanted | grep -o '[0-9a-f]\{64\}' |
  head -1)
[ -n "$token" ] || { echo "FAIL no token stored"; exit 1; }
client relay "$token"
if ds cloud-svc get cloud.relay.wanted | grep -q '"endpoint"'; then
  echo "FAIL the cancelled entry is still waiting"
  exit 1
fi
echo "ok   nothing is left waiting"
