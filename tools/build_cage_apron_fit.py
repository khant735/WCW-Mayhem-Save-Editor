#!/usr/bin/env python3
"""USA retail cage-only apron-fit PPF. Requires direct loader and stock Y=0."""
import argparse
import hashlib
import struct
from pathlib import Path

from build_cage_scale_probe import Asm, CAVE, CAVE_END, LOADER, HOOKS, jal
from build_cage_visual_probe import EXE_BASE, raw_offset, read_exe, verify_exe, apply_to_exe_for_test
from build_cage_direct_probe import make_ppf as direct_ppf

PREFIX = "Mayhem-USA-Cage-Apron-Fit"


def code():
    a = Asm()
    i, r, b, n = a.i, a.r, a.branch, a.nop
    # 64-byte O32 frame: argument area, 3 pairs of bounds at +24..47,
    # model ID +56, return address +60.
    i(9,"sp","sp",-64); i(35,"t0","sp",80); i(43,"ra","sp",60)
    i(43,"t0","sp",16); i(43,"a1","sp",56); a.jal(LOADER); n()
    i(35,"t0","sp",56); i(9,"t1","z",175); b(5,"t0","t1","done"); i(15,"t1","z",1)
    b(4,"v0","z","done"); i(13,"t1","t1",0x0163)
    i(35,"t0","v0",0); n()
    b(5,"t0","t1","done"); i(35,"t0","v0",4)
    i(15,"t1","z",0x78); i(13,"t1","t1",1); b(5,"t0","t1","done"); i(35,"t0","v0",36)
    i(9,"t1","z",120); b(5,"t0","t1","done"); i(35,"t2","v0",40)
    i(35,"t3","v0",8); i(11,"t0","t2",60); b(5,"t0","z","done"); n()
    b(5,"t2","t3","done"); i(12,"t0","t2",3); b(5,"t0","z","done"); i(9,"t4","t2",960)
    i(11,"t0","t2",11294); b(4,"t0","z","done"); i(35,"t3","v0",12)
    r(33,"a0","v0","t2"); r(43,"t0","t3","t4"); b(5,"t0","z","done"); r(33,"t4","v0","t4")
    r(33,"t3","a0","z")
    # Axis loops use byte offsets 0,2,4. Validate all spans before writes.
    i(9,"t1","sp",24); i(9,"t2","z",0); i(9,"a3","z",6)
    a.label("axis_scan")
    r(33,"t7","t3","z"); i(9,"t5","z",32767); i(9,"t6","z",-32768)
    a.label("scan"); i(33,"t8","t7",0); i(9,"t7","t7",8)
    r(42,"t9","t8","t5"); b(4,"t9","z","no_min"); r(42,"t0","t6","t8"); r(33,"t5","t8","z")
    a.label("no_min"); b(4,"t0","z","no_max"); n(); r(33,"t6","t8","z")
    a.label("no_max"); b(5,"t7","t4","scan"); r(35,"a0","t6","t5")
    # For every axis reject zero or excessively large span. This also
    # guarantees 394 + Y span <= 32767 and all products fit 32 bits.
    b(4,"a0","z","done"); i(11,"t0","a0",32374)
    b(4,"t0","z","done"); i(43,"t5","t1",0)
    i(43,"a0","t1",4)
    i(9,"t3","t3",2); i(9,"t4","t4",2); i(9,"t2","t2",2)
    b(5,"t2","a3","axis_scan"); i(9,"t1","t1",8)
    i(9,"t3","t3",-6); i(9,"t4","t4",-6); i(9,"t1","t1",-24); i(9,"t2","z",0)
    # X/Z: exact endpoint mapping using floor(nonnegative distance*target span/span).
    # Y: same formula with target span = original span (pure translation).
    a.label("axis_fit")
    i(35,"t5","t1",0); i(35,"t6","t1",4)
    r(2,"t8","z","t2",2); i(9,"t9","z",2)
    b(4,"t2","t9","y_fit"); i(9,"t8","t8",-950)
    r(2,"t9","z","t2",1); i(9,"t0","z",1899)
    # Unconditional branch. Delay: target span =1899 - axis/2.
    b(4,"z","z","fit_init"); r(35,"t9","t0","t9")
    a.label("y_fit"); i(9,"t8","z",394); r(33,"t9","t6","z")
    a.label("fit_init"); r(33,"t7","t3","z")
    # t8 = target min, t9 = target span, t5 = original min, t6 = original span.
    a.label("fit"); i(33,"t0","t7",0); i(9,"t7","t7",8); r(35,"t0","t0","t5")
    r(25,"z","t0","t9"); r(18,"t0","z","z"); n(); n()
    r(27,"z","t0","t6"); r(18,"t0","z","z")
    r(33,"t0","t0","t8"); b(5,"t7","t4","fit"); i(41,"t0","t7",-8)
    i(9,"t3","t3",2); i(9,"t4","t4",2); i(9,"t2","t2",2)
    b(5,"t2","a3","axis_fit"); i(9,"t1","t1",8)
    a.label("done"); i(35,"ra","sp",60); n(); r(8,"z","ra","z"); i(9,"sp","sp",64)
    data = a.out()
    if len(data) > CAVE_END-CAVE:
        raise ValueError(f"wrapper {len(data)} bytes exceeds verified cave {CAVE_END-CAVE}")
    return data


def records(exe):
    verify_exe(exe)
    for hook in HOOKS:
        if exe[hook-EXE_BASE:hook-EXE_BASE+4] != jal(LOADER):
            raise ValueError(f"Unexpected original call at {hook:08X}")
    return [(hook,jal(CAVE)) for hook in HOOKS] + [(CAVE,code())]


def make_ppf(exe, undo=False):
    description = ("Mayhem USA cage apron fit" + (" undo" if undo else "")).encode()
    ppf = b"PPF10\x00" + description.ljust(50,b" ")
    for addr,new in records(exe):
        off = addr-EXE_BASE
        data = exe[off:off+len(new)] if undo else new
        while data:
            size = min(len(data),255,2048-off%2048)
            ppf += struct.pack("<IB",raw_offset(off),size) + data[:size]
            data = data[size:]; off += size
    return ppf


def main():
    p = argparse.ArgumentParser(description=__doc__)
    src = p.add_mutually_exclusive_group(required=True)
    src.add_argument("--exe",type=Path); src.add_argument("--bin",type=Path)
    p.add_argument("--out",type=Path,required=True); args=p.parse_args()
    exe=args.exe.read_bytes() if args.exe else read_exe(args.bin)
    forward,undo=make_ppf(exe),make_ppf(exe,True)
    for before in (exe,apply_to_exe_for_test(exe,direct_ppf(exe))):
        expected=bytearray(before)
        for addr,data in records(exe): expected[addr-EXE_BASE:addr-EXE_BASE+len(data)]=data
        changed=apply_to_exe_for_test(before,forward)
        assert changed==expected
        assert apply_to_exe_for_test(changed,undo)==before
        assert apply_to_exe_for_test(changed,forward)==changed
    args.out.mkdir(parents=True,exist_ok=True)
    for suffix,patch in (("",forward),("-Undo",undo)):
        path=args.out/(PREFIX+suffix+".ppf")
        path.write_bytes(patch)
        print(path,len(patch),hashlib.sha256(patch).hexdigest())
    print("Wrapper bytes:",len(code()),"Forward/undo verified on stock and direct-loader EXE.")


if __name__=="__main__":
    main()
