#!/usr/bin/env python3
"""Wrap an app ELF in the seed slot format for the "apps" flash partition.

Layout: 16-byte header (magic "SAPP", little-endian u32 ELF size, 8 reserved
bytes), then the ELF. Experimental: one app at the start of the partition.

Usage: pack_app.py build/hello.app.elf build/hello.sapp
Install: esptool --port /dev/ttyACM0 write-flash 0x1000000 build/hello.sapp
"""
import struct
import sys


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    elf = open(sys.argv[1], "rb").read()
    if elf[:4] != b"\x7fELF":
        print(f"{sys.argv[1]}: not an ELF file", file=sys.stderr)
        return 1
    header = struct.pack("<4sI8x", b"SAPP", len(elf))
    with open(sys.argv[2], "wb") as out:
        out.write(header + elf)
    print(f"{sys.argv[2]}: {len(header) + len(elf)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
