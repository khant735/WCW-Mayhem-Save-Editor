#!/usr/bin/env python3
"""Bounded retail CAW compositor audit from locally supplied original files.

Run only the identified retail appearance and pixel routines with archive I/O
and decompression hooks. Report operations, dimensions, and hashes, not images.
No disc data is distributed or modified. The GPU is not emulated.
"""
import argparse, hashlib, json, struct, zlib
from pathlib import Path
from mayhem_caw_tables import *
from trace_caw_local import Trace, signed
from audit_caw_archives import members, records, key, decoded

# Work buffers and synthetic file directory storage. Non-overlapping in PS1 RAM.
A,B,C,COMP,BASE_REC,DIR = [0x80160000+i*0x8000 for i in range(6)]
PIXEL_OPS={0x80056470:'intersect',0x800564f4:'overlay',0x80056544:'copy',
           0x800565b8:'copy_rect',0x8005666c:'clear_rows',0x80056834:'mirror',
           0x800568dc:'mask_restore',0x80056960:'mask_clear'}
def sources(path):
    return {n.lower():[(key(k),r) for k,_,r,*_ in records(b)]
            for n,_,b in members(path.read_bytes()) if b[:4]==b'SHPP'}

class Compositor:
    def __init__(self,t,packages,base,group):
        self.t=t;self.group=group;self.layers=[];self.ops=[]
        self.pkg=packages.get(ARCHIVES[group],[]);self.base=packages.get(base,[])
        self.basename=base;self.active=None;self.buffers={}
        t.extra_ranges=[(0x80056470,0x8005724c)]
        t.instruction_budget=3000000
        for addr,value in [(0x800a6c20,A),(0x800a6c24,B),(0x800a6c28,C),
                           (0x800a6c5c,1),(0x800a6c98,COMP),(0x8008c87c,0),
                           (0x800a6c30+group*4,DIR),(0x800a6c68+group*4,DIR+0x1000)]:
            t.w(addr,4,value)
        t.w(0x8009ea70+group,1,0)  # route group through compositor, no VRAM upload
        for i,(_,r) in enumerate(self.pkg):
            t.w(DIR+16+i*8+4,4,i+1)
            t.w(DIR+0x1000+2*i,2,len(r))
        for ptr in (A,B,C,COMP,BASE_REC):
            t.put(ptr,bytes(0x8000))
        t.native_hooks.update({0x800150fc:lambda r:None,0x8005d640:self.fmt,
            0x8006a79c:self.open,0x8006a814:self.read,0x8006a874:lambda r:None,
            0x80055dc0:self.lookup,0x80072be0:self.base_lookup,0x800569d4:self.decode})
        t.observer=self.observe
    def fmt(self,r):
        if self.t.string(r[5])!=b'%s%s%s':
            fmt=self.t.string(r[5]);first=self.t.string(r[6]);num=r[7]
            if fmt==b'%s%c%s':out=first+bytes([num])+self.t.string(self.t.r(r[29]+16))
            elif fmt==b'%s%d%s':out=first+str(num).encode()+self.t.string(self.t.r(r[29]+16))
            elif fmt==b'%s%d':out=first+str(num).encode()
            else:raise ValueError(f'format {fmt!r}')
        else:out=self.t.string(r[6])+self.t.string(r[7])+self.t.string(self.t.r(r[29]+16))
        self.t.put(r[4],out+b'\0');r[2]=len(out)
    def open(self,r):
        self.t.w(r[7],4,1);r[2]=1
    def lookup(self,r):
        k=key(self.t.string(r[5]).decode('ascii'))
        hits=[i for i,(n,_) in enumerate(self.pkg) if n==k]
        if len(hits)>1:raise ValueError(f'ambiguous {k}')
        r[2]=hits[0] if hits else 0xffffffff
    def base_lookup(self,r):
        k=key(self.t.string(r[5]).decode('ascii'))
        hits=[rec for n,rec in self.base if n==k]
        if len(hits)>1:raise ValueError(f'ambiguous base {k}')
        if hits:
            self.t.put(BASE_REC,hits[0]);self.active=(self.basename,k,hits[0]);r[2]=BASE_REC
        else:r[2]=0
    def read(self,r):
        if not 1<=r[5]<=len(self.pkg):raise ValueError(f'bad file offset {r[5]}')
        k,rec=self.pkg[r[5]-1]
        self.t.put(r[6],rec);self.active=(ARCHIVES[self.group],k,rec);r[2]=len(rec)
    def decode(self,r):
        assert self.active is not None
        package,k,rec=self.active;w,h,idx,_=decoded(rec)
        assert len(idx)==w*h and w*h<0x7ff0
        hdr=bytearray(rec[:16]);hdr[:4]=((len(idx)+16)*256+0x41).to_bytes(4,'little')
        self.t.put(r[4],hdr+idx)
        self.buffers[r[4]]=k
        self.ops.append({'op':'load','dst':self.buf(r[4]),'package':package,'key':k,'w':w,'h':h})
    def buf(self,p):
        if p in (A,B,C):return 'ABC'[(p-A)//0x8000]
        raise ValueError(f'bad buffer {p:08x}')
    def observe(self,pc,r):
        if pc in PIXEL_OPS:
            op=PIXEL_OPS[pc];row={'op':op,'dst':self.buf(r[4])}
            if op not in ('mirror','clear_rows'):row['src']=self.buf(r[5])
            if op=='copy_rect':row['rect']=[self.t.r(r[6]+2*i,2) for i in range(4)]
            if op=='clear_rows':row.update(start=r[5],end=r[6])
            if op=='mask_restore':row['mask']=self.buf(r[6])
            self.ops.append(row)
    def run(self):
        self.t.call(0x80056a50,self.group)
        p=self.t.r(0x8008f718)
        if not p:return {'group':GROUPS[self.group],'ops':self.ops,'output':None}
        w,h=self.t.r(p+4,2),self.t.r(p+6,2)
        pixels=bytes(self.t.mem[self.t.pos(p+16,w*h):self.t.pos(p+16,w*h)+w*h])
        return {'group':GROUPS[self.group],'ops':self.ops,'output':self.buf(p),'w':w,'h':h,
                'crc32':f'{zlib.crc32(pixels):08x}','sha256':hashlib.sha256(pixels).hexdigest(),'transparent_indices':pixels.count(1)}

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for arg in ('exe','fluff','archive'):ap.add_argument(arg,type=Path)
    ap.add_argument('--preset',type=int,default=12)
    a=ap.parse_args()
    exe=a.exe.read_bytes();fluff=a.fluff.read_bytes()
    if hashlib.sha256(exe).hexdigest()!=SLUS_SHA or hashlib.sha256(fluff).hexdigest()!=FLUFF_SHA:
        raise ValueError('unsupported executable revision')
    m,f=exe_image(exe),Image(fluff,FLUFF_BASE)
    p=sources(a.archive);out=[]
    for g in range(11):
        t=Trace(m,f);t.call(0x8003c6b0,3,a.preset)
        skin=t.r(0x8009ea49,1)+1
        # Native selector is zero-based but indexes palette pointer table at +1;
        # entry 0 is the base CLUT, not a usable skin palette.
        for i in range(7):t.w(0x8009ea50+4*i,4,0x80150000+i*512)
        t.call(0x8003d9ac,t.r(0x8009ea81,1))
        palette=(t.r(0x8009ea7c)-0x80150000)//512
        if not 1<=palette<=6:raise ValueError('invalid active palette')
        c=Compositor(t,p,f'skin{skin}.psh',g)
        row=c.run();out.append(row)
        print(f"{row['group']}: {len(row['ops'])} operations",file=__import__('sys').stderr)
    print(json.dumps({'preset':a.preset,'skin':skin,'palette':palette,'groups':out},indent=2))
if __name__=='__main__':main()
