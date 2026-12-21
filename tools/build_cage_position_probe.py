#!/usr/bin/env python3
"""USA retail cage vertical-position add-on; requires separate cage loader probe."""
import argparse
import hashlib
import struct
from pathlib import Path
from build_cage_visual_probe import EXE_BASE, raw_offset, read_exe, verify_exe, apply_to_exe_for_test
from build_cage_direct_probe import make_ppf as direct_ppf

PREFIX = "Mayhem-USA-Cage-Position"
STOCK = {
    0x8001D994: 0x26730002,  # addiu s3,s3,2 (one iteration)
    0x8001D998: 0x26520002,  # addiu s2,s2,2 (one iteration)
    0x8001E718: 0x26310002,  # addiu s1,s1,2 (one iteration)
    0x8001E71C: 0x8E040000,  # lw a0,0(s0); preceding leaf preserves a0
}
def words(y):
    if not -32768 <= y <= 32767:
        raise ValueError("Y must fit signed 16 bits")
    immediate = 0x24080000 | (y & 0xffff)  # addiu t0,zero,y
    store = 0xA4880002                     # sh t0,2(a0)
    return dict(zip(STOCK, (immediate, store, immediate, store)))

def make_ppf(exe, y, undo=False):
    verify_exe(exe)
    for addr, old in STOCK.items():
        if struct.unpack_from("<I", exe, addr - EXE_BASE)[0] != old:
            raise ValueError(f"Unexpected original instruction {addr:08X}")
    desc = ("Mayhem cage position undo" if undo else f"Mayhem cage position Y={y}").encode()
    result = b"PPF10\x00" + desc.ljust(50, b" ")
    for addr, value in (STOCK if undo else words(y)).items():
        result += struct.pack("<IBI", raw_offset(addr - EXE_BASE), 4, value)
    return result

def main():
    p = argparse.ArgumentParser(description=__doc__)
    src = p.add_mutually_exclusive_group(required=True)
    src.add_argument("--exe", type=Path)
    src.add_argument("--bin", type=Path)
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--y", type=int, action="append", help="Signed world Y, repeatable; defaults to -128 and -394")
    a = p.parse_args()
    exe = a.exe.read_bytes() if a.exe else read_exe(a.bin)
    loader = apply_to_exe_for_test(exe, direct_ppf(exe))
    undo = make_ppf(exe, 0, True)
    a.out.mkdir(parents=True, exist_ok=True)
    patches = {f"{PREFIX}-Undo.ppf": undo}
    for y in a.y or [-128, -394]:
        forward = make_ppf(exe, y)
        for before in (exe, loader):
            expected = bytearray(before)
            for addr, value in words(y).items():
                struct.pack_into("<I", expected, addr - EXE_BASE, value)
            changed = apply_to_exe_for_test(before, forward)
            assert changed == expected
            assert apply_to_exe_for_test(changed, undo) == before
            assert apply_to_exe_for_test(changed, forward) == changed
        patches[f"{PREFIX}-Y{y:+d}.ppf"] = forward
    for name, patch in patches.items():
        path = a.out / name
        path.write_bytes(patch)
        print(path, len(patch), hashlib.sha256(patch).hexdigest())
    print("Verified stock EXE SHA, four stock words, exact undo on clean and direct-loader stages, idempotency. No emulator test.")

if __name__ == "__main__":
    main()
