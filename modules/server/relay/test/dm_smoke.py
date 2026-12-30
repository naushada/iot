#!/usr/bin/env python3
"""A board as the DM server sees it: registers over DTLS-PSK and prints one line
for each relay command it receives. Run by dm_smoke.sh.

    dm_smoke.py KEY     the device's DM pre-shared key, in hex

GnuTLS does the DTLS (openssl's client gets no answer from the server's
tinydtls). It writes what it receives to a pipe without datagram boundaries,
and the server's polls come in bursts, so the Execute is found in the stream.
"""
import os
import re
import subprocess
import sys

IDENTITY = "rpiaa@cloud.local"
# 2.01 Created for our registration (message id 1, token "rg").
REGISTERED = b"\x62\x41\x00\x01rg"
# A confirmable POST /33001/0/0 with a 4-byte token; the argument is in lower
# case, so it ends where the next message's header begins.
EXECUTE = re.compile(
    rb"\x44\x02(..)(\x20...)\xb533001\x010\x010\xff([a-z]+)", re.DOTALL)


def option(previous, number, value):
    delta, size, extra = number - previous, len(value), b""
    nibbles = []
    for n in (delta, size):
        if n < 13:
            nibbles.append(n)
        else:
            nibbles.append(13)
            extra += bytes([n - 13])
    return bytes([nibbles[0] << 4 | nibbles[1]]) + extra + value


def main(key):
    dtls = subprocess.Popen(
        ["gnutls-cli", "--udp", "--port", "5683", "--logfile", "/tmp/tls.log",
         "--pskusername", IDENTITY, "--pskkey", key, "--priority",
         "NONE:+VERS-DTLS1.2:+PSK:+AES-128-CCM-8:+AEAD:+SIGN-ALL:+COMP-NULL",
         "127.0.0.1"],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE)

    def send(message):
        dtls.stdin.write(message)
        dtls.stdin.flush()

    message = bytes([0x42, 0x02, 0x00, 0x01]) + b"rg"
    previous = 0
    for number, value in ((11, b"rd"), (12, bytes([40])), (15, b"ep=aa"),
                          (15, b"lt=300"), (15, b"lwm2m=1.1"), (15, b"b=U")):
        message += option(previous, number, value)
        previous = number
    send(message + b"\xff</1/0>,</3/0>")

    seen = {}
    stream = b""
    while data := os.read(dtls.stdout.fileno(), 4096):
        stream += data
        if REGISTERED in stream:
            print("registered", flush=True)
            stream = stream.replace(REGISTERED, b"")
        while found := EXECUTE.search(stream):
            message_id, token, payload = found.groups()
            argument = payload.decode()
            stream = stream[found.end():]
            seen[argument] = seen.get(argument, 0) + 1
            print("execute", argument, seen[argument], flush=True)
            # "first" goes unanswered twice, to be sent again.
            if argument != "first" or seen[argument] >= 3:
                # A piggybacked 2.04 Changed.
                send(bytes([0x64, 0x44]) + message_id + token)
        stream = stream[-256:]  # Enough for a message split across reads.


if __name__ == "__main__":
    main(sys.argv[1])
