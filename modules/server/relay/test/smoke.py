#!/usr/bin/env python3
"""Drives a running iot-relayd as the cloud's proxy and a board would.

Run by smoke.sh, inside the daemon's network namespace:
    smoke.py ask             a request for a board that is not connected
    smoke.py relay TOKEN     connect as the board and relay requests
"""
import base64
import hashlib
import os
import socket
import struct
import sys

BOARD, PROXY = ("127.0.0.1", 8081), ("127.0.0.1", 8082)
GUID = b"258EAFA5-E914-47DA-95CA-C5AB0DC85B11"


def check(ok, what):
    print(("ok   " if ok else "FAIL ") + what)
    if not ok:
        sys.exit(1)


def read_all(sock):
    out = b""
    while chunk := sock.recv(65536):
        out += chunk
    return out


def browser(path="/index.html"):
    sock = socket.create_connection(PROXY, timeout=10)
    sock.sendall(f"GET {path} HTTP/1.1\r\nHost: x\r\n"
                 "X-Relay-Endpoint: aa\r\n\r\n".encode())
    return sock


def read_exact(sock, size):
    out = b""
    while len(out) < size:
        chunk = sock.recv(size - len(out))
        if not chunk:
            raise ConnectionError("closed")
        out += chunk
    return out


def connect_board(token):
    sock = socket.create_connection(BOARD, timeout=10)
    key = base64.b64encode(os.urandom(16))
    sock.sendall(b"GET /relay/v1 HTTP/1.1\r\nHost: x\r\nUpgrade: websocket\r\n"
                 b"Connection: Upgrade\r\nSec-WebSocket-Version: 13\r\n"
                 b"Sec-WebSocket-Key: " + key + b"\r\n"
                 b"X-Relay-Endpoint: aa\r\n"
                 b"Authorization: Bearer " + token.encode() + b"\r\n\r\n")
    head = b""
    while not head.endswith(b"\r\n\r\n"):
        head += read_exact(sock, 1)
    accept = base64.b64encode(hashlib.sha1(key + GUID).digest())
    return sock, head, accept


def send_frame(sock, opcode, payload):
    mask = os.urandom(4)
    size = len(payload)
    if size < 126:
        head = bytes([0x80 | opcode, 0x80 | size])
    elif size < 65536:
        head = bytes([0x80 | opcode, 0xFE]) + struct.pack("!H", size)
    else:
        head = bytes([0x80 | opcode, 0xFF]) + struct.pack("!Q", size)
    body = bytes(b ^ mask[i % 4] for i, b in enumerate(payload))
    sock.sendall(head + mask + body)


def read_frame(sock):
    first, second = read_exact(sock, 2)
    size = second & 0x7F
    if size == 126:
        size = struct.unpack("!H", read_exact(sock, 2))[0]
    elif size == 127:
        size = struct.unpack("!Q", read_exact(sock, 8))[0]
    return first & 0x0F, read_exact(sock, size)


def ask():
    reply = read_all(browser())
    check(reply.startswith(b"HTTP/1.1 503") and b"waiting" in reply,
          "a browser is told to wait for the board")


def relay(token):
    _, head, _ = connect_board("0" * 64)
    check(head.startswith(b"HTTP/1.1 401"), "a wrong token is refused")

    board, head, accept = connect_board(token)
    check(head.startswith(b"HTTP/1.1 101") and accept in head,
          "the board connects with its token")
    _, head, _ = connect_board(token)
    check(head.startswith(b"HTTP/1.1 401"), "the token works only once")

    send_frame(board, 0x9, b"hello")
    check(read_frame(board) == (0xA, b"hello"), "a ping is answered")

    first, second = browser("/one"), None
    opcode, message = read_frame(board)
    check(opcode == 2 and message[4:].startswith(b"GET /one HTTP/1.1\r\n")
          and b"x-relay" not in message, "the board receives the request")
    # Larger than a socket buffer, so it is written in several turns.
    body = os.urandom(900 * 1024)
    response = b"HTTP/1.1 200 OK\r\nContent-Length: %d\r\n\r\n" % len(body)
    send_frame(board, 0x2, message[:4] + response + body)
    check(read_all(first) == response + body,
          "the browser receives a 900 KB response whole")

    second = browser("/two")
    read_frame(board)
    board.close()
    check(read_all(second).startswith(b"HTTP/1.1 502"),
          "a lost board fails its unanswered request")

    reply = read_all(browser())
    check(reply.startswith(b"HTTP/1.1 503"), "and is then waited for again")

    idle = socket.create_connection(BOARD, timeout=20)
    check(idle.recv(1) == b"", "a silent connection is closed")


if __name__ == "__main__":
    ask() if sys.argv[1] == "ask" else relay(sys.argv[2])
