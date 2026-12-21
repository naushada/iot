#!/bin/sh
# M3c: the cloud servers for a real board on the LAN.
#
#   esp32/test/cloud/build.sh                 # once
#   esp32/test/cloud/board.sh start [ip]      # ip: this machine's LAN address
#   esp32/test/cloud/board.sh show            # registrations the DM server holds
#   esp32/test/cloud/board.sh stop
#
# Runs the data store, the bootstrap server (coaps :5684) and the DM server
# (coaps :5683) with their UDP ports published, and provisions one board.
# Test keys only: they are printed, and fixed so the board can be set once.
set -eu
if command -v podman >/dev/null 2>&1; then CE=podman
elif command -v docker >/dev/null 2>&1; then CE=docker
else echo "need podman or docker" >&2; exit 1; fi

CLOUD=${CLOUD_IMAGE:-localhost/iot-cloud:m1}
NAME=esp32-board
SOCK=/var/run/iot/data_store.sock
SERIAL=${BOARD_SERIAL:-ESP32-DEVKIT-01}
BS_PSK=000102030405060708090a0b0c0d0e0f       # test values only
DM_PSK=f0e0d0c0b0a090807060504030201000
LIFETIME=${LIFETIME:-300}

ds() { "$CE" exec --user cloud-svc:cloud-svc "$NAME-ds" ds-cli --socket=$SOCK "$@"; }

case ${1:-} in
stop)
    "$CE" rm -f "$NAME-dm" "$NAME-bs" "$NAME-ds" >/dev/null 2>&1 || true
    "$CE" volume rm "$NAME" >/dev/null 2>&1 || true
    echo "stopped" ;;
show)
    ds get cloud.lwm2m.registrations ;;
start)
    IP=${2:-$(ipconfig getifaddr en0 2>/dev/null || hostname -I | cut -d' ' -f1)}
    "$0" stop >/dev/null
    "$CE" volume create "$NAME" >/dev/null
    "$CE" run -d --name "$NAME-ds" -v "$NAME:/var/run/iot" \
        -p 5684:5684/udp -p 5683:5683/udp "$CLOUD" \
        ds-server --socket=$SOCK --schema-dir=/etc/iot/ds-schemas \
        --persist-dir=/var/lib/iot ds-socket-group=cloud-svc >/dev/null
    n=20; until ds get cloud.dm.uri >/dev/null 2>&1; do
        n=$((n - 1)); [ "$n" -gt 0 ] || { echo "data store did not start" >&2; exit 1; }
        sleep 1
    done
    ds set cloud.endpoint.credentials "[{\"serial\":\"$SERIAL\",\"bs.psk.key\":\"$BS_PSK\",\"dm.psk.id\":\"esp$SERIAL@cloud.local\",\"dm.psk.key\":\"$DM_PSK\",\"vpn.ca.cert\":\"CA\",\"vpn.client.cert\":\"CERT\",\"vpn.client.key\":\"KEY\"}]" >/dev/null
    ds set cloud.dm.uri "coaps://$IP:5683" >/dev/null
    ds set cloud.dm.lifetime "$LIFETIME" >/dev/null
    for tier in bs:5684 dm:5683; do
        "$CE" run -d --name "$NAME-${tier%:*}" --network "container:$NAME-ds" \
            -v "$NAME:/var/run/iot" --user cloud-svc:cloud-svc "$CLOUD" \
            lwm2m role=server "local=coaps://0.0.0.0:${tier#*:}" \
            ds-socket=$SOCK "lwm2m-instance=${tier%:*}" >/dev/null
    done
    cat <<TXT
cloud is up on $IP (bootstrap :5684, DM :5683, UDP)
set on the board (UI: LwM2M > Security):
  serial            $SERIAL
  bootstrap URI     coaps://$IP:5684
  bootstrap PSK     $BS_PSK
TXT
    ;;
*) echo "usage: $0 start [ip] | show | stop" >&2; exit 2 ;;
esac
