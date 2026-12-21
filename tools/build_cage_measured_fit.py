#!/usr/bin/env python3
"""Standalone retail cage fit, based on the original-loader RAM capture."""
import argparse
import hashlib
import struct
from pathlib import Path
import build_cage_visual_probe as visual
import build_cage_direct_probe as direct
import build_cage_apron_standalone as standalone
from build_cage_scale_probe import Asm, CAVE, CAVE_END, HOOKS, LOADER, jal

PREFIX = 'Mayhem-USA-Cage-Measured-Fit'
VERTEX_HASH = 0x9eeb4d11

def checksum(data):
    h=5381
    for w in struct.unpack_from('<240I',data,60):
        h=(h*33+w)&0xffffffff
    return h

def code(expected=VERTEX_HASH):
    a=Asm(); i,r,b,n=a.i,a.r,a.branch,a.nop
    i(9,'sp','sp',-40); i(35,'t0','sp',56); i(43,'ra','sp',36)
    i(43,'t0','sp',16); i(43,'a1','sp',32); a.jal(LOADER); n()
    i(35,'t0','sp',32); i(9,'t1','z',175); b(5,'t0','t1','done'); n()
    b(4,'v0','z','done'); n()
    for off,value in ((0,0x00010163),(4,0x00780001),(8,60),(12,1820),(36,120),(40,60)):
        i(35,'t0','v0',off)
        if value>32767:
            i(15,'t1','z',value>>16); i(13,'t1','t1',value&65535)
        else: i(9,'t1','z',value)
        b(5,'t0','t1','done'); n()
    i(9,'t3','v0',60); i(9,'t4','t3',960)
    r(33,'t7','t3','z'); i(9,'t6','z',5381)
    a.label('scan'); i(35,'t0','t7',0); i(9,'t7','t7',4)
    r(0,'t9','z','t6',5); r(33,'t6','t6','t9')
    b(5,'t7','t4','scan'); r(33,'t6','t6','t0')
    i(15,'t1','z',expected>>16); i(13,'t1','t1',expected&65535)
    b(5,'t6','t1','done'); r(33,'t7','t3','z')
    i(13,'t5','z',59349); i(13,'t6','z',59428)
    a.label('fit'); i(33,'t0','t7',0); i(33,'t1','t7',4)
    i(9,'t0','t0',1049); i(9,'t1','t1',1046)
    r(25,'z','t0','t5'); r(18,'t0','z','z'); r(2,'t0','z','t0',16); i(9,'t0','t0',-950)
    r(25,'z','t1','t6'); r(18,'t1','z','z'); r(2,'t1','z','t1',16); i(9,'t1','t1',-949)
    i(41,'t0','t7',0); i(41,'t1','t7',4); i(9,'t7','t7',8)
    b(5,'t7','t4','fit'); n()
    a.label('done'); i(35,'ra','sp',36); n(); r(8,'z','ra','z'); i(9,'sp','sp',40)
    data=a.out(); assert len(data)<=CAVE_END-CAVE
    return data

def make_ppfs(exe):
    old,undo=standalone.make_ppfs(exe)
    apply=visual.apply_to_exe_for_test
    target=bytearray(apply(exe,old)); touched=set()
    for off,data in standalone.parse_records(old): touched.update(range(off,off+len(data)))
    off=CAVE-visual.EXE_BASE; end=CAVE_END-visual.EXE_BASE
    target[off:end]=exe[off:end]; body=code(); target[off:off+len(body)]=body
    touched.update(range(off,end))
    for hook in HOOKS:
        h=hook-visual.EXE_BASE; assert exe[h:h+4]==jal(LOADER); target[h:h+4]=jal(CAVE)
        touched.update(range(h,h+4))
    target=bytes(target)
    def emit(payload,undo):
        title=('Mayhem measured cage fit'+(' undo' if undo else '')).encode()
        out=bytearray(b'PPF10\0'+title.ljust(50,b' ')); ordered=sorted(touched); i=0
        while i<len(ordered):
            off=ordered[i]; n=1
            while i+n<len(ordered) and n<255 and off%2048+n<2048 and ordered[i+n]==off+n: n+=1
            out.extend(struct.pack('<IB',visual.raw_offset(off),n)); out.extend(payload[off:off+n]); i+=n
        return bytes(out)
    f,u=emit(target,False),emit(exe,True)
    for before in (exe,apply(exe,direct.make_ppf(exe)),apply(exe,old),target):
        assert apply(before,f)==target and apply(apply(before,f),u)==exe
    return f,u

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--exe',type=Path,required=True); p.add_argument('--out',type=Path,required=True); a=p.parse_args()
    f,u=make_ppfs(a.exe.read_bytes()); a.out.mkdir(parents=True,exist_ok=True)
    for suffix,data in (('',f),('-Undo',u)):
        path=a.out/(PREFIX+suffix+'.ppf'); path.write_bytes(data); print(path,len(data),hashlib.sha256(data).hexdigest())

if __name__=='__main__': main()
