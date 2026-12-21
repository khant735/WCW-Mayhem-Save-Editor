#!/usr/bin/env python3
"""Create an exact byte-difference PPF1 from a damaged BIN and a verified clean reference."""
import argparse
import hashlib
import os
import struct
from pathlib import Path
from build_cage_visual_probe import read_exe,verify_exe

CHUNK=1024*1024

def make(clean,damaged,out,validate=True):
    clean,damaged,out=map(Path,(clean,damaged,out))
    if clean.resolve()==damaged.resolve() or out.resolve() in (clean.resolve(),damaged.resolve()):
        raise ValueError("Use distinct input and output paths")
    size=clean.stat().st_size
    if size!=damaged.stat().st_size or size%2352 or not 0<size<=2**32:
        raise ValueError("Reference and damaged BIN must have identical raw-sector length within PPF1 range; PPF cannot resize a disc")
    if validate:verify_exe(read_exe(clean))
    if out.exists():raise FileExistsError(out)
    temp=out.with_name(out.name+".partial")
    count=records=0;hash_clean=hashlib.sha256()
    try:
        with clean.open("rb") as c,damaged.open("rb") as d,temp.open("xb") as p:
            p.write(b"PPF10\0"+b"Mayhem exact restore from clean reference".ljust(50,b" "))
            base=0
            while base<size:
                orig=c.read(CHUNK);bad=d.read(CHUNK)
                if not orig or len(orig)!=len(bad):raise ValueError("Input changed during comparison")
                hash_clean.update(orig)
                if orig!=bad:
                    i=0
                    while i<len(orig):
                        if orig[i]==bad[i]:i+=1;continue
                        start=i;i+=1
                        while i<len(orig) and i-start<255 and orig[i]!=bad[i]:i+=1
                        p.write(struct.pack("<IB",base+start,i-start));p.write(orig[start:i])
                        count+=i-start;records+=1
                base+=len(orig)
            if c.read(1) or d.read(1):raise ValueError("Input changed during comparison")
        # Independently read back generated records and hash the simulated repaired image.
        patched=hashlib.sha256()
        with damaged.open("rb") as d,temp.open("rb") as p:
            if p.read(56)[:6]!=b"PPF10\0":raise ValueError("Bad patch header")
            pos=0
            def hash_n(n):
                while n:
                    part=d.read(min(CHUNK,n))
                    if not part:raise ValueError("Truncated damaged image")
                    patched.update(part);n-=len(part)
            while True:
                header=p.read(5)
                if not header:break
                if len(header)!=5:raise ValueError("Truncated record")
                off,n=struct.unpack("<IB",header)
                if off<pos or not n or off+n>size:raise ValueError("Invalid record range")
                hash_n(off-pos)
                replacement=p.read(n)
                if len(replacement)!=n or len(d.read(n))!=n:raise ValueError("Truncated record payload")
                patched.update(replacement);pos=off+n
            hash_n(size-pos)
            if d.read(1):raise ValueError("Input grew")
        if patched.digest()!=hash_clean.digest():
            raise ValueError("Simulated restored SHA-256 does not match clean reference")
        os.rename(temp,out)
    except BaseException:
        # Leave a partial file for diagnosis; never publish it as a completed PPF.
        # A pre-existing partial file is not overwritten (open('xb')).
        raise
    print("Changed bytes:",count,"PPF records:",records)
    print("Clean and simulated restored SHA-256:",hash_clean.hexdigest())
    return count,hash_clean.hexdigest()

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--clean-bin",type=Path,required=True);p.add_argument("--damaged-bin",type=Path,required=True)
    p.add_argument("--out",type=Path,required=True);a=p.parse_args()
    make(a.clean_bin,a.damaged_bin,a.out)
