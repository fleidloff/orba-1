#!/usr/bin/env python3
"""Extract Artiphon's stock Orba 1 firmware from the Orba desktop app into build/stock/.

The images are Artiphon's code: they stay in build/ (git-ignored) and are never committed.
"""
import struct
import sys
import zlib
from pathlib import Path

APP = Path(sys.argv[1] if len(sys.argv) > 1 else "/Applications/Orba.app/Contents/MacOS/Orba")
OUT = Path(__file__).resolve().parent.parent / "build" / "stock"
WANTED = {
    "delorean_crc 0.15.13.hex",
    "bootloader.bin",
    "delorean.bin",
    "partitions_singleapp.bin",
    "21_X0_CY8C_Touch_A0_2988ebe.cyacd",
    "CHANGELOG_BETA.md",
}


def main():
    data = APP.read_bytes()
    OUT.mkdir(parents=True, exist_ok=True)
    found = set()
    pos = data.find(b"PK\x03\x04")
    while pos >= 0:
        _, _, method, _, _, crc, csize, _, nlen, elen = struct.unpack_from("<HHHHHIIIHH", data, pos + 4)
        name = data[pos + 30 : pos + 30 + nlen].decode("utf-8", "replace")
        if name in WANTED and name not in found:
            start = pos + 30 + nlen + elen
            raw = data[start : start + csize]
            body = zlib.decompress(raw, -15) if method == 8 else raw
            if zlib.crc32(body) != crc:
                sys.exit(f"CRC mismatch: {name}")
            (OUT / name).write_bytes(body)
            found.add(name)
            print(f"{name}: {len(body)} bytes")
        pos = data.find(b"PK\x03\x04", pos + 4)
    missing = WANTED - found
    if missing:
        sys.exit(f"not found in {APP}: {sorted(missing)}")


if __name__ == "__main__":
    main()
