"""Experimental Mayhem USA read-only camera HUD, activated by PRNTMMNTM.

Only replaces the momentum text path, not game physics or camera state.
--bin verifies retail files and regenerates touched Mode 2 Form 1 sectors.
--game verifies the extracted overlay and emits data-only PPF for emulator
testing at the previously indexed USA LBA. It cannot check raw sector headers
or repair EDC/ECC without the disc. Never overwrites the input.
"""
import argparse
import hashlib
import struct
from pathlib import Path

from inspect_disc import Disc
from prepare_recomp import EXPECTED

BASE = 0x800B08E0
START = 0x800B5624
END = 0x800B56F0   # original continuation reloads t4 for stamina
LBA = 112962
REG = dict(z=0, v0=2, a0=4, a1=5, a2=6, a3=7, t0=8, t1=9,
           s0=16, s2=18, sp=29)


def program():
    words = []
    def emit(w): words.append(w)
    def i(op, rt, rs, imm):
        emit((op << 26) | (REG[rs] << 21) | (REG[rt] << 16) | (imm & 65535))
    def bne(rs, dest):
        pc = START + 4*len(words)
        i(5, 'z', rs, (dest-pc-4)//4)
    def call(addr): emit(0x0c000000 | ((addr >> 2) & 0x3ffffff))
    def jump(addr): emit(0x08000000 | ((addr >> 2) & 0x3ffffff))
    def fmtptr(addr):
        i(15,'a1','z',(addr+0x8000)>>16)
        i(9,'a1','a1',addr)
    # Retain original HUD suppression, draw once rather than per wrestler.
    i(36,'v0','sp',0x308)
    bne('s2',END); emit(0)
    bne('v0',END); emit(0)
    i(15,'s0','z',0x8009)
    i(35,'s0','s0',0x83c8); emit(0)
    # For retail snapshots this pointer is 0x80088360. No writes to it.
    pc = START+4*len(words)
    i(4,'z','s0',(END-pc-4)//4); emit(0)
    # Outgoing argument area sp+0x10/14 is valid; sp+0x20 is original text buffer.
    i(9,'a0','sp',0x20)
    fmtptr(0x800B56CC)
    i(33,'a2','s0',0x24); i(33,'a3','s0',0x26)
    i(33,'t0','s0',0x28); emit(0)
    call(0x8005d640); i(43,'t0','sp',0x10)
    i(9,'a0','sp',0x20); i(9,'a1','z',12)
    call(0x80040d04); i(9,'a2','z',48)
    i(9,'a0','sp',0x20)
    fmtptr(0x800B56DC)
    i(33,'a2','s0',0x2c); i(33,'a3','s0',0x2e)
    i(33,'t0','s0',0x30); i(15,'t1','z',0x800a)
    i(35,'t1','t1',0x9f80); i(43,'t0','sp',0x10)
    call(0x8005d640); i(43,'t1','sp',0x14)
    i(9,'a0','sp',0x20); i(9,'a1','z',12)
    call(0x80040d04); i(9,'a2','z',62)
    jump(END); emit(0)
    code = struct.pack('<'+'I'*len(words),*words)
    assert len(code) <= 0x800B56CC-START, len(code)
    # Two NUL-terminated formats inside replaced code, skipped by jump.
    code = code.ljust(0x800B56CC-START,b'\0') + b'CAM %d %d %d\0'
    code = code.ljust(0x800B56DC-START,b'\0') + b'AIM %d %d %d H%d\0'
    assert len(code) <= END-START
    return code.ljust(END-START,b'\0')


def patch_overlay(data):
    if hashlib.sha256(data).hexdigest() != EXPECTED['GAME.OVR']:
        raise ValueError('GAME.OVR is not the verified USA retail revision')
    begin,end=START-BASE,END-BASE
    revised=data[:begin]+program()+data[end:]
    assert len(revised)==len(data)
    return revised


def ppf(records):
    result=bytearray(b'PPF10\0'+b'Mayhem USA Camera HUD V1 (experimental)'.ljust(50,b' '))
    for offset, data in records:
        for i in range(0,len(data),255):
            chunk=data[i:i+255]
            result.extend(struct.pack('<IB',offset+i,len(chunk))+chunk)
    return bytes(result)


def data_records(new,lba=LBA):
    lo,hi=START-BASE,END-BASE
    while lo<hi:
        sector=lo//2048
        end=min(hi,(sector+1)*2048)
        yield (lba+sector)*2352+24+lo%2048,new[lo:end]
        lo=end


# CD-ROM Mode 2 Form 1 EDC and Reed-Solomon P/Q parity.
def tables():
    forward=[0]*256; backward=[0]*256; edc=[0]*256
    for x in range(256):
        j=(x<<1) ^ (0x11d if x&128 else 0)
        forward[x]=j; backward[x^j]=x
        j=x
        for _ in range(8): j=(j>>1) ^ (0xd8018001 if j&1 else 0)
        edc[x]=j
    return forward,backward,edc
F,B,E=tables()


def ecc(data,major_count,minor_count,major_mult,minor_inc):
    size=major_count*minor_count
    result=bytearray(major_count*2)
    for major in range(major_count):
        idx=(major>>1)*major_mult+(major&1)
        a=b=0
        for _ in range(minor_count):
            t=data[idx]; idx=(idx+minor_inc)%size
            a^=t; b^=t; a=F[a]
        a=B[F[a]^b]
        result[major]=a; result[major+major_count]=a^b
    return result


def repair(sector):
    s=bytearray(sector)
    if len(s)!=2352 or s[:12]!=b'\0'+b'\xff'*10+b'\0' or s[15]!=2 or s[16:20]!=s[20:24] or s[18]&0x20:
        raise ValueError('expected Mode 2 Form 1 sector')
    c=0
    for x in s[16:2072]: c=(c>>8)^E[(c^x)&255]
    struct.pack_into('<I',s,2072,c)
    header=bytes(s[12:16]); s[12:16]=bytes(4)
    s[2076:2248]=ecc(s[12:2076],86,24,2,86)
    s[2248:2352]=ecc(s[12:2248],52,43,86,88)
    s[12:16]=header
    return bytes(s)


def disc_records(path):
    with path.open('rb') as f:
        disc=Disc(f,path.stat().st_size)
        entries={name:(lba,size) for name,lba,size in disc.root()}
        for name in EXPECTED:
            if hashlib.sha256(disc.read(*entries[name])).hexdigest()!=EXPECTED[name]:
                raise ValueError(name+' does not match the retail revision')
        lba,size=entries['GAME.OVR']
        if lba!=LBA: raise ValueError('unexpected GAME.OVR extent')
        new=patch_overlay(disc.read(lba,size))
        records=[]
        for offset,data in data_records(new,lba):
            start=offset//2352*2352
            f.seek(start); old=f.read(2352)
            if repair(old)!=old:
                raise ValueError('original sector integrity failed validation')
            updated=bytearray(old); p=offset-start
            updated[p:p+len(data)]=data
            fixed=repair(updated)
            assert repair(fixed)==fixed
            # Emit only changed contiguous ranges, including EDC/ECC.
            i=0
            while i<2352:
                if old[i]==fixed[i]: i+=1; continue
                j=i+1
                while j<2352 and old[j]!=fixed[j]: j+=1
                records.append((start+i,fixed[i:j]))
                i=j
        return records


def main():
    p=argparse.ArgumentParser(description=__doc__)
    src=p.add_mutually_exclusive_group(required=True)
    src.add_argument('--bin',type=Path);src.add_argument('--game',type=Path)
    p.add_argument('--out',type=Path,required=True)
    a=p.parse_args()
    if a.bin: records=disc_records(a.bin)
    else: records=list(data_records(patch_overlay(a.game.read_bytes())))
    with a.out.open('xb') as f:f.write(ppf(records))
    print('Created',a.out,'verified full disc' if a.bin else 'DATA-ONLY, emulator test; original raw sector integrity unverified')


if __name__=='__main__':main()
