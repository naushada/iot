#!/bin/sh
# Decodes m3c-boot.pcap with the two TEST pre-shared keys (see README.md).
# Needs tshark 4+. Writes decoded-bootstrap.txt and decoded-dm.txt here.
cd "$(dirname "$0")" || exit 1
BS_PSK=000102030405060708090a0b0c0d0e0f   # bootstrap session, UDP 5684
DM_PSK=f0e0d0c0b0a090807060504030201000   # device-management session, UDP 5683
# Port 5683 is CoAP over UDP to Wireshark; here it carries DTLS, so say so
# (and CoAP inside it). The first three packets are the tail of the session
# from before the capture started: they cannot be decrypted, so start at the
# first Client Hello of the DM port.
fields="-T fields -e frame.number -e frame.time_relative -e ip.src -e ip.dst -e _ws.col.Info"
tshark -r m3c-boot.pcap -n -Y "udp.port==5684" -o dtls.psk:$BS_PSK \
    -d udp.port==5684,dtls $fields > decoded-bootstrap.txt
tshark -r m3c-boot.pcap -n -Y "udp.port==5683 && frame.number>=28" \
    -o dtls.psk:$DM_PSK -d udp.port==5683,dtls -d dtls.port==5683,coap \
    $fields > decoded-dm.txt
wc -l decoded-bootstrap.txt decoded-dm.txt
