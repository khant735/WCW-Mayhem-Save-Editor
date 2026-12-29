"""Bounded execution of original human escape, hold counter and rope geometry.
Usage: python tools/verify_pmc_holds.py retail-game july-game
Memory fixtures are not an emulator or rendered playback test.
"""
from pathlib import Path
import sys
from verify_pmc_gameplay_context import execute, pack

def get(m,a,n):
    return sum(m.get(a+i,0)<<(8*i) for i in range(n))

def verify(path,july):
    code=Path(path).read_bytes()
    base,escape,controller,hold,end,geometry,indices,positions,margin=(
        (0x800b4260,0x800c079c,0x190,0x800cc1e8,0x800ca738,0x800c096c,0x800dc0e0,0x800a5f70,8) if july else
        (0x800b08e0,0x800bd894,0x194,0x800ca070,0x800c833c,0x800bda64,0x800d8854,0x800a2590,144))
    a,b,c,ret=0x1000,0x2000,0x3000,0x4000
    count=0
    for mask in range(256):
        for latch in (0,0x10,0x80):
            for timer in (0,1,2,3,120):
                for linked in (0,1,2,50):
                    m={a+0x82:1}
                    pack(m,a+controller,4,c);pack(m,c+0x40,4,mask)
                    pack(m,a+0x100,4,latch);pack(m,a+0x17c,4,b)
                    pack(m,a+0xc0,2,timer);pack(m,b+0xc0,2,linked)
                    r,m,_=execute(code,base,escape,ret,{4:a,31:ret},m)
                    fresh=bool(mask&0xf0) and not latch
                    assert r[2]==fresh
                    assert get(m,a+0xc0,2)==max(0,timer-int(bool(timer))-2*fresh)
                    assert get(m,b+0xc0,2)==max(0,linked-2*fresh)
                    assert get(m,a+0x100,4)==(mask if fresh else latch if mask&0xf0 else 0)
                    count+=1
    # The same state-20 block handles successful escapes in both revisions.
    hc=0
    for event in (0,1):
        for presses in range(10):
            for holdcount in (0,1,2,12):
                m={a+0x78:presses,a+0xf2:holdcount,b+0xf2:holdcount}
                pack(m,a+0x18c,4,b);pack(m,a+0xd8,2,0xffff)
                _,m,_=execute(code,base,hold,end,{2:event,16:a},m)
                reaches=bool(event and presses==9)
                exp=holdcount-int(reaches and holdcount!=0)
                assert m[a+0x78]==(0 if reaches else presses+event)
                assert m[a+0xf2]==m[b+0xf2]==exp
                assert get(m,a+0xd8,2)==(10 if reaches and holdcount==1 else 65535)
                hc+=1
    # Native geometry reads signed contact coordinates; boundary is inclusive.
    gc=0
    boundary=760-margin
    for loc in (0,1,2):
        for x in (-761,-boundary,-boundary+1,0,boundary-1,boundary,761):
            for z in (-boundary,0,boundary):
                m={indices:0,indices+1:255}
                pack(m,a+0x68,4,loc);pack(m,positions,2,x);pack(m,positions+4,2,z)
                r,_,_=execute(code,base,geometry,ret,{4:a,5:margin,31:ret},m)
                assert r[2]==int(loc==1 and (abs(x)>=boundary or abs(z)>=boundary))
                gc+=1
    print('July' if july else 'retail',count,'human input fixtures;',hc,'hold counter fixtures;',gc,'geometry fixtures; pass')

if __name__=='__main__':
    assert len(sys.argv)==3
    verify(sys.argv[1],False);verify(sys.argv[2],True)
