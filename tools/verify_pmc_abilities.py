"""Read-only bounded MIPS instruction tests, not a complete PS1 emulator.
Usage: python tools/verify_pmc_abilities.py retail-game retail-exe july-game july-exe
"""
from pathlib import Path
import sys
from verify_pmc_gameplay_context import execute, pack, signed
from verify_pmc_holds import get

def verify(gp, ep, july):
    g=Path(gp).read_bytes();e=Path(ep).read_bytes()[2048:];eb=0x80010000
    gb=0x800b4260 if july else 0x800b08e0
    init, mapping, budget, values, limit, calc, hit, yes, no, split, kick=(
        (0x80024754,0x80024134,0x80027b68,0x800f9d20,0x8009de24,0x800bec68,0x800c01e8,0x800c05f0,0x800c0260,0x800c0168,0x800ca2d0) if july else
        (0x800234f0,0x80022eb4,0x80024100,0x800fbfb8,0x8009a640,0x800bbba8,0x800bd304,0x800bd6e8,0x800bd358,0x800bd260,0x800c7e94))
    a,b,c,ret=0x1000,0x2000,0x3000,0x4000
    _,m,_=execute(e,eb,init,init+12,{16:a},{})
    assert m[a+0x37]==55
    n=1
    for slot in range(9):
        for val in range(16):
            stats=[(i+2)%16 for i in range(9)];stats[slot]=val
            packed=sum(v<<(4*i) for i,v in enumerate(stats))
            m={};pack(m,a+0x3f,5,packed)
            _,m,_=execute(e,eb,mapping,mapping+0xa4,{16:a,17:b},m)
            assert [m[b+0x10+i] for i in range(9)]==stats
            for lim in (0,55,99):
                m={};pack(m,limit,4,lim)
                for i,v in enumerate(stats):pack(m,values+0xb8+4*i,4,v)
                r,_,_=execute(e,eb,budget,ret,{31:ret},m)
                assert signed(r[2],32)==lim-sum(stats)
                n+=1
            n+=1
    ratings=[2,3,4,5,6,7,8,9,10]
    for i in (*range(9),255,128):
        for j in (*range(9),255,128):
            for mul in (0,3,65535):
                for override in (-1,0,4):
                    m={};pack(m,a,4,b);pack(m,a+0x104,4,c);pack(m,c+12,2,mul)
                    m[c+10]=i;m[c+11]=j
                    for k,v in enumerate(ratings):m[b+0x10+k]=v
                    _,m,_=execute(g,gb,calc,calc+0xb8,{4:a,5:override},m)
                    expected=(ratings[i if i<9 else 4]+ratings[j if j<9 else 0])*(signed(mul,16) if override<0 else override)
                    assert get(m,a+0xe6,2)==expected&65535
                    n+=1
    for override in (-1,0,4):
        m={};pack(m,a,4,b)
        for k,v in enumerate(ratings):m[b+0x10+k]=v
        _,m,_=execute(g,gb,calc,calc+0xb8,{4:a,5:override},m)
        assert get(m,a+0xe6,2)==(ratings[4]+ratings[0])*(1 if override<0 else override)
        n+=1
    for st in (0,19,20,68):
        for aa in (0,1,255):
            m={b+0xaa:aa,b+0xf2:5,c+0xf2:6};pack(m,a+0x17c,4,b);pack(m,b+0x17c,4,c);pack(m,b+0x60,4,st);pack(m,c+0xbe,2,0xffff)
            ends=[];_,m,_=execute(g,gb,hit,(yes,no),{4:b,17:a},m,terminal=ends)
            changed=bool(aa or st==19)
            assert ends==[yes if changed else no]
            assert (m[b+0xf2],m[c+0xf2])==((0,0) if changed else (5,6))
            assert get(m,a+0x99,1)==int(changed) and get(m,b+0xcc,2)==(65535 if changed else 0)
            assert get(m,c+0xbe,2)==(0xdfff if july and changed else 0xffff)
            n+=1
    for v in range(256):
        m={b+0xb2:v};pack(m,a+0x17c,4,b)
        r,_,_=execute(g,gb,split,split+0x20,{17:a},m)
        assert r[5]==(63 if v==2 else 64) and r[6]==1
        n+=1
    for link in (0,b):
        for state in (0,68,69):
            for flag in (0,1,255):
                m={b+0xa3:flag};pack(m,a+0x18c,4,link);pack(m,b+0x60,4,state)
                stops=[];r,_,_=execute(g,gb,kick,(kick+0x24,kick+0x4c,kick+0x54),{16:a},m,terminal=stops)
                # Call-site stop is before the call delay slot (state 59 argument is in that slot).
                assert stops==[kick+(0x24 if not link or state!=68 else 0x4c if flag else 0x54)]
                if link and state==68 and flag:assert r[5]==58 and r[6]==1
                n+=1
    print('July' if july else 'retail',n,'ability, allocation and interruption instruction fixtures passed')
if __name__=='__main__':
    assert len(sys.argv)==5
    verify(sys.argv[1],sys.argv[2],False);verify(sys.argv[3],sys.argv[4],True)
