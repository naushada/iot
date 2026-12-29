#!/usr/bin/env python3
"""Packs dist/esp32s3 into the update package of esp32/docs/06-ota.md.

Usage: package.py <dist directory> <version>. The version is the one built
into the firmware (scripts/version.sh).
"""
import io
import json
import pathlib
import sys
import tarfile

BOARD = "esp32s3-n16r8"


def main():
    dist = pathlib.Path(sys.argv[1])
    version = sys.argv[2]
    manifest = {"chip": "esp32s3", "board": BOARD, "version": version}
    package = dist / ("iot-esp32s3-%s.tar" % version)
    # ustar: the device reads no extended headers. The manifest goes first.
    with tarfile.open(package, "w", format=tarfile.USTAR_FORMAT) as tar:
        for name, data in (
            ("manifest.json", json.dumps(manifest).encode()),
            ("firmware.bin", (dist / "iot_esp32.bin").read_bytes()),
            ("www.bin", (dist / "www_0.bin").read_bytes()),
        ):
            member = tarfile.TarInfo(name)
            member.size = len(data)
            tar.addfile(member, io.BytesIO(data))
    print("update package: %s" % package)


if __name__ == "__main__":
    main()
