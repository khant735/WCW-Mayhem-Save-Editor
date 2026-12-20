"""Combine the user-tested USA retail DBGMNU V8E + R2 + R3 + R4.

Verify every stage against original executable bytes and its corresponding
undo. Default output is data-only for emulator use. With --bin, verify and
regenerate the EDC/ECC of each affected Mode 2 Form 1 sector once, producing
a separate fully sector-repaired pair. Never edit original input files.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from prepare_recomp import EXPECTED
from build_camera_hud_ppf import repair
from inspect_disc import Disc

STAGES = (
 ("Mayhem-USA-Camera-Debug-Menu-V8E", "dfcd0756da7d03a6a9609558c6f6556ebe6a4601c5a26af06175f1d2ec641dbe", "aa90c8befeac536c95548d49ec02894028da9b6b74418f7df1effb4084551c8e"),
 ("Mayhem-USA-Camera-Resident-R1-Test", "049cb8983307841874b687d91cf5782170889c485235007f37831b51d21d40c4", "3321f5a6ca1a2141aac04520e70037fc553842e42800f4808fc62460c0685c69"),
 ("Mayhem-USA-Camera-Resident-R2-P2-Test", "00011751c6ce8785ae2384976e73e4a53c7fef6dc87673bcebab974e1e391708", "65cda275cddbf6c669490776b7381ec99e7875a10a1bcf2ba3c7ca4720a173ff"),
 ("Mayhem-USA-Camera-Resident-R3-Preset-Editor", "5ff0f32ead416abacd98f851b2cd05f9991ebb57ee1688c5d45b7c162584190c", "b95220437b2c41b538c4c85455525d6317d8b4caf338b15d7a109e2ab30bad0d"),
 ("Mayhem-USA-Camera-Resident-R4-Preset-Lock", "0ed3f3008ebf0782b78b404deb743d36093dff33a437a9b1f18de45992cb6958", "4669bba39c7a01e7f736e1b84b8e1fc55ef3c9aab5b04e302e07868ee6beaa35"),
)
LBAS = {"SLUS_009.63":112332, "GAME.OVR":112962}
NAME = "Mayhem-USA-DBGMNU-R4-Standalone"

def sha(data):
    return hashlib.sha256(data).hexdigest()

def parse(data):
    if len(data)<56 or data[:6]!=b"PPF10\0":
        raise ValueError("expected PPF1")
    pos=56
    while pos<len(data):
        if pos+5>len(data): raise ValueError("truncated record")
        off,n=struct.unpack_from("<IB",data,pos)
        pos+=5
        if not n or pos+n>len(data): raise ValueError("bad record length")
        yield off,data[pos:pos+n]
        pos+=n

def locate(off,size,files):
    sec,within=divmod(off,2352)
    if not 24<=within or within+size>2072:
        raise ValueError("record outside sector data")
    for name,lba in LBAS.items():
        p=(sec-lba)*2048+within-24
        if 0<=p and p+size<=len(files[name]):
            return name,p
    raise ValueError(f"record outside verified file extents: {off:#x}")

def apply(files,patch):
    out={n:bytearray(d) for n,d in files.items()}
    for off,chunk in parse(patch):
        name,p=locate(off,len(chunk),out)
        out[name][p:p+len(chunk)]=chunk
    return {n:bytes(d) for n,d in out.items()}

def emit(changes,description):
    out=bytearray(b"PPF10\0"+description.encode("ascii").ljust(50,b" "))
    if len(out)!=56: raise ValueError("description too long")
    for off,data in changes:
        for i in range(0,len(data),255):
            c=data[i:i+255]
            out.extend(struct.pack("<IB",off+i,len(c))+c)
    return bytes(out)

def build(files,pairs,raw=None):
    for name,h in EXPECTED.items():
        if sha(files[name])!=h: raise ValueError(f"{name}: wrong retail revision")
    if len(pairs)!=len(STAGES): raise ValueError("wrong stage count")
    current=files
    touched={}
    for (label,h1,h2),(patch,undo) in zip(STAGES,pairs):
        if (sha(patch),sha(undo))!=(h1,h2):
            raise ValueError(f"{label}: stage hash mismatch")
        nxt=apply(current,patch)
        if apply(nxt,undo)!=current: raise ValueError(f"{label}: undo mismatch")
        for off,c in parse(patch):
            for i in range(len(c)):
                touched[off+i]=None
        current=nxt
    # Take final differing bytes, not the concatenation of overlapping records.
    diffs={}
    for off in sorted(touched):
        name,p=locate(off,1,files)
        a,b=files[name][p],current[name][p]
        if a!=b: diffs[off]=(a,b)
    # Optional integrity repair on the complete original raw sectors.
    if raw is not None:
        for sec in sorted({off//2352 for off in diffs}):
            base=sec*2352
            raw.seek(base);old=raw.read(2352)
            if repair(old)!=old: raise ValueError(f"invalid original sector {sec}")
            new=bytearray(old)
            for i in range(24,2072):
                if base+i in diffs:
                    a,b=diffs[base+i]
                    if old[i]!=a: raise ValueError("raw data mismatch")
                    new[i]=b
            new=repair(new)
            for i,(a,b) in enumerate(zip(old,new)):
                if a!=b: diffs[base+i]=(a,b)
    # Nonoverlapping ranges; split at raw-sector boundaries.
    fwd=[];rev=[]
    for off in sorted(diffs):
        a,b=diffs[off]
        if fwd and off==fwd[-1][0]+len(fwd[-1][1]) and off//2352==fwd[-1][0]//2352:
            fwd[-1][1].append(b);rev[-1][1].append(a)
        else:
            fwd.append((off,bytearray([b])));rev.append((off,bytearray([a])))
    suffix=" ECC" if raw is not None else " data-only"
    patch=emit(fwd,"Mayhem USA DBGMNU R4"+suffix)
    undo=emit(rev,"Mayhem USA DBGMNU R4 UNDO"+suffix)
    if raw is None:
        assert apply(files,patch)==current
        assert apply(current,undo)==files
        assert apply(current,patch)==current
    return patch,undo,current,diffs

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--stages",type=Path,required=True)
    p.add_argument("--v8e",type=Path,required=True)
    p.add_argument("--v8e-undo",type=Path,required=True)
    p.add_argument("--out",type=Path,required=True)
    g=p.add_mutually_exclusive_group(required=True)
    g.add_argument("--bin",type=Path)
    g.add_argument("--exe",type=Path)
    p.add_argument("--game",type=Path)
    p.add_argument("--fluff",type=Path)
    a=p.parse_args()
    pairs=[(a.v8e.read_bytes(),a.v8e_undo.read_bytes())]
    pairs.extend(((a.stages/(n+".ppf")).read_bytes(),(a.stages/(n+"-Undo.ppf")).read_bytes()) for n,_,_ in STAGES[1:])
    if a.bin:
        with a.bin.open("rb") as raw:
            disc=Disc(raw,a.bin.stat().st_size)
            entries={n:(l,s) for n,l,s in disc.root()}
            for name,lba in LBAS.items():
                if entries[name][0]!=lba: raise ValueError("wrong extent")
            files={n:disc.read(*entries[n]) for n in EXPECTED}
            patch,undo,_,diffs=build(files,pairs,raw)
    else:
        if not a.game or not a.fluff:p.error("--exe requires --game and --fluff")
        files={n:path.read_bytes() for n,path in zip(("SLUS_009.63","GAME.OVR","FLUFF.OVR"),(a.exe,a.game,a.fluff))}
        patch,undo,_,diffs=build(files,pairs)
    a.out.mkdir(parents=True,exist_ok=True)
    name=NAME+("-ECC" if a.bin else "")
    for n,d in ((name+".ppf",patch),(name+"-Undo.ppf",undo)):
        with (a.out/n).open("xb") as f:f.write(d)
        print(n,len(d),sha(d))
    print(len(diffs),"changed raw bytes; verified stage-by-stage undo")

if __name__=="__main__":main()
