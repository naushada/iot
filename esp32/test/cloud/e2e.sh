#!/bin/sh
# M1 end to end: the emulated device against the real cloud servers (tinydtls).
#
#   podman build -f apps/cloud/Dockerfile -t localhost/iot-cloud:m1 .   # once, from the repo root
#   esp32/build.sh linux
#   esp32/test/cloud/e2e.sh
#
# Passes when the device reaches "registered", the DM server lists it in
# cloud.lwm2m.registrations with the version it read from /3/0/3, and a
# registration Update is accepted. All containers are removed afterwards.
set -eu
if command -v podman >/dev/null 2>&1; then CE=podman
elif command -v docker >/dev/null 2>&1; then CE=docker
else echo "need podman or docker" >&2; exit 1; fi

CLOUD=${CLOUD_IMAGE:-localhost/iot-cloud:m1}
NODE=${NODE_IMAGE:-localhost/iot-esp32-linux:dev}
RUN=esp32-e2e-$$
SOCK=/var/run/iot/data_store.sock
SERIAL=a1b2c3d4e5f60718                       # test values only
BS_PSK=000102030405060708090a0b0c0d0e0f
DM_PSK=f0e0d0c0b0a090807060504030201000
LIFETIME=45                                   # Update is then due after 15 s

cleanup() {
    "$CE" rm -f "$RUN-node" "$RUN-dm" "$RUN-bs" "$RUN-ds" >/dev/null 2>&1 || true
    "$CE" volume rm "$RUN" >/dev/null 2>&1 || true
}
trap cleanup EXIT INT TERM

ds() { "$CE" exec --user cloud-svc:cloud-svc "$RUN-ds" ds-cli --socket=$SOCK "$@"; }
fail() {
    echo "FAIL: $1" >&2
    for c in node bs dm ds; do
        echo "----- $c -----" >&2
        "$CE" logs "$RUN-$c" 2>&1 | tail -25 >&2 || true
    done
    exit 1
}
# wait_for <seconds> <what> <command...>
wait_for() {
    n=$1; what=$2; shift 2
    while ! "$@" >/dev/null 2>&1; do
        n=$((n - 1)); [ "$n" -gt 0 ] || fail "$what"
        sleep 1
    done
    echo "ok: $what"
}

"$CE" volume create "$RUN" >/dev/null
"$CE" run -d --name "$RUN-ds" -v "$RUN:/var/run/iot" "$CLOUD" \
    ds-server --socket=$SOCK --schema-dir=/etc/iot/ds-schemas \
    --persist-dir=/var/lib/iot ds-socket-group=cloud-svc >/dev/null
wait_for 20 "data store is up" ds get cloud.dm.uri

ds set cloud.endpoint.credentials \
    "[{\"serial\":\"$SERIAL\",\"bs.psk.key\":\"$BS_PSK\",\"dm.psk.id\":\"rpi$SERIAL@cloud.local\",\"dm.psk.key\":\"$DM_PSK\"}]" >/dev/null
ds set cloud.dm.uri coaps://127.0.0.1:5683 >/dev/null
ds set cloud.dm.lifetime $LIFETIME >/dev/null

for tier in bs:5684 dm:5683; do
    "$CE" run -d --name "$RUN-${tier%:*}" --network "container:$RUN-ds" \
        -v "$RUN:/var/run/iot" --user cloud-svc:cloud-svc "$CLOUD" \
        lwm2m role=server "local=coaps://0.0.0.0:${tier#*:}" \
        ds-socket=$SOCK "lwm2m-instance=${tier%:*}" >/dev/null
done
sleep 2

"$CE" run -d --name "$RUN-node" --network "container:$RUN-ds" -e IOT_BS_PSK=$BS_PSK "$NODE" \
    /build/esp32-node --serial $SERIAL --bs coaps://127.0.0.1:5684 >/dev/null

node_says() { "$CE" logs "$RUN-node" 2>&1 | grep -q "$1"; }
listed()    { ds get cloud.lwm2m.registrations | grep -q "$1"; }

wait_for 30 "device registered over DTLS" node_says "conn.state registered"
wait_for 20 "DM server lists the device" listed "$SERIAL"
wait_for 60 "DM server read the firmware version" listed '0\.1\.0'
# Past the lifetime, the device is only still listed if its Updates got through.
sleep $((LIFETIME + 5))
wait_for 1 "still listed after one lifetime" listed "$SERIAL"
if node_says "conn.state failed"; then fail "the session dropped"; fi
ds get cloud.lwm2m.registrations
echo PASS
