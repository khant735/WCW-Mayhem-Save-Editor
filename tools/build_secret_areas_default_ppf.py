"""USA Mayhem: set the original FLUFF.OVR menu settings default bits 0/2.
This one-byte disc edit does not write gameplay RAM, modify GAME.OVR,
or replace menu restrictions. In-game persistence still requires testing.
"""
import argparse
import hashlib
from pathlib import Path
import struct
from build_camera_hud_ppf import repair
from inspect_disc import Disc
from prepare_recomp import BASE, EXPECTED

LBA=112808
OFFSET=0x800E5990-BASE
POINTER=0x800E7CDC-BASE
OLD=0x00040020
NEW=OLD|5
RAW=(LBA+OFFSET//2048)*2352+24+OFFSET%2048

def patch_overlay(data):
    if hashlib.sha256(data).hexdigest()!=EXPECTED["FLUFF.OVR"]:
        raise ValueError("not verified USA FLUFF.OVR")
    assert struct.unpack_from("<I",data,POINTER)[0]==0x800E5898
    assert struct.unpack_from("<I",data,OFFSET)[0]==OLD
    result=bytearray(data)
    struct.pack_into("<I",result,OFFSET,NEW)
    assert sum(a!=b for a,b in zip(data,result))==1
    return bytes(result)

def ppf(records,label):
    desc=label.encode("ascii")
    assert len(desc)<=50
    out=bytearray(b"PPF10\0"+desc.ljust(50,b" "))
    for offset, data in records:
        for i in range(0,len(data),255):
            c=data[i:i+255]
            out.extend(struct.pack("<IB",offset+i,len(c))+c)
    return bytes(out)

def records_for_disc(path):
    with path.open("rb") as f:
        disc=Disc(f,path.stat().st_size)
        entries={name:(lba,size) for name,lba,size in disc.root()}
        for name,hash_ in EXPECTED.items():
            if hashlib.sha256(disc.read(*entries[name])).hexdigest()!=hash_:
                raise ValueError(f"{name} is not the unmodified retail revision")
        lba,size=entries["FLUFF.OVR"]
        assert lba==LBA
        patch_overlay(disc.read(lba,size))
        start=RAW//2352*2352
        f.seek(start); old=f.read(2352)
        if repair(old)!=old:raise ValueError("original sector integrity invalid")
        updated=bytearray(old); updated[RAW-start]=NEW&255
        fixed=repair(updated)
        assert repair(fixed)==fixed
        forward=[]; undo=[]; i=0
        while i<2352:
            if old[i]==fixed[i]:i+=1;continue
            j=i+1
            while j<2352 and old[j]!=fixed[j]:j+=1
            forward.append((start+i,fixed[i:j]))
            undo.append((start+i,old[i:j]))
            i=j
        return forward,undo

def main():
    p=argparse.ArgumentParser(description=__doc__)
    src=p.add_mutually_exclusive_group(required=True)
    src.add_argument("--bin",type=Path);src.add_argument("--fluff",type=Path)
    p.add_argument("--out",type=Path,required=True)
    p.add_argument("--undo",type=Path,required=True)
    a=p.parse_args()
    if a.bin:forward,undo=records_for_disc(a.bin)
    else:
        patch_overlay(a.fluff.read_bytes())
        forward=[(RAW,bytes([NEW&255]))];undo=[(RAW,bytes([OLD&255]))]
    with a.out.open("xb") as f:f.write(ppf(forward,"Mayhem USA Secret Areas default (test)"))
    with a.undo.open("xb") as f:f.write(ppf(undo,"Mayhem USA Secret Areas default undo"))
    print(f"Created patches: raw offset {RAW}, {'parity repaired' if a.bin else 'data-only emulator test'}")
if __name__=="__main__":main()
