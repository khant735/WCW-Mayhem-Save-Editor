"""USA Mayhem V7: full HUD with initialized task-local stack state; no executable RAM stores."""
import argparse
import hashlib
import struct
from pathlib import Path
from build_camera_hud_ppf import BASE, LBA, repair
from inspect_disc import Disc
from prepare_recomp import EXPECTED

START = 0x800B5610
END = 0x800B56F0
HOOK = 0x800B5B60
RESUME = 0x800B5C5C
BODY = START + 8
FRAME = 0x800B3308
INIT = 0x800B3424
STATE = 872  # new byte in eight-byte extension to original 872-byte task frame
FORMAT = END - 20
REG = {name: i for i, name in enumerate(
    "z at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra".split())}
DRAW = 0x80040D04
SPRINTF = 0x8005D640

class Asm:
    def __init__(self):
        self.words=[]; self.labels={"end":RESUME}; self.fixups=[]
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
    # Skip the old momentum path; run once after the normal HUD has drawn.
    j(END); n()
    i(15,'t0','z',0x800a)
    i(35,'t5','t0',0xe988); i(36,'t4','sp',STATE)
    i(9,'t2','z',1); r(33,'t6','t4','z')
    b(4,'t5','z','release'); n()
    b(5,'t5','t2','cancel'); i(12,'t2','t4',4)
    b(5,'t2','z','display'); n()
    b(4,'z','z','display'); i(13,'t4','t4',6)
    a.label('release'); r(2,'t2','z','t4',1); r(38,'t4','t4','t2')
    a.label('cancel'); i(12,'t4','t4',1)
    i(12,'t2','t5',1); r(0,'t2','z','t2',2); r(37,'t4','t4','t2')
    a.label('display'); b(4,'t4','t6','draw'); n(); i(40,'t4','sp',STATE)
    a.label('draw'); i(12,'t4','t4',1)
    b(4,'t4','z','end'); i(15,'t1','z',0x8009)
    i(35,'t1','t1',0x83c8); i(36,'a2','t0',0x9df2)
    b(4,'t1','z','end'); n()
    i(9,'sp','sp',-64); i(9,'a0','sp',32)
    i(33,'a3','t1',0x24); i(33,'t0','t1',0x26); i(33,'t2','t1',0x28)
    i(43,'t0','sp',16); i(43,'t2','sp',20)
    i(15,'a1','z',0x800b)
    j(SPRINTF,True); i(9,'a1','a1',FORMAT)
    i(9,'a0','sp',32); i(9,'a1','z',12)
    j(DRAW,True); i(9,'a2','z',48)
    j(RESUME); i(9,'sp','sp',64)
    code=a.bytes()
    assert len(code)<=FORMAT-START, len(code)
    data=b'P%d X%d Y%d Z%d\0'
    assert len(data)<=END-FORMAT
    return (code.ljust(FORMAT-START,b'\0')+data).ljust(END-START,b'\0')

def patch_overlay(data):
    if hashlib.sha256(data).hexdigest()!=EXPECTED['GAME.OVR']:
        raise ValueError('GAME.OVR is not the unpatched verified USA revision')
    out=bytearray(data)
    assert struct.unpack_from('<II',out,HOOK-BASE)==(0x0802D717,0)
    assert struct.unpack_from('<I',out,FRAME-BASE)[0]==0x27BDFC98
    assert struct.unpack_from('<I',out,INIT-BASE)[0]==0
    struct.pack_into('<I',out,FRAME-BASE,0x27BDFC90)  # -880
    struct.pack_into('<I',out,INIT-BASE,0xA3A00368)  # sb zero,872(sp), independent of preceding load
    out[START-BASE:END-BASE]=program()
    out[HOOK-BASE:HOOK-BASE+8]=hook()
    return bytes(out)

def hook():
    return struct.pack('<II',0x08000000 | ((BODY>>2)&0x3ffffff),0)

def data_records(new,lba=LBA):
    for lo,hi in ((FRAME-BASE,FRAME-BASE+4),(INIT-BASE,INIT-BASE+4),(START-BASE,END-BASE),(HOOK-BASE,HOOK-BASE+8)):
        while lo<hi:
            sector=lo//2048; end=min(hi,(sector+1)*2048)
            yield (lba+sector)*2352+24+lo%2048,new[lo:end]
            lo=end

def ppf(records):
    result=bytearray(b'PPF10\0'+b'Mayhem USA SELECT Camera HUD V7 (stack-state test)'.ljust(50,b' '))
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
    p.add_argument('--out',type=Path,required=True); p.add_argument('--undo',type=Path); a=p.parse_args()
    records=disc_records(a.bin) if a.bin else list(data_records(patch_overlay(a.game.read_bytes())))
    with a.out.open('xb') as f: f.write(ppf(records))
    if a.undo:
        if a.bin:
            with a.bin.open('rb') as f:
                original=[]
                for offset,data in records:
                    f.seek(offset); original.append((offset,f.read(len(data))))
        else:
            original=list(data_records(a.game.read_bytes()))
        with a.undo.open('xb') as f: f.write(ppf(original))
    print('Created',a.out,'verified full disc' if a.bin else 'DATA-ONLY emulator test; raw disc sector integrity unverified')

if __name__=='__main__': main()
