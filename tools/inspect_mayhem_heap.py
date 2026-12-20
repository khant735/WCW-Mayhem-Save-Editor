"""Read-only listing of USA retail Mayhem allocator free-list snapshots.

Pass existing raw 2 MiB RAM dumps (or the supplied 8 MiB mirrored dumps).
Sizes are allocator block size fields, not a guarantee of available payload.
"""
import argparse
import struct
from pathlib import Path

BASE = 0x80000000
RAM_SIZE = 0x200000
ARENA_TABLE = 0x800AE1A0


def free_blocks(data):
    if len(data) not in (RAM_SIZE, 4*RAM_SIZE):
        raise ValueError("expected a 2 MiB or 8 MiB raw RAM dump")
    def words(addr, count):
        if addr & 3 or not BASE <= addr <= BASE + RAM_SIZE - 4*count:
            raise ValueError(f"invalid RAM pointer {addr:#x}")
        return struct.unpack_from("<"+"I"*count, data, addr-BASE)
    arena, = words(ARENA_TABLE, 1)
    if words(arena, 1)[0] != 0x004D4152:
        raise ValueError("unexpected allocator arena header")
    sentinel = arena+16
    header = words(sentinel,6)
    if header[0] & 0xffff != 0x4253:
        raise ValueError("unexpected free-list sentinel")
    previous, current = sentinel, header[4]
    seen, entries = set(), []
    while current != sentinel:
        if current in seen:
            raise ValueError("free-list cycle")
        seen.add(current)
        tag,size,_,_,following,back = words(current,6)
        if tag & 0xffff != 0x4246 or back != previous or size > RAM_SIZE or size % 8:
            raise ValueError("invalid free-list block")
        if current+16+size > BASE+RAM_SIZE:
            raise ValueError("free block exceeds RAM")
        entries.append((current,size))
        previous,current = current,following
    if previous != header[5]:
        raise ValueError("sentinel reverse link mismatch")
    return entries


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ram",type=Path,nargs="+")
    args=parser.parse_args()
    for path in args.ram:
        blocks=free_blocks(path.read_bytes())
        print(f"{path.name}: {len(blocks)} free blocks; "
              f"{sum(s for _,s in blocks):,} total block bytes; "
              f"{max((s for _,s in blocks),default=0):,} largest block")
