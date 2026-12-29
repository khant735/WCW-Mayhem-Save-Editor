"""Read-only bounded tests of loading-screen control claims, both revisions.
Usage: python tools/verify_pmc_loading_controls.py retail-game july-game
External eligibility predicate is injected only for the L2 fixtures; not full gameplay.
"""
import sys, struct
from pathlib import Path
from verify_pmc_gameplay_context import execute, pack

FIRST=(4,1,1,2,4,4,5,7,7,8,10)
SECOND=(4,1,1,1,4,4,4,7,7,7,10)
def verify(path,retail):
    code=Path(path).read_bytes()
    base=0x800b08e0 if retail else 0x800b4260
    table=0x800d863c if retail else 0x800dbec8
    fallback=0x800d8750 if retail else 0x800dbfdc
    branch=0x800bf648 if retail else 0x800c2420
    end=0x800bf8c4 if retail else 0x800c2660
    stop=0x800bf700 if retail else 0x800c24c8
    actor,ctl,stack,ret=0x1000,0x2000,0x9000,0x12345678
    assert tuple(code[fallback-base:fallback-base+11])==FIRST
    assert tuple(code[fallback-base+12:fallback-base+23])==SECOND
    raw=code[table-base+44:table-base+44+231]
    # execute initialized routing and both remaps, stop before unrelated R1 logic.
    mem0={table+44+i:v for i,v in enumerate(raw)}
    mem0.update({fallback+i:v for i,v in enumerate(code[fallback-base:fallback-base+24])})
    cases=0
    for ctx in range(21):
        row=raw[ctx*11:ctx*11+11]
        for col in range(11):
            chosen=next((c for c in (col,FIRST[col],SECOND[col]) if row[c]!=1),None)
            mem=dict(mem0);pack(mem,actor+0x5c,4,ctx);pack(mem,actor+0xe8,2,col)
            pack(mem,actor+0xec,2,0xffff)
            r,m,_=execute(code,base,branch,(end,stop),{17:actor},mem)
            result=m[actor+0xe8]|m[actor+0xe9]<<8
            if chosen is None:assert result==col
            else:assert result==chosen and r[2]==row[chosen],(ctx,col,chosen,result,r[2])
            cases+=1
    # L2 target switch: full bounded routine, one deliberately injected eligibility predicate.
    start=0x800be410 if retail else 0x800c12c8
    pred=0x800ba614 if retail else 0x800bd824
    count=0x800d8192 if retail else 0x800dba1e
    slots=0x800f9990 if retail else 0x800fcf68
    mode=0x8009d164 if retail else 0x800a0b6c
    ptrs=[actor,0x3000,0x4000,0x5000]
    controlOff=0x194 if retail else 0x190
    switches=0
    for n in (2,3,4):
      for current in range(1,n):
       for held in (0,1):
        for mask in (0,0x400):
         for gameMode in (0,3):
          for skip in (0,1):
           for allowed in (False,True):
            mem={}
            for i,p in enumerate(ptrs):pack(mem,slots+4*i,4,p);pack(mem,p+4,2,i)
            for addr,size,val in [(count,2,n),(mode,2,gameMode),(actor+0x82,1,1),(actor+0x17c,4,ptrs[current]),(actor+controlOff,4,ctl),(ctl+0x40,4,mask),(ctl+0xe,1,held)]:
                pack(mem,addr,size,val)
            # Keep at least one valid candidate, skip next eligible candidate when there are 4 slots.
            if skip and n==4:
                nxt=(current+1)%n
                if nxt==0:nxt=1
                pack(mem,ptrs[nxt]+0xa8,1,1)
            if gameMode==3:pack(mem,ptrs[current]+0x180,4,ptrs[1+(current%(n-1))])
            r,m,_=execute(code,base,start,ret,{4:actor,29:stack,31:ret},mem,(pred,{actor} if allowed else set()))
            def word(a):return sum(m.get(a+i,0)<<(8*i) for i in range(4))
            target=ptrs[current]
            if n>=3 and allowed and mask and not held:
                if gameMode==3:target=word(ptrs[current]+0x180)
                else:
                    idx=(current+1)%n
                    while idx==0 or mem.get(ptrs[idx]+0xa8,0):idx=(idx+1)%n
                    target=ptrs[idx]
            assert word(actor+0x17c)==target
            assert r[2]==int(n>=3 and allowed and bool(mask))
            if r[2]:assert word(actor+0x184)==target and m[ctl+0xe]==1
            elif n>=3 and allowed and not mask:assert m[ctl+0xe]==0
            switches+=1
    # R1 early run request: latch persists until release, not a hold-to-start condition.
    run=0x800bf258 if retail else 0x800c2058
    runs=0
    for location in (1,2,3,4):
     for flags in (0,4,0x800):
      for held in (0,1):
       for mask in (0,0x200,0x204):
        mem={}
        for a,n,v in [(actor+0x68,4,location),(actor+0xbe,2,flags),(actor+0x82,1,1),(actor+controlOff,4,ctl),(ctl+0x40,4,mask),(ctl+0xd,1,held)]:pack(mem,a,n,v)
        r,m,_=execute(code,base,run,ret,{4:actor,31:ret},mem)
        blocked=bool(flags&0x804) or location==4
        expected=1 if blocked else (6 if not held and location!=3 else 1) if mask&0x200 else 1
        assert r[2]==expected
        if expected==6:assert m[ctl+0xd]==1
        if not blocked and not mask:assert m[ctl+0xd]==0
        runs+=1
    print(('Retail' if retail else 'July'),cases,'fallback routes,',switches,'target-cycle fixture cases,',runs,'run-latch cases passed')
if __name__=='__main__':
    assert len(sys.argv)==3
    verify(sys.argv[1],True);verify(sys.argv[2],False)
