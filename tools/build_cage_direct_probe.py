#!/usr/bin/env python3
"""USA retail direct fence-loader diagnostic, data-only PPF1 (no EDC/ECC)."""
import argparse
import hashlib
import struct
from pathlib import Path
from build_cage_visual_probe import EXE_BASE, raw_offset, read_exe, verify_exe, apply_to_exe_for_test

SITES = ((0x8001D968, 0x86450000), (0x8001D974, 0x86650000), (0x8001E6D4, 0x86250000))
NEW = 0x240500AF
NAME = "Mayhem-USA-Cage-Direct-Loader-Probe"

def make_ppf(exe, undo=False):
    verify_exe(exe)
    desc = ("Mayhem cage direct loader probe" + (" undo" if undo else "")).encode()
    out = b"PPF10\x00" + desc.ljust(50, b" ")
    for addr, old in SITES:
        offset = addr - EXE_BASE
        if struct.unpack_from("<I", exe, offset)[0] != old:
            raise ValueError(f"Unexpected original instruction {addr:08X}")
        out += struct.pack("<IBI", raw_offset(offset), 4, old if undo else NEW)
    return out

def main():
    p = argparse.ArgumentParser(description=__doc__)
    s = p.add_mutually_exclusive_group(required=True)
    s.add_argument("--exe", type=Path)
    s.add_argument("--bin", type=Path)
    p.add_argument("--out", required=True, type=Path)
    a = p.parse_args()
    exe = a.exe.read_bytes() if a.exe else read_exe(a.bin)
    forward, undo = make_ppf(exe), make_ppf(exe, True)
    changed = apply_to_exe_for_test(exe, forward)
    expected = bytearray(exe)
    for addr, _ in SITES:
        struct.pack_into("<I", expected, addr-EXE_BASE, NEW)
    assert changed == bytes(expected)
    assert apply_to_exe_for_test(changed,undo) == exe
    assert apply_to_exe_for_test(changed,forward) == changed
    a.out.mkdir(parents=True,exist_ok=True)
    for suffix, patch in (("",forward),("-Undo",undo)):
        path = a.out / (NAME+suffix+".ppf")
        path.write_bytes(patch)
        print(path, len(patch), hashlib.sha256(patch).hexdigest())
    print("Validated stock EXE SHA, all 3 original words, exact full-EXE undo and idempotency; no emulator test.")

if __name__ == "__main__":
    main()
