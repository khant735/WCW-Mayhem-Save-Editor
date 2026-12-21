#!/usr/bin/env python3
"""USA retail fence-slot cage probe. Data-only PPF1; no EDC/ECC changes."""
import argparse
import hashlib
import struct
from pathlib import Path

EXE_SHA = "967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a"
EXE_SIZE = 974848
EXE_LBA = 112332
EXE_BASE = 0x8000F800
# RAM address, stock model ID
SITES = ((0x80089B78, 0x8C), (0x80089B98, 0x8B))
CAGE = 0xAF
NAME = "Mayhem-USA-Cage-Fence-Visual-Probe"

def raw_offset(exe_offset):
    sector, within = divmod(exe_offset, 2048)
    return (EXE_LBA + sector) * 2352 + 24 + within

def read_exe(bin_path):
    chunks = []
    with bin_path.open("rb") as f:
        f.seek(EXE_LBA * 2352)
        for _ in range(EXE_SIZE // 2048):
            sector = f.read(2352)
            if (len(sector) != 2352 or sector[:12] != b"\x00" + b"\xff"*10 + b"\x00"
                    or sector[15] != 2 or sector[16:20] != sector[20:24]
                    or sector[18] & 0x20):
                raise ValueError("Not a MODE2 Form 1 / 2352 USA data sector")
            chunks.append(sector[24:2072])
    return b"".join(chunks)

def verify_exe(exe):
    if len(exe) != EXE_SIZE or hashlib.sha256(exe).hexdigest() != EXE_SHA:
        raise ValueError("Stock USA retail executable hash mismatch")
    for addr, old in SITES:
        if struct.unpack_from("<H", exe, addr - EXE_BASE)[0] != old:
            raise ValueError(f"Unexpected stock selector at {addr:08X}")

def make_ppf(exe, undo=False):
    verify_exe(exe)
    description = ("Mayhem USA cage fence visual probe" + (" undo" if undo else "")).encode()
    result = b"PPF10\x00" + description.ljust(50, b" ")
    for addr, old in SITES:
        result += struct.pack("<IBB", raw_offset(addr - EXE_BASE), 1, old if undo else CAGE)
    return result

def apply_to_exe_for_test(exe, patch):
    assert patch.startswith(b"PPF10\x00")
    result = bytearray(exe)
    pos = 56
    while pos < len(patch):
        offset, length = struct.unpack_from("<IB", patch, pos)
        sector, within = divmod(offset, 2352)
        i = (sector - EXE_LBA)*2048 + within - 24
        assert within >= 24 and within + length <= 2072 and 0 <= i <= len(exe)-length
        result[i:i+length] = patch[pos+5:pos+5+length]
        pos += 5+length
    assert pos == len(patch)
    return bytes(result)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    source = p.add_mutually_exclusive_group(required=True)
    source.add_argument("--exe", type=Path, help="extracted stock SLUS_009.63")
    source.add_argument("--bin", type=Path, help="stock USA MODE2/2352 BIN")
    p.add_argument("--out", type=Path, required=True)
    a = p.parse_args()
    exe = a.exe.read_bytes() if a.exe else read_exe(a.bin)
    forward, undo = make_ppf(exe), make_ppf(exe, True)
    changed = apply_to_exe_for_test(exe, forward)
    assert [i for i,(x,y) in enumerate(zip(exe,changed)) if x!=y] == [addr-EXE_BASE for addr,_ in SITES]
    assert apply_to_exe_for_test(changed,undo) == exe
    assert apply_to_exe_for_test(changed,forward) == changed
    a.out.mkdir(parents=True,exist_ok=True)
    for suffix, patch in (("",forward),("-Undo",undo)):
        path = a.out / (NAME+suffix+".ppf")
        path.write_bytes(patch)
        print(path, len(patch), hashlib.sha256(patch).hexdigest())
    print("Verified USA EXE identity, two changed bytes, exact undo, idempotency; no emulator test.")

if __name__ == "__main__":
    main()
