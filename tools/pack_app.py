#!/usr/bin/env python3
"""Wrap an app ELF in the seed slot format for the "apps" flash partition.

The apps partition (16 MB at flash 0x1000000) holds 16 slots of 1 MB. Each slot
starts with a 16-byte header (magic "SAPP", little-endian u32 ELF size, 8
reserved bytes), followed by the ELF. An empty slot has no magic.

Usage: pack_app.py build/hello.app.elf build/hello.sapp [--slot N]
Prints the flash offset for the slot (default 0), e.g.
  esptool --port /dev/ttyACM0 write-flash 0x1000000 build/hello.sapp
"""
import struct
import sys

APPS_OFFSET = 0x1000000
SLOT_SIZE = 0x100000
SLOT_COUNT = 16
HEADER = 16


def main() -> int:
    args = sys.argv[1:]
    slot = 0
    if "--slot" in args:
        i = args.index("--slot")
        slot = int(args[i + 1])
        del args[i:i + 2]
    if len(args) != 2 or not 0 <= slot < SLOT_COUNT:
        print(__doc__)
        return 2
    elf = open(args[0], "rb").read()
    if elf[:4] != b"\x7fELF":
        print(f"{args[0]}: not an ELF file", file=sys.stderr)
        return 1
    if HEADER + len(elf) > SLOT_SIZE:
        print(f"{args[0]}: {len(elf)} bytes does not fit a {SLOT_SIZE} byte slot", file=sys.stderr)
        return 1
    header = struct.pack("<4sI8x", b"SAPP", len(elf))
    with open(args[1], "wb") as out:
        out.write(header + elf)
    print(f"{args[1]}: {HEADER + len(elf)} bytes for slot {slot} at 0x{APPS_OFFSET + slot * SLOT_SIZE:x}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
