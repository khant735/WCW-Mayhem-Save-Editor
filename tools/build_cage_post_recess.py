#!/usr/bin/env python3
"""Experimental 32-unit inward post/rope shift for USA retail, separate from apron-fit."""
import argparse
import hashlib
import struct
from pathlib import Path
from build_cage_visual_probe import EXE_BASE, raw_offset, read_exe, verify_exe, apply_to_exe_for_test
from build_cage_scale_probe import jal

CAVE=0x80047EBC
CAVE_END=0x80047F5C
HOOKS=(0x8001DA5C,0x8001E7AC)
SET_FLAG=0x80044760
ROPE=0x80089D28
ROPE_OLD=(768,736,768,736,-768,-736,-768,-736,520,648,776,12)
RECESS=32
PREFIX="Mayhem-USA-Cage-Post-Recess32"

def body():
    # s0 points to one of four globals 0x80099ff8, ffc, a000, a004.
    # bit 3 indexes Z sign; XOR of bits 2 and 3 indexes X sign.
    # Keep a0/a1/v0 and all callee-saved registers unchanged; preserve
    # original sb a1,28(a0) in the return delay slot.
    def r(fn,rd,rs,rt,sh=0):return rs<<21|rt<<16|rd<<11|sh<<6|fn
    def i(op,rt,rs,imm):return op<<26|rs<<21|rt<<16|(imm&65535)
    t0,t1,s0,a0,a1,ra=8,9,16,4,5,31
    words=[
        r(2,t0,0,s0,2),r(2,t1,0,t0,1),r(38,t0,t0,t1),
        i(12,t0,t0,1),i(14,t0,t0,1),r(0,t0,0,t0,6),i(9,t0,t0,-32),
        i(12,t1,t1,1),r(0,t1,0,t1,6),i(9,t1,t1,-32),
        i(41,t0,a0,0),i(41,t1,a0,4),r(8,0,ra,0),i(40,a1,a0,28),
    ]
    data=struct.pack("<"+"I"*len(words),*words)
    assert len(data)<=CAVE_END-CAVE
    return data

def records(exe):
    verify_exe(exe)
    for hook in HOOKS:
        assert exe[hook-EXE_BASE:hook-EXE_BASE+4]==jal(SET_FLAG)
        assert struct.unpack_from("<I",exe,hook-EXE_BASE+4)[0]==0x00002821
    assert struct.unpack_from("<12i",exe,ROPE-EXE_BASE)==ROPE_OLD
    assert exe[CAVE-EXE_BASE:CAVE-EXE_BASE+4]==bytes.fromhex("e0ffbd27")
    new=tuple(v-RECESS if v>0 else v+RECESS for v in ROPE_OLD[:8])
    return [(a,jal(CAVE)) for a in HOOKS]+[(CAVE,body()),(ROPE,struct.pack("<8i",*new))]

def make_ppf(exe,undo=False):
    desc=("Mayhem cage post recess32"+(" undo" if undo else "")).encode()
    out=b"PPF10\0"+desc.ljust(50,b" ")
    for addr,data in records(exe):
        off=addr-EXE_BASE
        if undo:data=exe[off:off+len(data)]
        while data:
            n=min(len(data),255,2048-off%2048)
            out+=struct.pack("<IB",raw_offset(off),n)+data[:n]
            off+=n;data=data[n:]
    return out

def main():
    p=argparse.ArgumentParser(description=__doc__)
    src=p.add_mutually_exclusive_group(required=True)
    src.add_argument("--exe",type=Path);src.add_argument("--bin",type=Path)
    p.add_argument("--out",type=Path,required=True);a=p.parse_args()
    exe=a.exe.read_bytes() if a.exe else read_exe(a.bin)
    forward,undo=make_ppf(exe),make_ppf(exe,True)
    changed=apply_to_exe_for_test(exe,forward)
    expected=bytearray(exe)
    for addr,data in records(exe):expected[addr-EXE_BASE:addr-EXE_BASE+len(data)]=data
    assert changed==expected and apply_to_exe_for_test(changed,undo)==exe
    assert apply_to_exe_for_test(changed,forward)==changed
    a.out.mkdir(parents=True,exist_ok=True)
    for suffix,patch in (("",forward),("-Undo",undo)):
        path=a.out/(PREFIX+suffix+".ppf");path.write_bytes(patch)
        print(path,len(patch),hashlib.sha256(patch).hexdigest())

if __name__=="__main__":main()
