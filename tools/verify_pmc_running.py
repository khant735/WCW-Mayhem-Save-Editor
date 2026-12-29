"""Read-only bounded instruction fixtures for running hand-off and context 3.
Usage: python tools/verify_pmc_running.py retail-GAME.OVR july-GAME.OVR
No whole-game execution or emulator/contact simulation.
"""
from pathlib import Path
from itertools import product
import sys
from verify_pmc_gameplay_context import execute, pack

def verify(path, july):
    code=Path(path).read_bytes()
    base=0x800b4260 if july else 0x800b08e0
    hand=0x800c78ac if july else 0x800c50ac
    ctx=0x800c1d70 if july else 0x800bef34
    ctx_exit=0x800c2040 if july else 0x800bf240
    run=0x800c75a4 if july else 0x800c4da4
    stop=0x800c77c4 if july else 0x800c4fc4
    ident=83 if july else 89
    actor,opp,control=0x1000,0x2000,0x3000
    counts=[0]*4
    for mask,flag,state in product(range(0x400), (0,0x200), (6,14)):
        mem={actor+0x83:0}
        pack(mem,actor+0xbe,2,flag);pack(mem,actor+0x60,4,state)
        _,m,_=execute(code,base,hand,(hand+0x3c,hand+0x44),{16:actor,17:mask},mem)
        assert m[actor+0x83]==int(not(mask&0x200) and bool(mask&0xf0) and not flag and state!=14)
        counts[0]+=1
    for loc,oloc,ostate,flag,ae in product(range(4),range(4),(0,50),(0,0x20,0x80,0xa0),(0,1)):
        mem={opp+0xae:ae}
        pack(mem,actor+0x68,4,loc);pack(mem,opp+0x68,4,oloc)
        pack(mem,opp+0x60,4,ostate);pack(mem,actor+0xbe,2,flag)
        terminal=[]
        r,_,_=execute(code,base,ctx,(ctx+0x64,ctx_exit),{17:actor,16:opp},mem,terminal=terminal)
        expected=(loc==oloc or (loc==1 and oloc==3) or ostate==50) and flag==0x80 and not ae
        assert terminal==[ctx_exit if expected else ctx+0x64]
        if expected:assert r[2]==3
        counts[1]+=1
    for current,pending,previous in product((ident,0),(ident,0),(0,73)):
        mem={};pack(mem,actor+0xd0,2,current);pack(mem,actor+0xd2,2,pending)
        pack(mem,actor+0x64,4,previous)
        r,_,_=execute(code,base,run,(run+0x3c,run+0x44),{16:actor},mem)
        if ident not in (current,pending):
            assert r[5]==ident and r[7]==(0 if previous==73 else 3)
        else: assert r[5]==0
        counts[2]+=1
    for human,counter,mask,latch,f89,f86 in product((0,1),(10,11),(0,1,0x10,0x200,0x210),(0,1),(0,1),(0,1)):
        mem={actor+0x82:human,actor+0x89:f89,actor+0x86:f86,control+1:latch,actor+0x83:99}
        pack(mem,actor+(0x190 if july else 0x194),4,control);pack(mem,control+0x40,4,mask)
        pack(mem,actor+0xc8,2,counter);pack(mem,actor+0xbe,2,0x400)
        r,m,_=execute(code,base,stop,(stop+0xa8,stop+0xc8),{16:actor},mem)
        stopping=bool(f89 or f86 or (human and counter>=11 and mask&0x20f and not mask&0xf0 and not latch))
        assert m.get(actor+0x42,0)==2*stopping and m[actor+0x83]==0
        assert m[control+1]==(0 if human and counter>=11 and not mask&0x20f else latch)
        if stopping:assert r[5]==3
        else:assert m[actor+0x40]==5
        counts[3]+=1
    print(('July' if july else 'retail'), 'running hand-off / context 3 / clip request / stop:', *counts, 'passed')

if __name__=='__main__':
    if len(sys.argv)!=3:raise SystemExit(__doc__)
    verify(sys.argv[1],False);verify(sys.argv[2],True)
