"""USA Mayhem experimental SELECT-only camera HUD, stage 3.

Replaces only the original momentum HUD gate/body; retains stamina and does
not write the native controller or camera state. SELECT toggles on release,
only if observed alone and no other button is observed during the hold.
Tracks a held/blocked bit instead of depending on a first-poll counter.
GAME overlay reload initializes the private state byte. This is NOT yet a
writable camera editor or an emulator-validated patch.

--bin verifies original executables and raw sector integrity, then repairs
EDC/ECC; --game emits a data-only emulator test PPF for the indexed USA disc.
Never apply to a previously patched disc; use the original USA revision.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from build_camera_hud_ppf import BASE, LBA, repair
from inspect_disc import Disc
from prepare_recomp import EXPECTED

START = 0x800B5610
END = 0x800B56F0
STATE = END - 4
FORMAT = END - 20
REG = {name: i for i, name in enumerate(
    "z at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra".split())}
DRAW = 0x80040D04
SPRINTF = 0x8005D640

class Asm:
    def __init__(self):
        self.words=[]; self.labels={"end":END}; self.fixups=[]
    def emit(self,w): self.words.append(w)
    def i(self,op,rt,rs,imm):
        self.emit(op<<26 | REG[rs]<<21 | REG[rt]<<16 | (imm&65535))
    def r(self,fn,rd,rs,rt,sh=0):
        self.emit(REG[rs]<<21 | REG[rt]<<16 | REG[rd]<<11 | sh<<6 | fn)
    def label(self,n): self.labels[n]=START+4*len(self.words)
    def branch(self,op,rs,rt,n):
        self.fixups.append((len(self.words),n)); self.i(op,rt,rs,0)
    def jump(self,addr,call=False): self.emit((3 if call else 2)<<26 | ((addr>>2)&0x3ffffff))
    def nop(self): self.emit(0)
    def bytes(self):
        for i,n in self.fixups:
            delta=self.labels[n]-(START+4*i+4)
            assert delta%4==0 and -131072<=delta<131072
            self.words[i]|=(delta//4)&65535
        return struct.pack('<'+'I'*len(self.words),*self.words)

def program():
    a=Asm(); i,r,b,j,n=a.i,a.r,a.branch,a.jump,a.nop
    # Original first-player draw path only. Hidden HUD or no valid player pad
    # disables/clears the private state. t4 is reloaded at the native END.
    b(5,'s2','z','end'); i(15,'t0','z',0x800a)
    i(33,'t1','t0',0xcc7c); i(15,'t3','z',0x800b)
    i(36,'t2','sp',0x308); i(11,'t4','t1',8)
    b(4,'t4','z','reset'); i(36,'t4','t3',STATE)
    b(5,'t2','z','reset'); r(0,'t2','z','t1',2)
    # Raw indexed button bits, not the mutable wrestler input word.
    # State bit 0 = HUD; bit 1 = eligible press; bit 2 = SELECT held.
    # Do NOT depend on the HUD seeing SELECT held-count == 1: the
    # controller can be polled faster than the HUD is drawn.
    r(33,'t2','t0','t2'); i(35,'t5','t2',0xe988)
    i(9,'t2','z',1)  # load-delay separation
    b(4,'t5','z','release'); n()
    b(5,'t5','t2','cancel'); i(12,'t2','t4',4)
    b(5,'t2','z','display'); n()
    b(4,'z','z','display'); i(13,'t4','t4',6)
    a.label('release'); r(2,'t2','z','t4',1); r(38,'t4','t4','t2')
    a.label('cancel'); i(12,'t4','t4',1)
    i(12,'t2','t5',1); r(0,'t2','z','t2',2); r(37,'t4','t4','t2')
    a.label('display'); i(40,'t4','t3',STATE); i(12,'t4','t4',1)
    b(4,'t4','z','end'); i(15,'t1','z',0x8009)
    i(35,'t1','t1',0x83c8); i(36,'a2','t0',0x9df2)
    b(4,'t1','z','end'); i(9,'a0','sp',32)
    i(33,'a3','t1',0x24); i(33,'t0','t1',0x26); i(33,'t2','t1',0x28)
    i(43,'t0','sp',16); i(43,'t2','sp',20)
    i(15,'a1','z',0x800b)
    j(SPRINTF,True); i(9,'a1','a1',FORMAT)
    i(9,'a0','sp',32); i(9,'a1','z',12)
    j(DRAW,True); i(9,'a2','z',48)
    j(END); n()
    a.label('reset'); j(END); i(40,'z','t3',STATE)
    code=a.bytes()
    assert len(code)<=FORMAT-START, len(code)
    data=b'P%d X%d Y%d Z%d\0'
    assert len(data)<=STATE-FORMAT
    return (code.ljust(FORMAT-START,b'\0')+data).ljust(END-START,b'\0')

def patch_overlay(data):
    if hashlib.sha256(data).hexdigest()!=EXPECTED['GAME.OVR']:
        raise ValueError('GAME.OVR is not the unpatched verified USA revision')
    lo,hi=START-BASE,END-BASE
    return data[:lo]+program()+data[hi:]

def data_records(new,lba=LBA):
    lo,hi=START-BASE,END-BASE
    while lo<hi:
        sector=lo//2048; end=min(hi,(sector+1)*2048)
        yield (lba+sector)*2352+24+lo%2048,new[lo:end]
        lo=end

def ppf(records):
    result=bytearray(b'PPF10\0'+b'Mayhem USA SELECT Camera HUD V3 (experimental)'.ljust(50,b' '))
    for offset,data in records:
        for i in range(0,len(data),255):
            chunk=data[i:i+255]; result.extend(struct.pack('<IB',offset+i,len(chunk))+chunk)
    return bytes(result)

def disc_records(path):
    with path.open('rb') as f:
        disc=Disc(f,path.stat().st_size)
        entries={name:(lba,size) for name,lba,size in disc.root()}
        for name in EXPECTED:
            if hashlib.sha256(disc.read(*entries[name])).hexdigest()!=EXPECTED[name]:
                raise ValueError(name+' does not match the unpatched retail revision')
        lba,size=entries['GAME.OVR']
        if lba!=LBA: raise ValueError('unexpected GAME.OVR extent')
        new=patch_overlay(disc.read(lba,size))
        sectors={}
        for offset,data in data_records(new,lba):
            start=offset//2352*2352
            if start not in sectors:
                f.seek(start); old=f.read(2352)
                if repair(old)!=old: raise ValueError('original sector integrity failed')
                sectors[start]=(old,bytearray(old))
            old,updated=sectors[start]; idx=offset-start
            updated[idx:idx+len(data)]=data
        records=[]
        for start,(old,updated) in sectors.items():
            fixed=repair(updated)
            assert repair(fixed)==fixed
            k=0
            while k<2352:
                if old[k]==fixed[k]: k+=1; continue
                end=k+1
                while end<2352 and old[end]!=fixed[end]: end+=1
                records.append((start+k,fixed[k:end])); k=end
        return records

def main():
    p=argparse.ArgumentParser(description=__doc__)
    src=p.add_mutually_exclusive_group(required=True)
    src.add_argument('--bin',type=Path); src.add_argument('--game',type=Path)
    p.add_argument('--out',type=Path,required=True); a=p.parse_args()
    records=disc_records(a.bin) if a.bin else list(data_records(patch_overlay(a.game.read_bytes())))
    with a.out.open('xb') as f: f.write(ppf(records))
    print('Created',a.out,'verified full disc' if a.bin else 'DATA-ONLY emulator test; raw disc sector integrity unverified')

if __name__=='__main__': main()
