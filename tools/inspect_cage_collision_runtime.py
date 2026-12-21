#!/usr/bin/env python3
"""Read-only USA retail GAME.OVR wrestler position/state snapshot diagnostic."""
import argparse
import json
import struct
from pathlib import Path

BASE = 0x80000000
TABLE = 0x800F9990
ACTOR_BASE = 0x800F99A8
STRIDE = 0x1A0
SIGNATURE = {
    0x800B8400: 0x0C03412C,
    0x800C6280: 0x0C032E01,
    0x800CC3B4: 0x87A50020,
    0x800CCA44: 0x84820000,
    0x800D0800: 0x96040006,
}


def region(x, z):
    limit = max(abs(x), abs(z))
    return 1 if limit <= 760 else 3 if limit <= 952 else 2


def inspect(data):
    if len(data) not in (0x200000, 0x800000):
        raise ValueError("expected raw 2 MiB or 8 MiB main RAM")
    def word(address):
        return struct.unpack_from("<I", data, address - BASE)[0]
    def half(address):
        return struct.unpack_from("<h", data, address - BASE)[0]
    for address, expected in SIGNATURE.items():
        if word(address) != expected:
            raise ValueError(f"unexpected GAME.OVR word at 0x{address:08X}")
    pointers = [word(TABLE + i * 4) for i in range(4)]
    if pointers != [ACTOR_BASE + i * STRIDE for i in range(4)]:
        raise ValueError("unexpected wrestler pointer table")
    if [word(p + 0x17C) for p in pointers[:2]] != pointers[:2][::-1]:
        raise ValueError("first two actors are not reciprocal opponents")
    rows = []
    for slot, p in enumerate(pointers[:2]):
        if half(p + 4) != slot:
            raise ValueError("unexpected slot index")
        x, z, y = (half(p + o) for o in (6, 8, 10))
        rows.append(dict(slot=slot, address=f"0x{p:08X}", x=x, z=z, y=y,
                         current_state=word(p+0x68),
                         predicted_state=word(p+0x16C),
                         coordinate_region=region(x, z),
                         motion_id=half(p+0xD0), action=word(p+0x60)))
    return rows


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ram", type=Path, nargs="+")
    args = parser.parse_args()
    for path in args.ram:
        try:
            print(json.dumps({"capture": path.name, "actors": inspect(path.read_bytes())}, indent=2))
        except (OSError, ValueError) as exc:
            parser.exit(1, f"{path}: {exc}\n")
