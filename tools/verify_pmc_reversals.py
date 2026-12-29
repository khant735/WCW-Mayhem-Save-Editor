"""Bounded, read-only reversal selector verification on both original revisions.
Usage: verify_pmc_reversals.py retail-game retail-exe retail-data july-game july-exe july-data
No runtime combat or contact simulation.
"""
from pathlib import Path
from itertools import product
import sys, struct
from collections import Counter
from verify_prototype_pmc import big, records, read_exe, u32, u16
from verify_pmc_gameplay_context import execute, pack

def verify(g,e,d,july):
    game=Path(g).read_bytes(); exe=read_exe(Path(e)); assets=big(Path(d))
    p=assets['wrestler.pch']; count=u32(p,4); pos=12+508*count
    pos+=4+u32(p,pos); n=u32(p,pos); pos+=4
    end=pos+n*28; payload=end+4
    start=p.index(0,payload+u32(p,end-24))+1
    assert start+88==len(p)==payload+u32(p,end)
    table=struct.unpack_from('<44h',p,start)
    assert table[:22]==(-1,)*22
    assert Counter(p[12+508*i+0x23] for i in range(count))=={2:22,3:34}
    banks={name:{ident:(label,raw) for label,ident,raw,_ in records(assets[name+'.pmc'])} for name in ('rev1_pw','rev2_pw','rev3_pw')}
    for bank,ids in [('rev1_pw',table[22:]),('rev2_pw',table[22:33]),('rev3_pw',table[33:44])]:
        expected=set(ids)
        for id in ids:
            assert not p[pos+28*id+25]
            response=u16(p,pos+28*id+14)
            assert p[pos+28*response+25] and p[pos+28*response+9]==p[pos+28*id+9]
            expected.add(response)
        assert set(banks[bank])==expected
    assert all(banks['rev1_pw'][id]==entry for bank in ('rev2_pw','rev3_pw') for id,entry in banks[bank].items())
    # Test the native executable branch up to the common loader call.
    loader=0x80015180 if july else 0x80014024
    for participants in range(8):
        r,_,_=execute(exe,0x80010000,loader,loader+0x24,{22:0x1000},{0x1018:participants})
        assert r[4]==(0x80010050 if participants==4 else 0x8001005c)
    # In-match setup preserves original set at +B2 then writes set 3 for >=4.
    setup=0x800b9acc if july else 0x800b66d0
    setupend=0x800b9b00 if july else 0x800b6708
    for participants,set_ in product(range(1,5),(2,3)):
        mem={0x2023:set_};pack(mem,0x1000,4,0x2000)
        pack(mem,0x800dba1e if july else 0x800d8192,2,participants)
        _,m,_=execute(game,0x800b4260 if july else 0x800b08e0,setup,setupend,{4:0x1000,7:0x800e0000,16:0x1000,19:3},mem)
        assert m[0x10b2]==set_ and m[0x2023]==(3 if participants>=4 else set_)
    # Execute column lookup, with original copied PCH table as RAM fixture.
    base=0x800b4260 if july else 0x800b08e0
    lookup=0x800be1dc if july else 0x800bb068
    ram=0x8008aad8 if july else 0x80087cf8  # July LUI 8009 + signed aad8
    metacall=0x800be220 if july else 0x800bb0ac
    rejected=0x800be264 if july else 0x800bb0f0
    for set_,col in product(range(4),range(11)):
        mem={ram+i:v for i,v in enumerate(p[start:start+88])}
        pack(mem,0x1000,4,0x2000);mem[0x2023]=set_
        terminal=[]
        r,_,_=execute(game,base,lookup,(metacall,rejected),{5:0x80090000 if july else 0x80080000,16:col,18:0x1000},mem,terminal=terminal)
        id=table[set_*11+col]
        assert terminal==[metacall if id>=0 else rejected]
        if id>=0:assert r[16]==id
    # Scan exact default/effective controller mask; then take face subset.
    scan=0x800be444 if july else 0x800bb348
    scanend=0x800be490 if july else 0x800bb394
    masks=0x800dbec8 if july else 0x800d863c
    values=struct.unpack_from('<11I',game,masks-base)
    for mask in range(4096):
        mem={masks+i:v for i,v in enumerate(game[masks-base:masks-base+44])}
        pack(mem,0x1000+(0x190 if july else 0x194),4,0x2000)
        pack(mem,0x2040,4,mask)
        r,_,_=execute(game,base,scan,scanend,{16:0x1000},mem)
        assert r[18]==(mask&0xf0 if mask in values else 0)
    # Ordinary human-path comparison including forced alternate branch.
    guard=0x800be510 if july else 0x800bb414
    yes=0x800be528 if july else 0x800bb42c
    no=0x800be748 if july else 0x800bb670
    for defender,attacker,override in product(range(0,256,16),range(0,256,16),(0,1)):
        terminal=[]
        execute(game,base,guard,(yes,no),{18:defender,20:attacker,17:override},{},terminal=terminal)
        assert terminal==[yes if override or (defender and defender==attacker) else no]
    print(('July' if july else 'retail'), '76 reversal records; 8 loader, 8 set override, 44 table, 4096 input-scan, 512 face comparison fixtures passed')

if __name__=='__main__':
    if len(sys.argv)!=7:raise SystemExit(__doc__)
    verify(*sys.argv[1:4],False);verify(*sys.argv[4:7],True)
