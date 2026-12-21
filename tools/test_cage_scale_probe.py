#!/usr/bin/env python3
"""Execute generated MIPS subset with explicit branch/load delays; loader is stubbed."""
import struct
import unittest
from build_cage_scale_probe import CAVE, LOADER, REGS, code

MASK=0xffffffff
def signed(n,bits=32):
    return n-(1<<bits) if n&(1<<(bits-1)) else n

class CPU:
    def __init__(self,pct,model,model_id=175,null=False):
        self.mem={}
        self.model=0x80120000
        self.sp=0x801ff000
        self.exit=0x8001d988
        self.reg=[0]*32
        self.pc=CAVE
        self.target=None
        self.load=None
        self.model_data=model
        self.null=null
        self.calls=0
        self.writes=[]
        self.args=(0x80111000,model_id,0,0,0)
        for addr,data in ((CAVE,code(pct)),(self.model,model),(self.sp-64,bytes(128))):
            self.mem.update({addr+i:x for i,x in enumerate(data)})
        for name,value in zip(("a0","a1","a2","a3"),self.args):
            self.reg[REGS[name]]=value
        self.reg[29]=self.sp;self.reg[31]=self.exit
        self.write(self.sp+16,4,self.args[4],log=False)
        for reg in range(16,24):self.reg[reg]=0x12340000+reg
    def read(self,addr,size):
        return int.from_bytes(bytes(self.mem[addr+i] for i in range(size)),"little")
    def write(self,addr,size,value,log=True):
        for i in range(size):
            if addr+i not in self.mem:raise AssertionError(f"unexpected write {addr+i:#x}")
            self.mem[addr+i]=(value>>(i*8))&255
        if log:self.writes.append((addr,size))
    def step(self):
        if self.pc==LOADER:
            self.calls+=1
            assert tuple(self.reg[i] for i in range(4,8))+(self.read(self.reg[29]+16,4),)==self.args
            # Caller-saved registers may be destroyed by the actual loader.
            for i in (2,3,4,5,6,7,8,9,10,11,12,13,14,15,24,25):self.reg[i]=0xdeadbeef
            self.reg[2]=0 if self.null else self.model
            self.pc=self.reg[31]
            return
        word=self.read(self.pc,4);op=word>>26;rs=word>>21&31;rt=word>>16&31;rd=word>>11&31;sh=word>>6&31;fn=word&63;imm=word&65535
        x,y=self.reg[rs],self.reg[rt]
        new_target,new_load,write=None,None,None
        if op==0:
            if fn==0:write=(rd,y<<sh)
            elif fn==2:write=(rd,y>>sh)
            elif fn==8:new_target=x
            elif fn==33:write=(rd,x+y)
            elif fn==35:write=(rd,x-y)
            elif fn==42:write=(rd,int(signed(x)<signed(y)))
            elif fn==43:write=(rd,int(x<y))
            else:raise AssertionError(hex(word))
        elif op in (4,5):
            cond=(x==y) if op==4 else (x!=y)
            new_target=self.pc+4+signed(imm,16)*4 if cond else self.pc+8
        elif op==3:
            write=(31,self.pc+8);new_target=((self.pc+4)&0xf0000000)|((word&0x3ffffff)<<2)
        elif op==9:write=(rt,x+signed(imm,16))
        elif op==11:write=(rt,int(x<(signed(imm,16)&MASK)))
        elif op==12:write=(rt,x&imm)
        elif op==13:write=(rt,x|imm)
        elif op==15:write=(rt,imm<<16)
        elif op in (33,35):
            value=self.read((x+signed(imm,16))&MASK,2 if op==33 else 4)
            if op==33:value=signed(value,16)
            new_load=(rt,value)
        elif op in (41,43):self.write((x+signed(imm,16))&MASK,2 if op==41 else 4,y)
        else:raise AssertionError(hex(word))
        # A load becomes visible AFTER the following instruction reads its inputs.
        if self.load and self.load[0]: self.reg[self.load[0]]=self.load[1]&MASK
        if write and write[0]:self.reg[write[0]]=write[1]&MASK
        self.load=new_load
        self.pc=self.target if self.target is not None else self.pc+4
        self.target=new_target
    def run(self):
        for _ in range(8000):
            if self.pc==self.exit:break
            self.step()
        else:raise AssertionError("timeout")
        assert self.calls==1 and self.reg[29]==self.sp and self.reg[31]==self.exit
        assert self.reg[2]==(0 if self.null else self.model)
        assert all(self.reg[i]==0x12340000+i for i in range(16,24))
        return bytes(self.mem[self.model+i] for i in range(len(self.model_data)))

def model(ys):
    b=bytearray(2048)
    struct.pack_into("<HHHH",b,0,0x163,1,1,120)
    struct.pack_into("<II",b,8,60,1020)
    struct.pack_into("<III",b,36,120,60,1020)
    for j,y in enumerate(ys):struct.pack_into("<hhhh",b,60+j*8,-500+j,y,700-j,0x4567)
    b[1020:]=bytes((i%251 for i in range(len(b)-1020)))
    return bytes(b)

class Test(unittest.TestCase):
    def test_y_only(self):
        for anchor in (-100,394,901):
            ys=[anchor+(j*31)%981 for j in range(120)]
            original=model(ys)
            for pct in (150,200):
                cpu=CPU(pct,original)
                expected=bytearray(original)
                for j,y in enumerate(ys):struct.pack_into("<h",expected,62+j*8,y+(y-anchor)*(pct-100)//100)
                self.assertEqual(cpu.run(),expected)
                self.assertEqual([(a-cpu.model,n) for a,n in cpu.writes if cpu.model<=a<cpu.model+len(original)],[(62+j*8,2) for j in range(120)])
    def test_reject(self):
        valid=model([394+j for j in range(120)])
        cases=[(valid,174,False),(valid,175,True),(model([-32000,32000]+[0]*118),175,False)]
        for off,val in ((0,0),(4,0),(36,121),(40,61),(40,0xfffffff0),(8,64),(12,1019)):
            bad=bytearray(valid);struct.pack_into("<I",bad,off,val);cases.append((bytes(bad),175,False))
        for pct in (150,200):
            for data,mid,null in cases:
                cpu=CPU(pct,data,mid,null)
                self.assertEqual(cpu.run(),data)
                self.assertFalse(any(cpu.model<=a<cpu.model+len(data) for a,n in cpu.writes))

if __name__=="__main__":unittest.main()
