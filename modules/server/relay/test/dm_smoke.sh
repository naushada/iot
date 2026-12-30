#!/bin/sh
# Smoke test of the relay command in the real DM server, over DTLS. From the
# repo root:
#   podman build -t localhost/iot-cloud:relayd -f apps/cloud/Dockerfile .
#   sh modules/server/relay/test/dm_smoke.sh localhost/iot-cloud:relayd
set -eu
image=$1
engine=${ENGINE:-podman}
name=relay-dm-smoke-$$
board=$name-board
here=$(cd "$(dirname "$0")" && pwd)
key=00112233445566778899aabbccddeeff  # For this test only.

printf '%s\n' 'FROM docker.io/library/python:3-slim' \
  'RUN apt-get update && apt-get install -y --no-install-recommends gnutls-bin' |
  "$engine" build -q -t localhost/relay-test-board -f - "$here" >/dev/null

"$engine" run -d --name "$name" --entrypoint sh "$image" -c '
  ds-server --socket=/var/run/iot/data_store.sock \
    --schema-dir=/etc/iot/ds-schemas --persist-dir=/var/lib/iot \
    ds-socket-group=cloud-svc &
  sleep 2
  exec setpriv --reuid=cloud-svc --regid=cloud-svc --clear-groups \
    lwm2m role=server local=coaps://0.0.0.0:5683 \
    ds-socket=/var/run/iot/data_store.sock lwm2m-instance=dm' >/dev/null
trap '"$engine" rm -f "$board" "$name" >/dev/null 2>&1' EXIT
sleep 4

# The container's clock, which may differ from the host's in a VM.
now() { "$engine" exec "$name" date +%s; }
later=$(($(now) + 600))
set_key() {
  "$engine" exec -u cloud-svc "$name" ds-cli \
    --socket=/var/run/iot/data_store.sock set "$1" "$2" >/dev/null
}
want() {
  set_key cloud.relay.wanted \
    "[{\"endpoint\":\"aa\",\"token\":\"$1\",\"expires\":$later}]"
}
count() { "$engine" logs "$board" 2>&1 | grep -c "^$1" || true; }
# Waits for a line of the board's output.
expect() {
  i=0
  while [ "$(count "$1")" -eq 0 ]; do
    i=$((i + 1))
    if [ "$i" -gt 30 ]; then
      echo "FAIL waiting for: $1"
      "$engine" logs "$board" 2>&1 | tail -5
      "$engine" logs "$name" 2>&1 | grep -v -E 'worker|server.cpp' | tail -15
      exit 1
    fi
    sleep 1
  done
}
# Checks that no further command arrives.
silent() {
  before=$(count execute)
  sleep "$1"
  [ "$(count execute)" -eq "$before" ] || { echo "FAIL $2"; exit 1; }
}

set_key cloud.endpoint.credentials "[{\"serial\":\"aa\",\
\"identity\":\"rpiaa@cloud.local\",\"dm.psk.id\":\"rpiaa@cloud.local\",\
\"dm.psk.key\":\"$key\"}]"
want first
sleep 3

"$engine" run -d --name "$board" --network "container:$name" -v "$here:/t:ro" \
  -w /t localhost/relay-test-board python3 -u dm_smoke.py "$key" >/dev/null
expect registered
expect "execute first 1"
echo "ok   an offline board is told once it registers"
expect "execute first 3"
echo "ok   an unanswered command is sent again"
silent 12 "sent again within 12 s of an answer"
echo "ok   an answer stops the quick retries"
want second
expect "execute second 1"
echo "ok   a new token goes at once"
set_key cloud.relay.wanted '[]'
silent 8 "sent after the entry was removed"
later=1
want old
silent 8 "sent after expiry"
echo "ok   nothing is sent once the entry is gone or expired"
