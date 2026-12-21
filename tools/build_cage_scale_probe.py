#!/usr/bin/env python3
"""USA retail experimental cage-only Y scaling PPF add-on."""
import argparse
import hashlib
import struct
from pathlib import Path
from build_cage_visual_probe import EXE_BASE, raw_offset, read_exe, verify_exe, apply_to_exe_for_test
from build_cage_direct_probe import make_ppf as direct_ppf
from build_cage_position_probe import make_ppf as position_ppf

CAVE = 0x80048DE0
CAVE_END = 0x80048F84
LOADER = 0x8004BDC0
HOOKS = (0x8001D980, 0x8001E6E4)
PREFIX = "Mayhem-USA-Cage-Scale"
REGS = dict(z=0,v0=2,a0=4,a1=5,a2=6,a3=7,t0=8,t1=9,t2=10,t3=11,t4=12,t5=13,t6=14,t7=15,t8=24,t9=25,sp=29,ra=31)

class Asm:
    def __init__(self):
        self.words=[]; self.labels={}; self.fixups=[]
    def emit(self,w): self.words.append(w)
    def i(self,op,rt,rs,imm): self.emit(op<<26|REGS[rs]<<21|REGS[rt]<<16|(imm&65535))
    def r(self,fn,rd,rs,rt,sh=0): self.emit(REGS[rs]<<21|REGS[rt]<<16|REGS[rd]<<11|sh<<6|fn)
    def label(self,n): self.labels[n]=len(self.words)
    def branch(self,op,rs,rt,label):
        self.fixups.append((len(self.words),label)); self.i(op,rt,rs,0)
    def nop(self): self.emit(0)
    def jal(self,addr): self.emit(0x0c000000|((addr>>2)&0x03ffffff))
    def out(self):
        for at,label in self.fixups:
            self.words[at]|=(self.labels[label]-at-1)&65535
        return struct.pack("<"+"I"*len(self.words),*self.words)

def code(percent):
    if percent not in (150,200): raise ValueError("Only 150 or 200")
    a=Asm();i,r,b,n=a.i,a.r,a.branch,a.nop
    # Wrapper: preserve caller return and original five arguments to the stock loader.
    i(9,"sp","sp",-40);i(35,"t0","sp",56);i(43,"ra","sp",36)
    i(43,"t0","sp",16);i(43,"a1","sp",32);a.jal(LOADER);n()
    # Model ID must be 175, and original cage's indexed first eight bytes must match.
    i(35,"t0","sp",32);i(9,"t1","z",175);b(5,"t0","t1","done");n()
    b(4,"v0","z","done");n()
    i(35,"t0","v0",0);i(15,"t1","z",1);i(13,"t1","t1",0x0163)
    b(5,"t0","t1","done");i(35,"t0","v0",4)
    i(15,"t1","z",0x78);i(13,"t1","t1",1);b(5,"t0","t1","done");n()
    # One vertex group, one polygon group, 120 vertices. Cross-check descriptor.
    i(35,"t0","v0",36);i(9,"t1","z",120);b(5,"t0","t1","done");i(35,"t2","v0",40)
    i(35,"t3","v0",8);i(11,"t0","t2",60);b(5,"t0","z","done");n()
    b(5,"t2","t3","done");i(12,"t0","t2",3);b(5,"t0","z","done");n()
    # Guard complete vertex array against the next section and indexed asset length.
    i(9,"t4","t2",960);i(11,"t0","t2",11294);b(4,"t0","z","done");i(35,"t3","v0",12)
    n();r(43,"t0","t3","t4");b(5,"t0","z","done");n()
    r(33,"t3","v0","t2");r(33,"t4","v0","t4")
    r(33,"t7","t3","z");i(9,"t5","z",32767);i(9,"t6","z",-32768)
    # Pass 1: signed minimum and maximum, without touching mesh bytes.
    a.label("scan");i(33,"t8","t7",2);i(9,"t7","t7",8)
    r(42,"t9","t8","t5");b(4,"t9","z","no_min");n();r(33,"t5","t8","z")
    a.label("no_min");r(42,"t9","t6","t8");b(4,"t9","z","no_max");n();r(33,"t6","t8","z")
    a.label("no_max");b(5,"t7","t4","scan");n()
    # Check expanded maximum fits signed halfword before any write.
    r(35,"t8","t6","t5")
    r(2,"t9","z","t8",1) if percent==150 else r(33,"t9","t8","z")
    r(33,"t8","t6","t9");i(13,"t9","z",32768);r(42,"t0","t8","t9")
    b(4,"t0","z","done");r(33,"t7","t3","z")
    # Pass 2: Y'=Y + (Y-min)/2 or Y'=Y+(Y-min); no X/Z or UV writes.
    a.label("scale");i(33,"t8","t7",2);i(9,"t7","t7",8)
    r(35,"t9","t8","t5")
    r(2,"t9","z","t9",1) if percent==150 else n()
    r(33,"t8","t8","t9");b(5,"t7","t4","scale");i(41,"t8","t7",-6)
    a.label("done");i(35,"ra","sp",36);n();r(8,"z","ra","z");i(9,"sp","sp",40)
    data=a.out()
    assert len(data)<=CAVE_END-CAVE
    return data

def jal(addr):
    return struct.pack("<I",0x0c000000|((addr>>2)&0x03ffffff))

def records(exe,percent):
    verify_exe(exe)
    # Original hook targets are verified; no loader-ID/position patch bytes touched.
    for hook in HOOKS:
        assert exe[hook-EXE_BASE:hook-EXE_BASE+4]==jal(LOADER)
    body=code(percent)
    return [(a,jal(CAVE)) for a in HOOKS]+[(CAVE,body)]

def make_ppf(exe,percent,undo=False):
    desc=("Mayhem cage Y scale undo" if undo else f"Mayhem cage Y scale {percent}%").encode()
    result=b"PPF10\x00"+desc.ljust(50,b" ")
    for addr,new in records(exe,percent):
        off=addr-EXE_BASE
        data=exe[off:off+len(new)] if undo else new
        while data:
            size=min(len(data),255,2048-off%2048)
            result+=struct.pack("<IB",raw_offset(off),size)+data[:size]
            data=data[size:];off+=size
    return result

def main():
    p=argparse.ArgumentParser(description=__doc__)
    src=p.add_mutually_exclusive_group(required=True);src.add_argument("--exe",type=Path);src.add_argument("--bin",type=Path)
    p.add_argument("--out",type=Path,required=True);a=p.parse_args()
    exe=a.exe.read_bytes() if a.exe else read_exe(a.bin)
    loader=apply_to_exe_for_test(exe,direct_ppf(exe))
    stage=apply_to_exe_for_test(loader,position_ppf(exe,-394))
    undo=make_ppf(exe,150,True)
    assert undo==make_ppf(exe,200,True)
    a.out.mkdir(parents=True,exist_ok=True)
    outputs={f"{PREFIX}-Undo.ppf":undo}
    for pct in (150,200):
        forward=make_ppf(exe,pct)
        for before in (exe,loader,stage):
            expected=bytearray(before)
            for addr,data in records(exe,pct): expected[addr-EXE_BASE:addr-EXE_BASE+len(data)]=data
            changed=apply_to_exe_for_test(before,forward)
            assert changed==expected
            assert apply_to_exe_for_test(changed,undo)==before
            assert apply_to_exe_for_test(changed,forward)==changed
        outputs[f"{PREFIX}-Y{pct}.ppf"]=forward
    for name,data in outputs.items():
        (a.out/name).write_bytes(data);print(name,len(data),hashlib.sha256(data).hexdigest())
    print("Verified full-EXE expected bytes, exact undo and idempotency at all three stages.")

if __name__=="__main__":main()
