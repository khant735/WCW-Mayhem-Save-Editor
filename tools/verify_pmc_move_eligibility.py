"""Read-only bounded original GAME.OVR instruction tests.
Usage: verify_pmc_move_eligibility.py retail-game july-game
Retail's separate class-12 predicate is supplied as an explicit fixture,
not a reconstructed game runtime.
"""
import struct, sys
from pathlib import Path
from verify_pmc_gameplay_context import execute, pack

def verify(path, retail):
    code=Path(path).read_bytes()
    base=0x800b08e0 if retail else 0x800b4260
    actor,opp,pch,controller,meta,stack,ret=0x1000,0x2000,0x3000,0x4000,0x5000,0x9000,0x12345678
    context_pc=0x800bc814 if retail else 0x800bf7b4
    # Execute exact address calculation, not a reconstructed lookup.
    for ctx in range(14):
        for action in range(10):
            mem={}
            pack(mem,actor,4,pch)
            pack(mem,actor+0xe8,2,action)
            for r in range(14):
                for c in range(10):pack(mem,pch+0x28+22*r+2*c,2,100+10*r+c)
            regs,_,_=execute(code,base,context_pc,context_pc+40,{4:ctx,17:actor},mem)
            assert regs[18]==100+10*ctx+action
    # Retail dispatch prior to generic action table, July's explicit equipped-ID read.
    fin_cases=0
    for mask in (0,0x10,0x20,0x90):
        for value in (-1,0,90,91,92,32767):
            for ctx in (0,1,2):
                mem={};pack(mem,actor+0x194,4,controller);pack(mem,actor+0x190,4,controller)
                pack(mem,controller+0x40,4,mask);pack(mem,actor+0xda,2,value)
                pack(mem,actor+0x5c,4,ctx);pack(mem,actor,4,pch);pack(mem,pch+0x1ee,1,1)
                pack(mem,actor+0xe8,2,99);pack(mem,pch+0x1ec,2,237)
                expected=bool(mask&0x10) and value>=91 and ctx==1
                if retail:
                    _,m,_=execute(code,base,0x800bf344,(0x800bf39c,0x800bf8c4),{17:actor},mem)
                    assert m[actor+0xe8]==(4 if expected else 99)
                else:
                    r,_,_=execute(code,base,0x800bf6c4,(0x800bf714,0x800bf78c),{17:actor,16:0},mem)
                    assert r[16]==(237 if expected else 0)
                fin_cases+=1
    # Both callbacks use absolute differences of signed coordinate components.
    # Full branch (except retail's additional class-12 predicate, fixture).
    gate=0x800bc540 if retail else 0x800bf4f8
    count=0
    for cls in (1,5,12):
        threshold=640 if cls==12 else (320 if retail else 480)
        for actor_state in (1,2,3,4):
            for victim_state in (1,2,3,4):
                for dx,dz in ((0,0),(threshold,threshold),(-threshold,threshold),
                             (threshold+1,0),(0,-threshold-1)):
                    for blocked in (0,1):
                        for otherstate in (49,50):
                            for predicate in (False,True) if retail and cls==12 else (True,):
                                m={}
                                for a,k,n,v in ((actor,0x104,4,meta),(meta,9,1,cls),(actor,0x17c,4,opp),
                                    (actor,0x68,4,actor_state),(opp,0x68,4,victim_state),
                                    (actor,0xc,2,dx),(actor,0xe,2,dz),(opp,0xae,1,blocked),(opp,0x60,4,otherstate)):
                                    pack(m,a+k,n,v)
                                fixture=(0x800ba614,{opp} if predicate else set()) if retail else None
                                regs,_,_=execute(code,base,gate,ret,{4:actor,29:stack,31:ret},m,fixture)
                                expected=True
                                if cls in (5,12):
                                    expected=(victim_state not in (2,3) or actor_state==victim_state)
                                    expected &= abs(dx)<=threshold and abs(dz)<=threshold
                                    if cls==5:expected &= not blocked and otherstate!=50
                                    elif retail:expected &= predicate
                                assert regs[2]==int(expected),(retail,cls,actor_state,victim_state,dx,dz,blocked,otherstate,predicate,regs[2])
                                count+=1
    # The two initialized tables are in the overlay itself (signed low
    # immediate, not the zero-filled address one 64K page higher).
    table=0x800d863c if retail else 0x800dbec8
    raw=code[table-base:table-base+44+231]
    assert struct.unpack_from('<11I',raw)==(0x10,0x40,0x44,0x48,0x20,0x24,0x28,0x80,0x84,0x88,0x800)
    import hashlib
    assert hashlib.sha256(raw).hexdigest()=="9401cab4d42917be3675a024b254f95fb37ccd5b3df1948c4139b21e0361cb81"
    table_mem={table+i:v for i,v in enumerate(raw)}
    dispatch=0x800bf5bc if retail else 0x800c2390
    dispatch_end=0x800bf608 if retail else 0x800c23dc
    for i,mask in enumerate((*struct.unpack_from('<11I',raw),0xffff)):
        m=table_mem.copy()
        _,m,_=execute(code,base,dispatch,dispatch_end,{16:mask,17:actor},m)
        assert m[actor+0xe8]==(i if i<11 else 255)
    route=0x800bf648 if retail else 0x800c2420
    for ctx in range(21):
        for action in range(11):
            m=table_mem.copy();pack(m,actor+0x5c,4,ctx);pack(m,actor+0xe8,2,action)
            regs,_,_=execute(code,base,route,route+44,{17:actor},m)
            assert regs[3]==raw[44+ctx*11+action]
    # Dedicated apron interaction selector. Its runtime mask table and
    # facing helper result are explicitly seeded, not inferred defaults.
    apron=0x800bc310 if retail else 0x800bf300
    masks=0x800d863c if retail else 0x800dbec8
    facing=0x800b9534 if retail else 0x800bc83c
    apron_cases=0
    for ctx in (0,11,12,13,14,17):
        for mask in (0,0x10,0x20,0x40,0x80):
            for actor_state in (1,3):
                for victim_state in (1,4):
                    for blocked in (0,0x80):
                        for dx in (0,256,257,272,273):
                            for faces in (False,True):
                                m={}
                                for a,k,n,v in ((actor,0x5c,4,ctx),(actor,0xe8,2,0),(masks,0,4,mask),
                                    (actor,0x68,4,actor_state),(actor,0x17c,4,opp),(opp,0x68,4,victim_state),
                                    (opp,0xbe,2,blocked),(actor,0xc,2,dx)):
                                    pack(m,a+k,n,v)
                                regs,_,_=execute(code,base,apron,ret,{4:actor,29:stack,31:ret},m,(facing,{actor} if faces else set()))
                                expected=-1
                                if not(retail and victim_state==4):
                                    if ctx==17:expected=3 if actor_state==3 else 24 if mask&0xa0 else 1
                                    elif ctx==12 and not blocked:
                                        if faces and dx<=256:
                                            expected=5 if mask&0x50 else 15 if mask&0xa0 else -1
                                        elif dx<=272 and mask&0xe0:expected=20
                                assert regs[2]==(expected&0xffffffff),(retail,ctx,mask,actor_state,victim_state,blocked,dx,faces,regs[2])
                                apron_cases+=1
    print('retail' if retail else 'July', '140 slot reads,', fin_cases,'finisher gates,',count,'eligibility cases, 12 mask scans, 231 route reads,',apron_cases,'apron cases passed')

if __name__=='__main__':
    assert len(sys.argv)==3
    verify(sys.argv[1],True)
    verify(sys.argv[2],False)
