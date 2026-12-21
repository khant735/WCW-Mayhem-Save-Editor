#!/usr/bin/env python3
"""Build a USA retail master-restore PPF from published patches and verified originals."""
import argparse
import collections
import csv
import hashlib
import io
import struct
import zipfile
from pathlib import Path

HASHES={
    "SLUS_009.63":"967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a",
    "GAME.OVR":"9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7",
    "FLUFF.OVR":"d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426",
}
NAME="Mayhem-USA-Master-Restore-Original.ppf"
SECTOR=2352
PACKAGES=("Mayhem_Arena_V6_PPF.zip","Mayhem_Meng_Tokyo_Magnum_PPF.zip")

def parse(data):
    if data[:6]!=b"PPF10\0":raise ValueError("Only data-record PPF1 supported")
    out={};i=56
    while i<len(data):
        if i+5>len(data):raise ValueError("Truncated PPF header")
        a,n=struct.unpack_from("<IB",data,i)
        if not n or i+5+n>len(data):raise ValueError("Truncated PPF record")
        for k,v in enumerate(data[i+5:i+5+n],a):
            if k in out and out[k]!=v:raise ValueError("Conflicting writes in one PPF")
            out[k]=v
        i+=5+n
    return out

def emit(mapping):
    out=bytearray(b"PPF10\0"+b"Mayhem USA restore all known patch bytes".ljust(50,b" "))
    keys=sorted(mapping);i=0
    while i<len(keys):
        a=keys[i];n=1
        while i+n<len(keys) and n<255 and keys[i+n]==a+n and a%SECTOR+n<SECTOR:n+=1
        out.extend(struct.pack("<IB",a,n));out.extend(mapping[a+j] for j in range(n));i+=n
    return bytes(out)

def load_patches(repo):
    ppfs={}
    for p in sorted((repo/"patches").glob("*.ppf")):
        if p.name!=NAME:ppfs[p.name]=parse(p.read_bytes())
    for name in PACKAGES:
        with zipfile.ZipFile(repo/name) as z:
            for item in z.infolist():
                if item.filename.lower().endswith(".ppf"):
                    key=Path(item.filename).name
                    if key in ppfs:raise ValueError("Duplicate patch name")
                    ppfs[key]=parse(z.read(item))
    return ppfs

def restore(po,root_csv,index_csv,originals):
    for name,sha in HASHES.items():
        if hashlib.sha256(originals[name]).hexdigest()!=sha:raise ValueError(f"Wrong original {name}")
    root=list(csv.DictReader(io.StringIO(root_csv)))
    rows=list(csv.DictReader(io.StringIO(index_csv)))
    dirs={}
    for name in ("DATA.BIG","MOTEX.BIG"):
        entries=[r for r in rows if r["path"].startswith(name+"/") and r["path"].count("/")==1]
        if not entries:raise ValueError("Missing BIGF directory")
        dirs[name]=bytes(16)+b"".join(struct.pack(">II",int(r["parent_offset"]),int(r["size"]))
                                     +r["path"].split("/")[1].encode("ascii")+b"\0" for r in entries)
    undo=collections.defaultdict(list);union=set()
    forward={}
    for name,p in po.items():
        union.update(p)
        if "undo" in name.lower():
            for a,v in p.items():undo[a].append((name,v))
        else:forward[name]=p
    if union-set(undo):raise ValueError("Missing undo coverage for one or more source patches")
    restored={};counts=collections.Counter();bad=collections.Counter()
    conflicts=sum(len({v for _,v in entries})>1 for entries in undo.values())
    for addr in sorted(union):
        lba,within=divmod(addr,SECTOR);value=None
        if 24<=within<2072:
            for row in root:
                name=row["filename"]
                off=(lba-int(row["lba"]))*2048+within-24
                if not 0<=off<int(row["exact_iso_bytes"]):continue
                if name in originals:
                    value=originals[name][off];counts[name]+=1
                    for source,v in undo[addr]:
                        if v!=value:bad[source]+=1
                elif name in dirs:
                    if not 16<=off<len(dirs[name]):raise ValueError(f"Non-directory byte {name}:{off}")
                    value=dirs[name][off];counts[name]+=1
                    if any(v!=value for _,v in undo[addr]):raise ValueError(f"BIGF directory mismatch {name}:{off}")
                break
            if value is None:raise ValueError(f"Unverified data byte {addr:#x}")
        elif 2072<=within<2352:
            # Older arena/roster PPFs explicitly store original EDC/ECC bytes.
            # Require agreement everywhere; not independently raw-disc verified.
            values={v for _,v in undo[addr]}
            if len(values)!=1:raise ValueError(f"Conflicting raw-sector integrity byte {addr:#x}")
            value=values.pop();counts["published EDC/ECC undo"]+=1
        else:raise ValueError(f"Unexpected sector header write {addr:#x}")
        restored[addr]=value
    data=emit(restored)
    assert parse(data)==restored
    # Every possible order of these writes is covered by the same union.
    # Exercise each source independently plus mixed forward/undo sequences.
    for patch in po.values():
        state=restored.copy();state.update(patch);state.update(parse(data));assert state==restored
    for order in (list(po),list(reversed(po))):
        state=restored.copy()
        for name in order:state.update(po[name])
        state.update(parse(data));assert state==restored
    print("Forward patches:",len(forward),"undo patches:",len(po)-len(forward))
    print("Restored byte classes:",dict(counts),"total:",len(restored))
    print("Conflicting old undo addresses:",conflicts,"undo disagreements with original executable:",dict(bad))
    print("Verified all known forward and undo patch ranges, including mixed application orders.")
    return data

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--repo",type=Path,default=Path(__file__).resolve().parents[1])
    p.add_argument("--exe",type=Path,required=True);p.add_argument("--game",type=Path,required=True);p.add_argument("--fluff",type=Path,required=True)
    p.add_argument("--out",type=Path,required=True)
    a=p.parse_args()
    originals={k:v.read_bytes() for k,v in zip(HASHES,(a.exe,a.game,a.fluff))}
    index=a.repo/"resources/disc-index"
    patch=restore(load_patches(a.repo),(index/"root_verified.csv").read_text(),
                  (index/"bigf_members.csv").read_text(),originals)
    a.out.mkdir(parents=True,exist_ok=True);path=a.out/NAME;path.write_bytes(patch)
    print(path,len(patch),hashlib.sha256(patch).hexdigest())
if __name__=="__main__":main()
