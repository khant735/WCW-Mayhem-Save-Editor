"""USA retail V8B: native pause task camera menu with Basic HUD toggle.

Experimental integration test, not a full camera editor. The old momentum
display is retired, stamina guards are compacted but their decisions and body
are retained. Uses stock one-frame input counters
in task 9 and the stock suspend/resume lifecycle, not the HUD task.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from build_camera_select_v4_ppf import Asm as OriginalAsm, HOOK, RESUME, DRAW, SPRINTF
from build_camera_hud_ppf import BASE, LBA, repair
from inspect_disc import Disc
from prepare_recomp import EXPECTED

START=0x800B560C
END=0x800B5708
STAMINA_BODY=0x800B573C
STAMINA_SKIP=0x800B579C
FONT_PTR=0x800A16AC

class Asm(OriginalAsm):
    def label(self,n): self.labels[n]=START+4*len(self.words)

GATE=0x800D6C34
GATE_END=0x800D6C98
NORMAL=GATE_END
NATIVE_CHECK=0x800D6D50
CLEANUP=0x800D6DDC
TITLE=0x800114AC  # original "WCW Camera Note", read-only
FMT=END-20
STATE=END-4

def encode(a,base):
    # Asm's normal origin is the momentum region. Fix branch addresses for
    # the original pause gate separately.
    for k,label in a.fixups:
        delta=a.labels[label]-(base+4*k+4)
        if delta%4 or not -131072<=delta<131072:
            raise ValueError(f'branch out of range {label} {delta}')
        a.words[k]|=(delta//4)&65535
    return struct.pack('<'+'I'*len(a.words),*a.words)

def program():
    a=Asm(); i,r,b,j,n=a.i,a.r,a.branch,a.jump,a.nop
    j(END); n()
    a.label('probe')
    # Gate loaded physical port-1 raw mask; reject chords.
    b(4,'t0','s5','open'); n()
    j(NORMAL); n()
    a.label('open')
    j(0x8002CEA4,True); i(40,'s5','s6',0xd16c)
    a.label('menu')
    # Native font context is per task; restore exact original blue byte
    # before yield. s4 and s0 are dead on custom cleanup/next native poll.
    i(35,'s4','s6',0x16ac); i(15,'a0','z',TITLE>>16)
    i(36,'s0','s4',10); i(9,'a0','a0',TITLE)
    i(40,'z','s4',10); i(9,'a1','z',12)
    j(DRAW,True); i(9,'a2','z',80)
    i(40,'s0','s4',10)
    j(0x80088130,True); i(9,'a0','z',1)
    i(15,'t2','z',0x800b)
    i(35,'t0','s6',0xe580); i(35,'t1','s6',0xe5b0)
    b(4,'t0','s5','close'); i(36,'t3','t2',STATE)
    b(5,'t1','s5','menu'); i(14,'t3','t3',1)
    j(a.labels['menu']); i(40,'t3','t2',STATE)
    a.label('close')
    j(CLEANUP); n()
    a.label('hud')
    i(15,'t0','z',0x800b);i(36,'v0','t0',STATE); i(15,'t1','z',0x8009)
    b(4,'v0','z','end');i(35,'t1','t1',0x83c8)
    i(15,'t0','z',0x800a);b(4,'t1','z','end');i(36,'a2','t0',0x9df2)
    i(35,'s0','t0',0x16ac);i(9,'sp','sp',-64);i(9,'a0','sp',32)
    i(33,'a3','t1',0x24);i(33,'t0','t1',0x26);i(33,'t2','t1',0x28)
    i(43,'t0','sp',16);i(43,'t2','sp',20);i(15,'a1','z',0x800b)
    j(SPRINTF,True);i(9,'a1','a1',FMT)
    i(36,'s1','s0',8);i(9,'a0','sp',32)
    i(40,'z','s0',8);i(9,'a1','z',12);j(DRAW,True);i(9,'a2','z',48)
    i(40,'s1','s0',8)
    j(RESUME);i(9,'sp','sp',64)
    data=encode(a,START)
    assert len(data)<=FMT-START,(len(data),FMT-START)
    data=(data.ljust(FMT-START,b'\0')+b'P%d X%d Y%d Z%d\0').ljust(END-START,b'\0')
    assert len(data)==END-START
    return data,a.labels

def stamina_gate():
    # Compact stock stamina gates; preserve t4 base on the body path and exact body/skip
    # decisions. Only retired momentum branches formerly targeted this prefix.
    a=Asm(); i,r,b,j,n=a.i,a.r,a.branch,a.jump,a.nop
    a.labels.update(body=STAMINA_BODY,skip=STAMINA_SKIP)
    i(15,'t4','z',0x800a);i(35,'v0','t4',0xcfb4)
    i(36,'t0','sp',0x308);i(12,'v0','v0',0x2000)
    b(4,'v0','z','skip');i(15,'t1','z',0x800d)
    b(5,'t0','z','skip');i(35,'v0','t1',0x72e4)
    i(35,'t0','t1',0x71c4)
    b(5,'v0','z','body');i(9,'t4','t4',0xc460)
    b(4,'t0','z','skip');n()
    assert END+len(a.words)*4==STAMINA_BODY
    return encode(a,END)

def gate(probe):
    a=Asm(); i,r,b,j,n=a.i,a.r,a.branch,a.jump,a.nop
    a.labels.update(native=NATIVE_CHECK,normal=NORMAL)
    def label(name): a.labels[name]=GATE+4*len(a.words)
    # Same four stock gates, with safe independent loads in delay slots.
    i(36,'v0','s7',15); i(35,'v1','s7',0xb54)
    b(5,'v0','z','native'); i(15,'t0','z',1)
    r(36,'v0','v1','t0'); b(5,'v0','z','native'); i(33,'v0','s6',0xac20)
    n(); b(7,'v0','z','native'); i(33,'v0','s6',0xc3e0)
    i(15,'v1','z',0x800d); b(1,'v0','z','select'); i(35,'v0','v1',0x71c4)
    n(); b(5,'v0','z','native'); n()
    j(0x800D4FB0,True); n(); j(NATIVE_CHECK); n()
    label('select')
    i(35,'v0','s6',0xe580); n(); b(5,'v0','s5','normal'); i(35,'t0','s6',0xe988)
    j(probe)
    # Last j uses original 800D6C98 instruction as its delay slot,
    # which only copies fp into v0. On stock path it remains intact.
    assert GATE+4*len(a.words)==GATE_END
    return encode(a,GATE)

def patch_overlay(data):
    if hashlib.sha256(data).hexdigest()!=EXPECTED['GAME.OVR']:
        raise ValueError('not unpatched USA retail GAME.OVR')
    assert struct.unpack_from('<II',data,HOOK-BASE)==(0x0802D717,0)
    assert struct.unpack_from('<I',data,GATE_END-BASE)[0]==0x03C01021
    code,labels=program()
    result=bytearray(data)
    result[START-BASE:END-BASE]=code
    result[END-BASE:STAMINA_BODY-BASE]=stamina_gate()
    result[GATE-BASE:GATE_END-BASE]=gate(labels['probe'])
    struct.pack_into('<II',result,HOOK-BASE,0x08000000|((labels['hud']>>2)&0x3ffffff),0)
    return bytes(result)

def data_records(new,lba=LBA):
    for lo,hi in ((START-BASE,STAMINA_BODY-BASE),(HOOK-BASE,HOOK-BASE+8),(GATE-BASE,GATE_END-BASE)):
        while lo<hi:
            sector=lo//2048; end=min(hi,(sector+1)*2048)
            yield (lba+sector)*2352+24+lo%2048,new[lo:end]
            lo=end

def ppf(records):
    result=bytearray(b'PPF10\0'+b'Mayhem USA V8B Camera Debug Menu TEST'.ljust(50,b' '))
    for offset,data in records:
        for i in range(0,len(data),255):
            chunk=data[i:i+255]
            result.extend(struct.pack('<IB',offset+i,len(chunk))+chunk)
    return bytes(result)

def disc_records(path):
    with path.open('rb') as f:
        disc=Disc(f,path.stat().st_size)
        entries={name:(lba,size) for name,lba,size in disc.root()}
        for name in EXPECTED:
            if hashlib.sha256(disc.read(*entries[name])).hexdigest()!=EXPECTED[name]:
                raise ValueError(name+' does not match unpatched retail revision')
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
            fixed=repair(updated); assert repair(fixed)==fixed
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
    src.add_argument('--bin',type=Path);src.add_argument('--game',type=Path)
    p.add_argument('--out',type=Path,required=True);p.add_argument('--undo',type=Path,required=True)
    a=p.parse_args()
    if a.bin:
        rec=disc_records(a.bin)
        with a.bin.open('rb') as f:
            original=[]
            for offset,data in rec:
                f.seek(offset);original.append((offset,f.read(len(data))))
    else:
        old=a.game.read_bytes();rec=list(data_records(patch_overlay(old)));original=list(data_records(old))
    with a.out.open('xb') as f:f.write(ppf(rec))
    with a.undo.open('xb') as f:f.write(ppf(original))
    print('Full sector repair' if a.bin else 'Extracted overlay verified; data-only PPF, no disc EDC/ECC repair.')

if __name__=='__main__':main()
