"""Local bounded MIPS table-routine tracer; not a PS1 emulator or game build."""
import struct,sys,json
from pathlib import Path
from mayhem_caw_tables import *
MASK=0xffffffff
BASE=0x80000000
END=0x801f0000
BUF=0x801e0000

def signed(x,bits=32):
    x &= (1<<bits)-1
    return x-(1<<bits) if x>>(bits-1) else x

class Trace:
    def __init__(self,main,fluff):
        self.mem=bytearray(0x200000)
        self.put(main.base,main.data)
        self.put(fluff.base,fluff.data)
        self.w(0x8009AB40,2,0) # offline mode, no preview renderer
        self.w(0x8009A768,4,0x801d0000) # synthetic CAW record
        self.hooks=set();self.events=[]
        self.native_hooks={};self.extra_ranges=[];self.instruction_budget=30000;self.observer=None
    def pos(self,a,n):
        i=a-BASE
        if i<0 or i+n>len(self.mem): raise ValueError(f'unmapped {a:#x} size {n}')
        return i
    def put(self,a,b):
        i=self.pos(a,len(b));self.mem[i:i+len(b)]=b
    def r(self,a,n=4):
        i=self.pos(a,n);return int.from_bytes(self.mem[i:i+n],'little')
    def w(self,a,n,v): self.put(a,(v&((1<<(8*n))-1)).to_bytes(n,'little'))
    def string(self,a):
        i=self.pos(a,1);end=self.mem.find(0,i,min(i+256,len(self.mem)))
        if end<0:raise ValueError(f'unterminated {a:#x}')
        return bytes(self.mem[i:end])
    def call(self,pc,*args):
        R=[0]*32;R[4:4+len(args)]=args; R[29]=0x801ff000;R[31]=END
        p2=pc+4; pending=None;lo=hi=0
        for step in range(self.instruction_budget):
            if pc==END:return R[2]
            if self.observer:self.observer(pc,R)
            if pc in self.native_hooks:
                self.hooks.add(pc)
                self.native_hooks[pc](R)
                pc=R[31];p2=pc+4;pending=None;continue
            if pc==0x8003E160:self.events.append((R[4],R[5],R[6]&255))
            if pc in (0x8003D1BC,0x8005D580,0x8005D640):
                self.hooks.add(pc)
                if pc==0x8003D1BC: R[2]=0 # disc-only skin package load; no layer writes
                elif pc==0x8005D580:R[2]=len(self.string(R[4]))
                else:
                    fmt=self.string(R[5]);first=self.string(R[6]);num=R[7]
                    if fmt==b'%s%c%s':out=first+bytes([num])+self.string(self.r(R[29]+16))
                    elif fmt==b'%s%d%s':out=first+str(num).encode()+self.string(self.r(R[29]+16))
                    elif fmt==b'%s%d':out=first+str(num).encode()
                    else: raise ValueError(f'unhandled formatter {fmt!r}')
                    self.put(R[4],out+b'\0');R[2]=len(out)
                pc=R[31];p2=pc+4;continue
            # no calls outside appearance/record helper ranges unless explicitly hooked
            if not (0x8003C4A0<=pc<0x8003E528 or 0x80024240<=pc<0x80024470 or any(lo<=pc<hi for lo,hi in self.extra_ranges)):
                raise ValueError(f'unexpected instruction {pc:#x}')
            w=self.r(pc);op=w>>26;rs=(w>>21)&31;rt=(w>>16)&31;rd=(w>>11)&31;sh=(w>>6)&31;fn=w&63;u=w&65535;s=signed(u,16);a,b=R[rs],R[rt]
            nxt=p2+4; write=None; load=None
            def wr(k,v):
                nonlocal write
                if k:write=(k,v&MASK)
            def branch(cond):
                nonlocal nxt
                if cond:nxt=(pc+4+s*4)&MASK
            if w==0:pass
            elif op==0:
                vals={0:lambda:b<<sh,2:lambda:b>>sh,3:lambda:signed(b)>>sh,4:lambda:b<<(a&31),6:lambda:b>>(a&31),7:lambda:signed(b)>>(a&31),0x10:lambda:hi,0x12:lambda:lo,0x20:lambda:a+b,0x21:lambda:a+b,0x22:lambda:a-b,0x23:lambda:a-b,0x24:lambda:a&b,0x25:lambda:a|b,0x26:lambda:a^b,0x27:lambda:~(a|b),0x2a:lambda:int(signed(a)<signed(b)),0x2b:lambda:int(a<b)}
                if fn in vals:wr(rd,vals[fn]())
                elif fn in (8,9):
                    nxt=a
                    if fn==9:wr(rd,pc+8)
                elif fn in (0x18,0x19):
                    x=(signed(a)*signed(b) if fn==0x18 else a*b)&((1<<64)-1);lo=x&MASK;hi=x>>32
                elif fn in (0x1a,0x1b):
                    if b==0:raise ValueError('division by zero')
                    aa,bb=(signed(a),signed(b)) if fn==0x1a else (a,b);v=abs(aa)//abs(bb);v=-v if (aa<0)!=(bb<0) else v;lo=v&MASK;hi=(aa-v*bb)&MASK
                else: raise ValueError(f'unknown special {w:08x} at {pc:#x}')
            elif op in (2,3):
                nxt=((pc+4)&0xf0000000)|((w&0x3ffffff)<<2)
                if op==3:wr(31,pc+8)
            elif op==1:
                if rt not in (0,1):raise ValueError(f'branch variant {w:08x}')
                branch(signed(a)<0 if rt==0 else signed(a)>=0)
            elif op in (4,5,6,7):branch({4:a==b,5:a!=b,6:signed(a)<=0,7:signed(a)>0}[op])
            elif op in (8,9):wr(rt,a+s)
            elif op==10:wr(rt,int(signed(a)<s))
            elif op==11:wr(rt,int(a<(s&MASK)))
            elif op==12:wr(rt,a&u)
            elif op==13:wr(rt,a|u)
            elif op==14:wr(rt,a^u)
            elif op==15:wr(rt,u<<16)
            elif op in (0x20,0x21,0x23,0x24,0x25):
                n={0x20:1,0x21:2,0x23:4,0x24:1,0x25:2}[op];v=self.r((a+s)&MASK,n)
                if op in (0x20,0x21):v=signed(v,n*8)
                if rt:load=(rt,v&MASK)
            elif op in (0x28,0x29,0x2b):self.w((a+s)&MASK,{0x28:1,0x29:2,0x2b:4}[op],b)
            else:raise ValueError(f'unknown {w:08x} at {pc:#x}')
            if pending:R[pending[0]]=pending[1]
            if write:R[write[0]]=write[1]
            pending=load;R[0]=0;pc,p2=p2,nxt
        raise ValueError('instruction budget exhausted')

    def layers(self,groups):
        vals={}
        for g in groups:
            group=g['group']; d=self.r(GROUP_TABLE+4*group);p=self.r(d+4)
            for l in g['layers']:vals[(group,l['layer'])]=self.r(p+5*l['layer'],1)
        return vals
    def resolve(self,g,l):
        self.put(BUF,b'\0'*16);v=self.call(0x8003DAAC,g,l,BUF,0)
        return self.string(BUF).decode('ascii').strip() if v&255 else None

