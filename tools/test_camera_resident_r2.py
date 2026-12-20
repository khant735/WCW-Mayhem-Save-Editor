"""Instruction-level bootstrap + allocator initialisation and R2 PPF tests."""
import struct
import unittest
from pathlib import Path
import camera_override_note as n
import build_camera_resident_r2_ppf as r2
from build_camera_resident_decoder_ppf import patch_executable
from test_camera_resident_decoder import parse_ppf
from test_camera_override_note import execute
from inspect_mayhem_heap import free_blocks

BASE=0x80000000
class CPU:
    """Small MIPS-I interpreter with load and branch delays.
    BIOS string helpers/formatting/zeroing are safely stubbed, not a PS1.
    """
    def __init__(self,exe):
        self.mem=bytearray(b'\xa5'*0x200000)
        self.mem[0x10000:0x10000+len(exe)-2048]=exe[2048:]
        self.r=[0]*32
        self.pending=None
        self.r[31]=0x80000100
    def loc(self,addr,size):
        assert BASE<=addr<=BASE+len(self.mem)-size,hex(addr)
        assert addr%size==0,hex(addr)
        return addr-BASE
    def read(self,addr,size=4):
        p=self.loc(addr,size);return int.from_bytes(self.mem[p:p+size],'little')
    def write(self,addr,val,size=4):
        p=self.loc(addr,size);self.mem[p:p+size]=(val&((1<<(8*size))-1)).to_bytes(size,'little')
    def reg(self,n,val):
        if n:self.r[n]=val&0xffffffff
    def step(self,pc):
        w=self.read(pc)
        op,rs,rt,rd,sh,fn=w>>26,(w>>21)&31,(w>>16)&31,(w>>11)&31,(w>>6)&31,w&63
        imm=w&65535;si=imm if imm<32768 else imm-65536
        a,b=self.r[rs],self.r[rt]
        old,self.pending=self.pending,None
        if old:self.reg(*old)
        addr=(a+si)&0xffffffff
        if op==0:
            if fn==8:return a
            v={0:lambda:b<<sh,2:lambda:b>>sh,33:lambda:a+b,35:lambda:a-b,
               36:lambda:a&b,37:lambda:a|b,39:lambda:~(a|b),43:lambda:int(a<b)}
            assert fn in v,(hex(pc),hex(w));self.reg(rd,v[fn]())
        elif op in (8,9):self.reg(rt,addr)
        elif op==10:self.reg(rt,int((a if a<0x80000000 else a-0x100000000)<si))
        elif op==12:self.reg(rt,a&imm)
        elif op==13:self.reg(rt,a|imm)
        elif op==15:self.reg(rt,imm<<16)
        elif op in (2,3):
            if op==3:self.reg(31,pc+8)
            return (pc&0xf0000000)|((w&0x3ffffff)<<2)
        elif op in (4,5):return pc+4+4*si if (a==b)==(op==4) else pc+8
        elif op in (33,35,36,37):
            val=self.read(addr,{33:2,35:4,36:1,37:2}[op])
            self.pending=(rt,val-65536 if op==33 and val>=32768 else val)
        elif op in (40,41,43):self.write(addr,b,{40:1,41:2,43:4}[op])
        else:raise AssertionError((hex(pc),hex(w)))
        return None
    def cstring(self,addr):
        p=addr-BASE;return bytes(self.mem[p:self.mem.index(0,p)])
    def write_bytes(self,addr,data):
        p=self.loc(addr,1);assert p+len(data)<=len(self.mem)
        self.mem[p:p+len(data)]=data
    def stub(self,pc):
        a,b,c=self.r[4:7]
        if pc==0x8005D640:
            # Native arena name formatting only, verified formats use %s.
            fmt=self.cstring(b);assert fmt.count(b'%s')==1 and fmt.count(b'%')==1,fmt
            s=fmt.replace(b'%s',self.cstring(c));self.write_bytes(a,s+b'\0');self.reg(2,len(s))
        elif pc==0x8005D540:self.write_bytes(a,self.cstring(b)+b'\0');self.reg(2,a)
        elif pc==0x8005D580:self.reg(2,len(self.cstring(a)))
        elif pc==0x80072300:self.write_bytes(a,bytes(b));self.reg(2,a)
        else:return False
        return True
    def run(self,start,stop,limit=200000):
        pc=start
        for j in range(limit):
            if pc==stop:return
            if self.stub(pc):pc=self.r[31];continue
            target=self.step(pc)
            if target is None:pc+=4
            else:
                assert self.step(pc+4) is None
                pc=target
        raise AssertionError('instruction limit')

def apply(exe,patch):
    buf=bytearray(exe)
    for offset,data in parse_ppf(patch):
        sector,within=divmod(offset,2352)
        assert 24<=within<=2072-len(data)
        location=(sector-r2.LBA)*2048+within-24
        assert 0<=location<=len(buf)-len(data)
        buf[location:location+len(data)]=data
    return bytes(buf)

class Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.exe=Path('upload/01-SLUS_009.63').read_bytes()
        cls.r1=patch_executable(cls.exe)
        cls.patch,cls.undo=r2.build(cls.exe)
        cls.new=apply(cls.r1,cls.patch)
        cls.stockcpu=CPU(cls.r1);cls.newcpu=CPU(cls.new)
        for cpu in (cls.stockcpu,cls.newcpu):
            cpu.run(r2.BOOT_START,0x800575E0)
        cls.bootpayload=bytes(cls.newcpu.mem[r2.RAM_START-BASE:r2.RAM_END-BASE])
    def test_boot_equivalence(self):
        old,new=self.stockcpu,self.newcpu
        for reg in (4,5,28,29,30,31):self.assertEqual(old.r[reg],new.r[reg])
        self.assertEqual(new.r[29],0x80200000)
        self.assertEqual(new.r[4],0x800B08E4)
        self.assertLess(new.r[4]+new.r[5],r2.RAM_START)
        self.assertEqual(new.mem[0x98740:0xb08e0],old.mem[0x98740:0xb08e0])
        self.assertEqual(new.mem[0x98744:0xb08e0],bytes(0xb08e0-0x98744))
        self.assertEqual(self.bootpayload,r2.expected_payload())
        self.assertEqual(old.mem[0x1feff0:0x1ff000],new.mem[0x1feff0:0x1ff000])
        self.assertEqual(old.mem[0x1ff800:],new.mem[0x1ff800:])
    def test_native_heap_construction(self):
        # Run stock native allocator constructor instructions including block
        # and sentinel writers; only standard memory/string helpers stubbed.
        for exe,upper in ((self.r1,r2.RAM_END),(self.new,r2.RAM_START)):
            cpu=CPU(exe)
            cpu.run(r2.BOOT_START,0x800575E0)
            cpu.r[29]-=72 # exact three 24-byte frames of startup callers
            cpu.run(r2.HEAP_START,0x80015320)
            self.assertEqual(cpu.read(0x800AE1A0),r2.NATIVE_BASE+16)
            self.assertEqual(cpu.read(0x800AE1A4),r2.NATIVE_BASE+16)
            self.assertEqual(cpu.read(r2.NATIVE_BASE+16+8),r2.NATIVE_BASE)
            self.assertLess(cpu.read(r2.NATIVE_BASE+16+12),upper)
            blocks=free_blocks(cpu.mem)
            self.assertEqual(len(blocks),1)
            self.assertLessEqual(blocks[0][0]+16+blocks[0][1],upper)
            if upper==r2.RAM_START:
                self.assertEqual(cpu.read(r2.POINTER),r2.RAM_START)
                self.assertEqual(cpu.mem[0x1ff000:0x1ff800],r2.expected_payload())
                self.newblocks=blocks
            else:
                self.assertEqual(cpu.read(r2.POINTER),0)
                self.oldblocks=blocks
        self.assertEqual(self.oldblocks[0][0],self.newblocks[0][0])
        self.assertEqual(self.oldblocks[0][1]-self.newblocks[0][1],2048)
    def test_p2_visible_override(self):
        rows=n.decode_executable(self.exe)
        for row in rows:
            idx=row['preset'];stock=bytes.fromhex(row['decoded_hex'])
            result,sites=execute(idx,bytes(n.SIZE),self.bootpayload,True,self.exe,
                                 resident=True,payload_address=r2.RAM_START)
            desired=bytearray(stock)
            if idx==2:
                self.assertEqual(struct.unpack_from('<i',stock,24)[0]>>9,1766)
                struct.pack_into('<i',desired,24,r2.RAW_Y)
                self.assertEqual(struct.unpack_from('<i',result,24)[0]>>9,2200)
            self.assertEqual(result,desired)
            self.assertEqual(sites,[24] if idx==2 else [])
    def test_ppf_undo_and_dependencies(self):
        self.assertEqual(apply(self.new,self.undo),self.r1)
        self.assertEqual(apply(self.exe,self.patch),self.new)
        self.assertEqual(apply(self.new,self.patch),self.new)
        actual={offset+i for offset,data in parse_ppf(self.patch) for i in range(len(data))}
        for p in Path('chat_files').glob('*/Mayhem-USA-Camera-Debug-Menu-V8E*.ppf'):
            self.assertFalse(actual&{offset+i for offset,data in parse_ppf(p.read_bytes()) for i in range(len(data))})
    def test_reserved_range_and_branch_references(self):
        for name,base,header in [('01-SLUS_009.63',0x80010000,2048),
                   ('02-GAME.OVR',0x800B08E0,0),('03-FLUFF.OVR',0x800B08E0,0)]:
            d=Path('upload',name).read_bytes()[header:]
            for j,(w,) in enumerate(struct.iter_unpack('<I',d)):
                pc=base+j*4
                self.assertFalse(r2.RAM_START<=w<r2.RAM_END)
                self.assertFalse(r2.RAM_START+0x20000000<=w<r2.RAM_END+0x20000000)
                # No direct literal jumps into modified boot or heap interiors
                if w>>26 in (2,3):
                    dest=(pc&0xf0000000)|((w&0x3ffffff)<<2)
                    self.assertFalse(r2.BOOT_START<dest<r2.BOOT_END)
                    self.assertFalse(r2.HEAP_START<dest<r2.HEAP_END)

if __name__=='__main__':unittest.main(verbosity=2)
