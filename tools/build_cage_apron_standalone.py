#!/usr/bin/env python3
"""Single USA retail apron-fit test. Explicitly replaces all known earlier cage edits."""
import argparse
import hashlib
import struct
from pathlib import Path

import build_cage_direct_probe as direct
import build_cage_apron_fit as apron
import build_cage_post_recess as recess
import build_cage_position_probe as position
import build_cage_visual_probe as visual
import build_cage_scale_probe as scale

PREFIX="Mayhem-USA-Cage-Apron-Standalone"

def parse_records(ppf):
    if ppf[:6]!=b"PPF10\0":raise ValueError("Not PPF1")
    i=56
    while i<len(ppf):
        addr,n=struct.unpack_from("<IB",ppf,i)
        if n==0 or i+5+n>len(ppf):raise ValueError("Bad record")
        sector,within=divmod(addr,2352)
        off=(sector-visual.EXE_LBA)*2048+within-24
        if not (24<=within and within+n<=2072 and 0<=off<=visual.EXE_SIZE-n):
            raise ValueError("Record outside executable")
        yield off,ppf[i+5:i+5+n]
        i+=5+n

def make_ppfs(exe):
    visual.verify_exe(exe)
    # Write every byte of every known cage edit, not just differences from stock.
    # This explicitly resets the previous Y positions and selector-only variant.
    stages=[direct.make_ppf(exe),apron.make_ppf(exe),recess.make_ppf(exe),
            position.make_ppf(exe,0,True),visual.make_ppf(exe,True)]
    target=exe
    touched=set()
    for ppf in stages:
        target=visual.apply_to_exe_for_test(target,ppf)
        for offset,data in parse_records(ppf):
            touched.update(range(offset,offset+len(data)))
    # Ensure both earlier scale routines are entirely overwritten by Apron-Fit.
    for percent in (150,200):
        for off,data in parse_records(scale.make_ppf(exe,percent)):
            assert all(i in touched for i in range(off,off+len(data)))
    def emit(payload,undo):
        title=("Mayhem cage apron standalone"+(" undo" if undo else "")).encode()
        out=bytearray(b"PPF10\0"+title.ljust(50,b" "))
        ordered=sorted(touched)
        i=0
        while i<len(ordered):
            off=ordered[i];n=1
            while i+n<len(ordered) and n<255 and off%2048+n<2048 and ordered[i+n]==off+n:n+=1
            out.extend(struct.pack("<IB",visual.raw_offset(off),n));out.extend(payload[off:off+n]);i+=n
        return bytes(out)
    f,u=emit(target,False),emit(exe,True)
    apply=visual.apply_to_exe_for_test
    assert apply(exe,f)==target and apply(target,u)==exe and apply(target,f)==target
    # Check every earlier clean/loader/position/scale/recess combination,
    # including old visual-selector probe. No other patches are changed.
    cases=0
    for first in (exe,apply(exe,direct.make_ppf(exe)),apply(exe,visual.make_ppf(exe))):
        for y in (None,-128,-394,0):
            pos=first if y is None else apply(first,position.make_ppf(exe,y))
            for variant in (None,scale.make_ppf(exe,150),scale.make_ppf(exe,200),apron.make_ppf(exe)):
                mid=pos if variant is None else apply(pos,variant)
                for r in (False,True):
                    before=apply(mid,recess.make_ppf(exe)) if r else mid
                    assert apply(before,f)==target
                    assert apply(apply(before,f),u)==exe
                    cases+=1
    print(f"Verified {cases} prior patch combinations converge to the same full EXE.")
    return f,u

def main():
    p=argparse.ArgumentParser(description=__doc__)
    g=p.add_mutually_exclusive_group(required=True);g.add_argument("--bin",type=Path);g.add_argument("--exe",type=Path)
    p.add_argument("--out",type=Path,required=True);a=p.parse_args()
    exe=a.exe.read_bytes() if a.exe else visual.read_exe(a.bin)
    f,u=make_ppfs(exe);a.out.mkdir(parents=True,exist_ok=True)
    for suffix,data in (("",f),("-Undo",u)):
        path=a.out/(PREFIX+suffix+".ppf");path.write_bytes(data)
        print(path,len(data),hashlib.sha256(data).hexdigest())

if __name__=="__main__":main()
