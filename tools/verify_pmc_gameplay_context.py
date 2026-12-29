"""Bounded, read-only native taunt and mirror flag audit of user-supplied files.
Usage: python tools/verify_pmc_gameplay_context.py retail-game retail-exe july-game july-exe
Only the selected integer instruction paths are executed; the loaded-ID test
is supplied as a fixture, not a game runtime. No game files are exported.
"""
import struct, sys
from pathlib import Path
from verify_prototype_pmc import read_exe, at

def signed(v,n):
    v &= (1<<n)-1
    return (v^(1<<(n-1)))-(1<<(n-1))

def execute(code,base,start,end,regs,mem,lookup=None,terminal=None):
    r=[0]*32
    for k,v in regs.items():r[k]=v
    pending=None;pc=start;calls=[];lo=0
    def load(a,n):return sum(mem.get(a+i,0)<<(8*i) for i in range(n))
    def store(a,n,v):
        for i in range(n):mem[a+i]=(v>>(8*i))&255
    for _ in range(12000):
        if pc==end or (isinstance(end,tuple) and pc in end):
            if terminal is not None:terminal.append(pc)
            return r,mem,calls
        if lookup and pc==lookup[0]:
            ident=signed(r[4],32);calls.append(ident)
            r[2]=int(ident in lookup[1]);pc=r[31];continue
        w=struct.unpack_from('<I',code,pc-base)[0]
        op=w>>26;rs=w>>21&31;rt=w>>16&31;rd=w>>11&31;sh=w>>6&31;fn=w&63
        a,b=r[rs],r[rt];i=signed(w,16);target=None
        if op==0:
            if fn==0:r[rd]=b<<sh
            elif fn==2:r[rd]=b>>sh
            elif fn==24:lo=(signed(a,32)*signed(b,32))&0xffffffff
            elif fn==18:r[rd]=lo
            elif fn==3:r[rd]=signed(b,32)>>sh
            elif fn==33:r[rd]=a+b
            elif fn==35:r[rd]=a-b
            elif fn==36:r[rd]=a&b
            elif fn==8:target=a
            elif fn==42:r[rd]=int(signed(a,32)<signed(b,32))
            else:raise AssertionError(hex(w))
        elif op in (2,3):
            if op==3:r[31]=pc+8
            target=(pc&0xf0000000)|((w&0x3ffffff)<<2)
        elif op==1 and rt in (0,1):
            if (signed(a,32)>=0)==bool(rt):target=pc+4+i*4
        elif op in (4,5):
            if (a==b)==(op==4):target=pc+4+i*4
        elif op==9:r[rt]=a+i
        elif op==10:r[rt]=int(signed(a,32)<i)
        elif op==11:r[rt]=int(a<(i&0xffffffff))
        elif op==12:r[rt]=a&(w&65535)
        elif op==13:r[rt]=a|(w&65535)
        elif op==15:r[rt]=(w&65535)<<16
        elif op in (32,33,35,36,37):
            a=(a+i)&0xffffffff
            r[rt]=signed(load(a,1),8) if op==32 else signed(load(a,2),16) if op==33 else load(a,4 if op==35 else 1 if op==36 else 2)
        elif op in (40,41,43):store((a+i)&0xffffffff,{40:1,41:2,43:4}[op],b)
        else:raise AssertionError((hex(pc),hex(w)))
        r[0]=0;r=[v&0xffffffff for v in r]
        pc=pc+4 if pending is None else pending;pending=target
    raise AssertionError('instruction bound')

def pack(mem,address,size,value):
    for i in range(size):mem[address+i]=(value>>(8*i))&255

def verify_default_pad(name, ex, code, base):
    # Both SDK paths complement the active-low pad packet halfword before polling.
    retail=name=='retail'
    table,init,poll,query,normal,packet = (
        (0x8008e338,0x8003bab4,0x80048be0,0x8003b834,0x80014e24,0x8006d1a8)
        if retail else
        (0x80092738,0x8003f3d4,0x8004bd40,0x8003f154,0x800163d4,0x8006ffc0))
    raw=struct.unpack_from('<16I',ex,table-0x80010000)
    assert raw==(1,8,16,32,64,128,256,512,1024,2048,4096,8192,16384,32768,0,0)
    def addr(hi,lo):return ((hi&65535)<<16)+signed(lo,16)
    mapping=addr(at(ex,init+4),at(ex,init+8))
    assert addr(at(ex,init+12),at(ex,init+16))==table
    assert at(ex,init+24)==0x8ca30000 and at(ex,init+40)==0xac430000
    assert at(ex,init+44)==0x28c20010
    assert addr(at(ex,poll-0x44),at(ex,poll-0x40))==mapping
    assert at(ex,poll+44)==0x01021024 and at(ex,poll+68)==0xac620000
    assert at(ex,poll+100)==0xac400000
    assert addr(at(ex,poll+16),at(ex,poll+20))==addr(at(ex,query+0x50),at(ex,query+0x54))
    getter=0x80000000|((at(ex,poll)&0x3ffffff)<<2)
    assert at(ex,getter+0x44)==0x94820004
    assert at(ex,packet+8)==0x00021027 and at(ex,packet+16)==0xa6020004
    for offset,index,mask in ((0,7,0x800),(0x60,1,0x2000),(0x80,0,0x1000),(0x160,13,0x10)):
        pc=normal+offset
        assert at(ex,pc)==(0x0c000000|((query>>2)&0x3ffffff))
        assert at(ex,pc+4)==(0x24050000|index if index else 0x00002821)
        assert at(ex,pc+24)==0x34420000|mask
    def ov(a):return struct.unpack_from('<I',code,a-base)[0]
    if not retail:
        assert ov(0x800bf6d8)==0x30420010 and ov(0x800bf710)==0x849001ec
    else:
        assert ov(0x800bc73c)==0x862300e8 and ov(0x800bc740)==0x24020004
        assert ov(0x800bc77c)==0x849001ec
    print(name, 'default pad anchors: R2->0800, Select->1000, Start->2000, Square->0010; pass')


def verify(name,game,exe,base,guard,guard_end,scan,end,lookup,mirror,mirror_end,transfer,transfer_end):
    code=Path(game).read_bytes();ex=read_exe(Path(exe))
    verify_default_pad(name,ex,code,base)
    # Verify the executable lookup is a non-null table pointer test, not a duration check.
    assert at(ex,lookup+8)==0x00042080 and at(ex,lookup+16)==0x8c820000 and at(ex,lookup+24)==0x0002102b
    actor,opponent,ownpch,otherpch=0x1000,0x2000,0x3000,0x4000
    for mask in (0,0x800,0x1000,0x1800,0x180f,0xffff):
        for threshold in (-1,0,199,200,201,32767):
            mem={actor+0xb6:99};pack(mem,actor+0x17c,4,opponent);pack(mem,opponent+0xd8,2,threshold)
            r,m,_=execute(code,base,guard,guard_end,{16:mask,17:actor},mem)
            assert m[actor+0xb6]==int(bool((mask&0x1800)==0x1800) and threshold<200)
            assert r[16]==(0x800 if mask&0x1800==0x1800 else mask)
    # A retail-only null-link guard. Do not execute July's unchecked dereference.
    if name=='retail':
        _,m,_=execute(code,base,guard,guard_end,{16:0x1800,17:actor},{})
        assert m[actor+0xb6]==0
    cases=0
    for steal in (0,1):
        for start in range(14):
            for available in [set(),*({100+i} for i in range(14)),{102,109}]:
                mem={actor+0xb6:steal};pack(mem,actor,4,ownpch);pack(mem,actor+0x17c,4,opponent);pack(mem,opponent,4,otherpch)
                for i in range(14):
                    pack(mem,ownpch+0x3c+22*i,2,100+i)
                    pack(mem,otherpch+0x3c+22*i,2,200+i)
                present={v+100*steal for v in available}
                r,_,calls=execute(code,base,scan,end,{18:actor,17:start},mem,(lookup,present))
                expected=next((100+100*steal+(start+i)%14 for i in range(14) if 100+100*steal+(start+i)%14 in present),-1)
                assert signed(r[2],32)==expected
                cases+=1
    # Retail skips -1 before lookup; July passes signed -1 to the helper.
    mem={actor+0xb6:0};pack(mem,actor,4,ownpch)
    for i in range(14):pack(mem,ownpch+0x3c+22*i,2,-1)
    r,_,calls=execute(code,base,scan,end,{18:actor,17:0},mem,(lookup,set()))
    assert signed(r[2],32)==-1 and (bool(calls)==(name=='July'))
    assert not calls or set(calls)=={-1}
    for flag in range(256):
        m={actor+0x8f:flag};pack(m,actor+0xd2,2,123)
        _,m,_=execute(code,base,transfer,transfer_end,{16:actor},m)
        assert m[actor+0x8e]==flag and m[actor+0xd0]==123
        for initial in (0,1,0xfe,0xff):
            _,m,_=execute(ex,0x80010000,mirror,mirror_end,{16:actor,17:flag,18:1},{actor+0x51:initial})
            assert m[actor+0x51]==((initial&0xfe)|int(flag!=0))
    print(name, '36 input/threshold cases;',cases,'cyclic source/availability cases; 256 pending transfers; 1024 mirror flag cases; pass')

if __name__=='__main__':
    assert len(sys.argv)==5
    verify('retail',*sys.argv[1:3],0x800b08e0,0x800bf540,0x800bf584,0x800c37c4,0x800c3870,0x80043964,0x80043dd0,0x80043df8,0x800c2794,0x800c27c0)
    verify('July',*sys.argv[3:5],0x800b4260,0x800c231c,0x800c2358,0x800c612c,0x800c61cc,0x80046d24,0x80047190,0x800471b8,0x800c5170,0x800c519c)
