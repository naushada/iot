#!/bin/sh
# M1 end to end: the emulated device against the real cloud servers (tinydtls).
#
#   esp32/test/cloud/build.sh    # once; builds the cloud servers
#   esp32/build.sh linux
#   esp32/test/cloud/e2e.sh
#
# A second board with its own key that bootstraps under the first one's serial
# must be refused.
#
# Passes when a login to the device UI's API can commission the device, the UI
# then reports "registered", the DM server lists it in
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
# A second commissioned board, which will claim to be the first.
OTHER=ffeeddccbbaa99887766
OTHER_PSK=11112222333344445555666677778888
LIFETIME=45                                   # Update is then due after 15 s

cleanup() {
    "$CE" rm -f "$RUN-imp" "$RUN-node" "$RUN-dm" "$RUN-bs" "$RUN-ds" >/dev/null 2>&1 || true
    "$CE" volume rm "$RUN" >/dev/null 2>&1 || true
}
trap cleanup EXIT INT TERM

ds() { "$CE" exec --user cloud-svc:cloud-svc "$RUN-ds" ds-cli --socket=$SOCK "$@"; }
fail() {
    echo "FAIL: $1" >&2
    for c in imp node bs dm ds; do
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
    "[{\"serial\":\"$SERIAL\",\"bs.psk.key\":\"$BS_PSK\",\"dm.psk.id\":\"rpi$SERIAL@cloud.local\",\"dm.psk.key\":\"$DM_PSK\",\"vpn.ca.cert\":\"CA\",\"vpn.client.cert\":\"CERT\",\"vpn.client.key\":\"KEY\"},{\"serial\":\"$OTHER\",\"bs.psk.key\":\"$OTHER_PSK\",\"dm.psk.id\":\"rpi$OTHER@cloud.local\",\"dm.psk.key\":\"$DM_PSK\"}]" >/dev/null
ds set cloud.dm.uri coaps://127.0.0.1:5683 >/dev/null
ds set cloud.dm.lifetime $LIFETIME >/dev/null

for tier in bs:5684 dm:5683; do
    "$CE" run -d --name "$RUN-${tier%:*}" --network "container:$RUN-ds" \
        -v "$RUN:/var/run/iot" --user cloud-svc:cloud-svc "$CLOUD" \
        lwm2m role=server "local=coaps://0.0.0.0:${tier#*:}" \
        ds-socket=$SOCK "lwm2m-instance=${tier%:*}" >/dev/null
done
sleep 2

WWW=${WWW_DIR:-"$(cd "$(dirname "$0")/../.." && pwd)/dist/linux/www"}
[ -f "$WWW/index.html" ] || { echo "build the UI first: esp32/build.sh linux" >&2; exit 1; }
"$CE" run -d --name "$RUN-node" --network "container:$RUN-ds" -v "$WWW:/www:ro" "$NODE" \
    /build/esp32-core --schema /src/esp32/config/schema.lua --data /tmp \
    --web /build/esp32-web --www /www --port 8088 >/dev/null

# Everything below goes through the device UI's HTTP API, as a browser would.
api() { "$CE" exec "$RUN-node" curl -sf -b /tmp/cookies -c /tmp/cookies "$@"; }
post() { api -H 'Content-Type: application/json' -d "$2" "http://127.0.0.1:8088$1"; }
state_is() { api http://127.0.0.1:8088/api/v1/status | grep -q "\"conn_state\":\"$1\""; }
listed() { ds get cloud.lwm2m.registrations | grep -q "$1"; }

wait_for 20 "log in to the device" post /api/v1/auth/login '{"id":"admin","password":"admin"}'
# The UI is the esp32 build: served at /, with the Engineer role and no VPN menu.
page() { "$CE" exec "$RUN-node" curl -sf "http://127.0.0.1:8088$1"; }
bundle_has() { page "/$("$CE" exec "$RUN-node" sh -c 'cd /www && ls main.*.js')" | grep -q "$1"; }
wait_for 5 "device serves the UI" page /
wait_for 5 "UI bundle is the esp32 build" bundle_has "hiddenMenus:\\[\"vpn\""
wait_for 5 "device is idle before commissioning" state_is idle
post /api/v1/db/set "{\"pairs\":[{\"key\":\"iot.serial\",\"value\":\"$SERIAL\"},{\"key\":\"iot.bs.uri\",\"value\":\"coaps://127.0.0.1:5684\"},{\"key\":\"iot.bs.psk.key\",\"value\":\"$BS_PSK\"}]}" >/dev/null ||
    fail "the settings were refused"
echo "ok: serial, bootstrap URI and PSK set"

# The Firewall Rules tab: save, read back, and refuse a rule that would cut the
# web port (8088 here) or the cloud link.
RULES='[{"action":"drop","proto":"tcp","dport":23}]'
BAD='[{"action":"drop","proto":"tcp","dport":8088}]'
set_rules() { post /api/v1/db/set "{\"pairs\":[{\"key\":\"net.custom.rules\",\"value\":$(printf '%s' "$1" | sed 's/"/\\"/g; s/^/"/; s/$/"/')}]}"; }
rules_are() { post /api/v1/db/get '{"keys":["net.custom.rules","net.state"]}' | grep -q "$1"; }
set_rules "$RULES" >/dev/null || fail "the firewall rules were refused"
wait_for 10 "firewall rules read back and applied" rules_are '"net.state":"ready"'
rules_are 'dport\\":23' || fail "the saved rules did not read back"
if set_rules "$BAD" >/dev/null 2>&1; then fail "a rule cutting the web port was accepted"; fi
echo "ok: a rule cutting the web port is refused"
rules_are 'dport\\":23' || fail "a refused list replaced the saved one"

wait_for 30 "UI shows registered" state_is registered
wait_for 20 "DM server lists the device" listed "$SERIAL"
wait_for 60 "DM server read the firmware version" listed '0\.2\.0'
# Per-device VPN switch (docs/08): the device is OFF until it is switched on, so
# the DM server has pushed it no certificates (it has a dummy family on file).
pushed() { "$CE" logs "$RUN-dm" 2>&1 | grep -q "pushed VPN cert to $SERIAL"; }
if pushed; then fail "certificates were pushed while VPN was off"; fi
echo "ok: no certificates pushed while VPN is off"
ds set cloud.vpn.enabled.endpoints "[\"$SERIAL\"]" >/dev/null
wait_for 70 "certificates pushed once VPN is switched on" pushed
# Past the lifetime, the device is only still listed if its Updates got through.
sleep $((LIFETIME + 5))
wait_for 1 "still listed after one lifetime" listed "$SERIAL"
if "$CE" logs "$RUN-node" 2>&1 | grep -q "conn.state failed"; then fail "the session dropped"; fi
# The other board connects with its own identity and key, and says it is the
# first one. It must be given nothing.
"$CE" run -d --name "$RUN-imp" --network "container:$RUN-ds" -v "$WWW:/www:ro" "$NODE" \
    /build/esp32-core --schema /src/esp32/config/schema.lua --data /tmp \
    --web /build/esp32-web --www /www --port 8089 >/dev/null
imp() { "$CE" exec "$RUN-imp" curl -sf -b /tmp/cookies -c /tmp/cookies "$@"; }
imp_post() { imp -H 'Content-Type: application/json' -d "$2" "http://127.0.0.1:8089$1"; }
wait_for 20 "log in to the second device" imp_post /api/v1/auth/login '{"id":"admin","password":"admin"}'
other_id=$(printf %s "$OTHER" | sha256sum | cut -c1-32)
imp_post /api/v1/db/set "{\"pairs\":[{\"key\":\"iot.serial\",\"value\":\"$SERIAL\"},{\"key\":\"iot.bs.psk.override\",\"value\":true},{\"key\":\"iot.bs.psk.identity\",\"value\":\"$other_id\"},{\"key\":\"iot.bs.uri\",\"value\":\"coaps://127.0.0.1:5684\"},{\"key\":\"iot.bs.psk.key\",\"value\":\"$OTHER_PSK\"}]}" >/dev/null ||
    fail "the second device refused the settings"
refused() { "$CE" logs "$RUN-bs" 2>&1 | grep -q "refused ep=$SERIAL"; }
wait_for 40 "bootstrap refuses a board claiming another's serial" refused
sleep 10
if imp http://127.0.0.1:8089/api/v1/status | grep -q '"conn_state":"registered"'; then
    fail "the second device registered as the first"
fi
echo "ok: the second device did not register"
wait_for 5 "the first device is still listed" listed "$SERIAL"
ds get cloud.lwm2m.registrations
echo PASS
