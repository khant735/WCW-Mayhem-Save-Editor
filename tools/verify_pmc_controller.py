"""Read-only controller-path verification for original USA retail and July files.

Uses bounded original instructions, not a gameplay emulator. Stops at external
calls or selected function boundaries; does not patch binaries.
Usage: python tools/verify_pmc_controller.py retail-game retail-exe july-game july-exe
"""
from pathlib import Path
from verify_prototype_pmc import read_exe, at
from verify_pmc_gameplay_context import execute, pack, verify_default_pad
import struct,sys

def verify(game,exe,retail):
    code=Path(game).read_bytes(); ex=read_exe(Path(exe))
    base=0x800b08e0 if retail else 0x800b4260
    name='retail' if retail else 'July'
    verify_default_pad(name,ex,code,base)
    def w(a):return struct.unpack_from('<I',code,a-base)[0]
    start=0x80014e04 if retail else 0x800163b4
    query=0x8003b834 if retail else 0x8003f154
    for i,(slot,mask) in enumerate(zip((9,7,8,6,1,0,2,4,5,3,10,12,13,11),(0x200,0x800,0x100,0x400,0x2000,0x1000,4,8,1,2,0x40,0x80,0x10,0x20))):
        a=start+32*i
        assert at(ex,a)==0x0c000000|((query>>2)&0x3ffffff)
        assert at(ex,a-12 if i==0 and retail else a+4)==(0x00002821 if slot==0 else 0x24050000|slot)
        assert at(ex,a+24)==0x34420000|mask
    jump=0x800b0b38 if retail else 0x800b447c
    targets={21:0x800c981c,22:0x800c981c,23:0x800c981c,26:0x800c9b2c,30:0x800c7048,37:0x800c915c,38:0x800c9514,50:0x800c8ae4,58:0x800c7d84,59:0x800c7d84,68:0x800c8e40,70:0x800c9000} if retail else {21:0x800cb9b8,22:0x800cb9b8,23:0x800cb9b8,26:0x800cbce0,30:0x800c9654,37:0x800cb45c,38:0x800cb754,50:0x800cadfc,58:0x800ca180,59:0x800ca180,68:0x800cb144,70:0x800cb32c}
    for st,addr in targets.items():assert w(jump+4*st)==addr
    actor,opp,ctl,item,stack,ret=0x1000,0x2000,0x3000,0x4000,0x9000,0x12345678
    # Held-weapon input priority (face-button combs, including no face button).
    # Stop immediately before state-setting call, or at function return branch.
    start=0x800bb7f8 if retail else 0x800be8b8
    attack=0x800bb83c if retail else 0x800be8fc
    drop=0x800bb8ac if retail else 0x800be96c
    no_input=0x800bb8c0 if retail else 0x800be980
    for mask in range(0,256,16):
        mem={}
        pack(mem,actor+(0x194 if retail else 0x190),4,ctl);pack(mem,actor+0x178,4,item);pack(mem,ctl+0x40,4,mask)
        r,_,_=execute(code,base,start,(attack,drop,no_input),{16:actor},mem)
        expect=21 if mask&0x40 else 22 if mask&0x20 else 23 if mask&0x80 else 26 if mask&0x10 else 0
        if expect:assert r[5]==expect,(name,mask,r[5],expect)
    # Native selector reads held weapon type byte from overlay table. Exercise
    # every actual table entry in the non-null linked-actor branch.
    table=0x800d89c0 if retail else 0x800dc248
    sel=0x800d49bc if retail else 0x800d67e4
    dr=0x800d4aec if retail else 0x800d6914
    shift=0 if retail else 6
    cases=0
    for st in (21,22,23):
        for typ in range(13):
            kind=code[table-base+typ]
            for victim_flag in (0,1,2):
                mem={table+typ:kind}
                for ptr,off,n,val in ((actor,0x17c,4,opp),(actor,0x178,4,item),(actor,0x60,2,st),(opp,0xae,1,victim_flag),(item,4,1,typ)):pack(mem,ptr+off,n,val)
                r,_,_=execute(code,base,sel,ret,{4:actor,29:stack,31:ret},mem)
                effective=21 if victim_flag else 23 if typ==12 else st
                expected={21:(155,163),22:(149,157),23:(156,164)}[effective][kind==1]-shift
                assert r[2]==expected,(name,st,typ,victim_flag,r[2],expected)
                r,_,_=execute(code,base,dr,ret,{4:actor,31:ret},mem)
                assert r[2]==(158 if kind==1 else 150)-shift
                cases+=1
    # Ground classifier directly consumes the grounded actor's orientation byte.
    for face in (0,1,2,255):
        r,_,_=execute(code,base,0x800bf0b8 if retail else 0x800c1ee8,0x800bf240 if retail else 0x800c2040,{16:opp,3:1},{opp+0x58:face})
        assert r[2]==(5 if face==1 else 6)
    # Original state handlers link discrete IDs. These are clip starts, not
    # proof of contact or compatible timing.
    checks=([(0x800c7db4,39),(0x800c7dcc,38),(0x800c70d8,57),(0x800c70f8,55),(0x800c90d0,84),(0x800c9100,85),(0x800c910c,86),(0x800c9594,60),(0x800c95ac,59)] if retail else
            [(0x800ca1b0,39),(0x800ca1c8,38),(0x800c96e0,57),(0x800cb3fc,78),(0x800cb42c,79),(0x800cb438,80),(0x800cb7a0,60),(0x800cb7b8,59)])
    for a,id in checks:assert w(a)==0x24050000|id,(name,hex(a),hex(w(a)),id)
    print(name, '14 default masks, 12 state handler pointers, 16 weapon button masks,',cases,'weapon attack and drop selector cases, four grounded orientation cases; passed')
if __name__=='__main__':
    assert len(sys.argv)==5
    verify(*sys.argv[1:3],True)
    verify(*sys.argv[3:5],False)
