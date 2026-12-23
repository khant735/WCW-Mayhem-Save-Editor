#!/usr/bin/env python3
"""Read-only executable/PMC comparison. Requires locally supplied original files."""
import argparse
import collections
import hashlib
import struct
from pathlib import Path

BASE = 0x80010000
def u16(b, p): return struct.unpack_from('<H', b, p)[0]
def u32(b, p): return struct.unpack_from('<I', b, p)[0]
def signed(v, n): return (v ^ (1 << (n-1))) - (1 << (n-1))
def s16(b, p): return signed(u16(b,p),16)
def read_exe(path):
    b=path.read_bytes()
    assert b[:8]==b'PS-X EXE' and u32(b,24)==BASE
    assert u32(b,28)==len(b)-2048
    return b[2048:]
def at(b,a): return u32(b,a-BASE)
def big(path):
    b=path.read_bytes(); assert b[:4]==b'BIGF'
    n=int.from_bytes(b[8:12],'big');p=16;out={}
    for _ in range(n):
        off,size=struct.unpack_from('>II',b,p);q=b.index(0,p+8)
        name=b[p+8:q].decode().lower();assert name not in out and off+size<=len(b)
        out[name]=b[off:off+size];p=q+1
    return out
def records(b):
    count=u16(b,0);stride=4 if b[2] else 12
    offsets=[u32(b,4+i*stride) for i in range(count)]
    for i,o in enumerate(offsets):
        end=min((v for v in offsets if v>o),default=len(b))
        r=b[o:end]; f=u16(r,2)
        label=b[8+i*stride:16+i*stride].split(b'\0')[0] if stride==12 else b''
        numbered=len(r)>=f+6 and u16(r,f+2)==len(r)
        yield label,u16(r,f) if numbered else None,r,f

def native_delta(exe, entry, record, joint, key, base):
    """Execute the relocated native descriptor/bit decoder, including branch delay slots.
    Only encountered MIPS integer instructions are allowed; stop on unknown operations.
    Base halfwords are initialized independently; this does not emulate GTE or the game.
    """
    mask=0xffffffff
    r=[0]*32;lo=0;pc=entry;pending=None
    data=bytearray(0x10000)
    rec=0x100;output=0x8000;stack=0xff00
    data[rec:rec+len(record)]=record
    struct.pack_into('<3h',data,output,*base)
    r[4:8]=[output,rec,joint,key];r[29]=stack;r[31]=0xffffffff
    for _ in range(1024):
        w=at(exe,pc);op=w>>26;rs=(w>>21)&31;rt=(w>>16)&31;rd=(w>>11)&31;sh=(w>>6)&31;fn=w&63;imm=w&65535;si=signed(imm,16)
        a=r[rs];b=r[rt];target=None
        if op==0:
            if fn==0:r[rd]=b<<sh
            elif fn==2:r[rd]=b>>sh
            elif fn==3:r[rd]=signed(b,32)>>sh
            elif fn==4:r[rd]=b<<(a&31)
            elif fn==6:r[rd]=b>>(a&31)
            elif fn==7:r[rd]=signed(b,32)>>(a&31)
            elif fn==8:target=a
            elif fn==18:r[rd]=lo
            elif fn==24:lo=(signed(a,32)*signed(b,32))&mask
            elif fn in (32,33):r[rd]=a+b
            elif fn==35:r[rd]=a-b
            elif fn==36:r[rd]=a&b
            elif fn==37:r[rd]=a|b
            elif fn==43:r[rd]=int(a<b)
            else:raise ValueError(hex(w))
        elif op==3:r[31]=pc+8;target=((pc+4)&0xf0000000)|((w&0x3ffffff)<<2)
        elif op in (4,5):
            if (a==b)==(op==4):target=pc+4+4*si
        elif op in (8,9):r[rt]=a+si
        elif op==11:r[rt]=int(a<(si&mask))
        elif op==12:r[rt]=a&imm
        elif op==13:r[rt]=a|imm
        elif op in (33,35,36,37):
            pos=(a+si)&mask
            r[rt]=s16(data,pos) if op==33 else u32(data,pos) if op==35 else data[pos] if op==36 else u16(data,pos)
        elif op in (41,43):
            pos=(a+si)&mask;struct.pack_into('<H' if op==41 else '<I',data,pos,b&(65535 if op==41 else mask))
        else:raise ValueError(hex(w))
        r=[v&mask for v in r];r[0]=0
        if pending is not None:
            assert target is None
            if pending==0xffffffff:return struct.unpack_from('<3h',data,output)
            pc=pending;pending=None
        else:pc+=4;pending=target
    raise ValueError('instruction bound exceeded')

def formula(record,joint,key,base):
    d=6+16*joint;widths=[u16(record,d+10+2*i) for i in range(3)]
    bit=key*sum(widths);stream=u16(record,d+6);flags=u16(record,d+8)
    shift={254:10,255:11}.get(record[342],12)
    out=[]
    for i,width in enumerate(widths):
        val=sum(((record[stream+(bit+k)//8]>>((bit+k)%8))&1)<<k for k in range(width)) if flags&(1<<i) else 0
        bit+=width if flags&(1<<i) else 0
        out.append(signed((base[i]+(signed(val*46603&0xffffffff,32)>>shift))&65535,16))
    return tuple(out)

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for name in ('prototype_exe','retail_exe','prototype_data','retail_data'):ap.add_argument(name,type=Path)
    args=ap.parse_args()
    p=read_exe(args.prototype_exe);r=read_exe(args.retail_exe)
    for path in vars(args).values():print(path.name,hashlib.sha256(path.read_bytes()).hexdigest())
    pa,ra=0x80058b60,0x80055bc0
    diffs=[(i,at(p,pa+4*i),at(r,ra+4*i)) for i in range(120) if at(p,pa+4*i)!=at(r,ra+4*i)]
    assert len(diffs)==3 and all(a>>26==b>>26==3 and (a&0x3ffffff)*4==0x58c8c and (b&0x3ffffff)*4==0x55cec for _,a,b in diffs)
    print('decoder words equal=117/120; three relocated JALs')
    tables=[]
    for data,channel,scale,prefix in [(p,0x800937a0,0x8008f764,0x80093114),(r,0x8008f3a0,0x8008b344,0x8008ed14)]:
        maps=data[channel-BASE:channel-BASE+40]
        assert all(sorted(maps[i:i+20])==list(range(20)) for i in (0,20))
        codes=[data[at(data,prefix+4*i)-BASE:at(data,prefix+4*i)-BASE+2].decode() for i in range(56)]
        tables.append((maps,at(data,scale),codes))
        print('map',hex(channel),list(maps[:20]),'mirror',list(maps[20:]),'scale',at(data,scale),'codes',' '.join(codes))
    assert tables[0]==tables[1] and tables[0][1]==336
    assert p[0x838d8-2048:0x838d8-2048+56]==r[0x7f4d8-2048:0x7f4d8-2048+56]
    assert at(p,0x800571a0)==at(p,0x800573b4)==0x2c420234
    pb,rb=big(args.prototype_data),big(args.retail_data)
    codes=[]
    for archive in (pb,rb):
        b=archive['wrestler.pch'];count=u32(b,4);stride=u32(b,8);assert count==56 and stride==508
        pos=12+count*stride;pos+=4+u32(b,pos)
        codes.append((u32(b,pos),[b[12+i*stride+504:12+i*stride+506].decode().upper() for i in range(count)]))
    assert codes[0][0]==564 and codes[1][0]==570 and codes[0][1]==codes[1][1]==tables[0][2]
    for label,i,rec,f in records(rb['base_pw.pmc']):
        if i is not None and 68<=i<=73:print('inserted retail',i,label.decode(),rec[f+4],rec[f+5])
    # All four compact mode-1 rows, all four out-of-namespace legacy records,
    # and representative numbered gameplay rows, tested at every key/joint.
    clips=checks=0
    for name in ('animfe.pmc','ba_pw.pmc','lm_pw.pmc','sr_pw.pmc','base_pw.pmc','bb_pw.pmc'):
        for row,(label,i,rec,f) in enumerate(records(pb[name])):
            if name!='animfe.pmc' and not (i is not None and i>=570) and not (name in ('base_pw.pmc','bb_pw.pmc') and row==0):continue
            n=rec[f+5];clips+=1
            for joint in range(20):
                scale=364 if joint==1 else 336
                base=tuple(s16(rec,6+16*joint+2*a)*scale>>12 for a in range(3))
                for key in range(n):
                    expected=formula(rec,joint,key,base)
                    assert native_delta(p,pa,rec,joint,key,base)==expected,(name,i,joint,key)
                    assert native_delta(r,ra,rec,joint,key,base)==expected,(name,i,joint,key)
                    checks+=3
    print('selected clips',clips,'scalar comparisons per executable',checks,'mismatches=0')
if __name__=='__main__':main()
