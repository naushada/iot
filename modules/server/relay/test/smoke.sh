#!/bin/sh
# Smoke test of iot-relayd with a real ds-server. From the repo root:
#   podman build -t localhost/iot-cloud:relayd -f apps/cloud/Dockerfile .
#   sh modules/server/relay/test/smoke.sh localhost/iot-cloud:relayd
set -eu
image=$1
engine=${ENGINE:-podman}
name=relay-smoke-$$
here=$(cd "$(dirname "$0")" && pwd)

"$engine" run -d --name "$name" --entrypoint sh "$image" -c '
  ds-server --socket=/var/run/iot/data_store.sock \
    --schema-dir=/etc/iot/ds-schemas --persist-dir=/var/lib/iot \
    ds-socket-group=cloud-svc &
  sleep 2
  exec setpriv --reuid=cloud-svc --regid=cloud-svc --clear-groups \
    iot-relayd ds-socket=/var/run/iot/data_store.sock' >/dev/null
trap '"$engine" logs "$name" 2>&1 | grep -i relayd || true
      "$engine" rm -f "$name" >/dev/null' EXIT
sleep 4

client() {
  "$engine" run --rm --network "container:$name" -v "$here:/t:ro" \
    docker.io/library/python:3-slim python3 -I /t/smoke.py "$@"
}
ds() {
  user=$1
  shift
  "$engine" exec -u "$user" "$name" ds-cli \
    --socket=/var/run/iot/data_store.sock "$@" 2>&1 || true
}

# Either commissioning flag, both on by default, bypasses the ACLs under test.
ds cloud-svc set iot.dev.mode false >/dev/null
ds cloud-svc set cloud.dev.mode false >/dev/null

client ask
stored=$(ds cloud-svc get cloud.relay.wanted)
token=$(printf '%s' "$stored" | grep -o '[0-9a-f]\{64\}' | head -1)
[ -n "$token" ] || { echo "FAIL no token stored: $stored"; exit 1; }
if ds root get cloud.relay.wanted | grep -q "$token"; then
  echo "FAIL root can read the token"; exit 1
fi
echo "ok   the token is stored, and only cloud-svc can read it"
client relay "$token"
ds root get services.cloud.iot.relayd.state
