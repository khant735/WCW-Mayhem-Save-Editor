"""Instruction-level tests for SELECT V7 including R3000 load/branch delays.
These tests are not a full console emulator and do not prove HUD cadence.
"""
import itertools
import struct
import unittest
from build_camera_select_v7_ppf import START,END,STATE,FORMAT,BASE,DRAW,SPRINTF,program,ppf,data_records,HOOK,RESUME,hook,patch_overlay,FRAME,INIT

class Harness:
    def __init__(self):
        self.memory={}
        self.put(START,program())
        self.put(HOOK,hook())
        self.put(0x800883c8,struct.pack('<I',0x80088360))
        self.put(0x80088384,struct.pack('<3h',0,1766,-3072))
        self.put(0x80099df2,b'\x02')
    def put(self,addr,data):
        self.memory.update((addr+i,v) for i,v in enumerate(data))
    def get(self,addr,n):
        return bytes(self.memory.get(addr+i,0) for i in range(n))
    def integer(self,addr,n):
        return int.from_bytes(self.get(addr,n),'little')
    def cstring(self,addr):
        out=bytearray()
        while self.memory.get(addr,0):
            out.append(self.memory[addr]); addr+=1
        return out.decode()
    @property
    def state(self):
        return self.integer(0x801ff000+STATE,1)
    def frame(self,mask=0,count=0,slot=0,hidden=0,player=0,pointer=0x80088360):
        self.put(0x8009cc7c,struct.pack('<h',slot))
        if 0<=slot<8:
            self.put(0x8009e988+slot*4,struct.pack('<I',0))
            self.put(0x8009e580+slot*64,struct.pack('<I',count))
        self.put(0x8009e988,struct.pack('<I',mask))
        self.put(0x800883c8,struct.pack('<I',pointer))
        r=[0]*32; r[29]=0x801ff000; r[18]=player
        self.put(r[29],b"\xa5"*64)
        self.put(r[29]+0x308,bytes([hidden]))
        draws=[]; pending=None; stores=[]
        def signed(v,bits):return v-(1<<bits) if v&(1<<(bits-1)) else v
        def write(reg,value):
            if reg: r[reg]=value&0xffffffff
        def exec_one(w,pc):
            nonlocal pending
            op=w>>26; rs=(w>>21)&31; rt=(w>>16)&31
            rd=(w>>11)&31; sh=(w>>6)&31; fn=w&63
            # Operands see the old value before a preceding load retires.
            x,y=r[rs],r[rt]; old,pending=pending,None
            if old: write(*old)
            imm=signed(w&65535,16); addr=(x+imm)&0xffffffff
            if op==0:
                if fn==0: write(rd,y<<sh)
                elif fn==2:write(rd,y>>sh)
                elif fn==33:write(rd,x+y)
                elif fn==37:write(rd,x|y)
                elif fn==38:write(rd,x^y)
                else:raise AssertionError(hex(w))
            elif op==15:write(rt,(w&65535)<<16)
            elif op==9:write(rt,addr)
            elif op==11:write(rt,int(x<(imm&0xffffffff)))
            elif op==12:write(rt,x&(w&65535))
            elif op==13:write(rt,x|(w&65535))
            elif op in (33,35,36):
                n={33:2,35:4,36:1}[op]; v=self.integer(addr,n)
                pending=(rt,signed(v,16) if op==33 else v)
            elif op in (40,43):
                n=1 if op==40 else 4
                self.put(addr,(y&((1<<(8*n))-1)).to_bytes(n,'little')); stores.append((addr,n))
            elif op in (4,5):
                return pc+4+4*imm if (x==y)==(op==4) else pc+8
            elif op in (2,3):
                if op==3:write(31,pc+8)
                return 0x80000000|((w&0x3ffffff)<<2)
            else:raise AssertionError(hex(w))
            return None
        pc=HOOK
        for _ in range(100):
            if pc==RESUME:
                assert r[29]==0x801ff000
                assert self.get(r[29],64)==b"\xa5"*64
                self.assert_writes(stores,r[29]); self.stores=stores; return draws
            assert START<=pc<FORMAT or pc==HOOK, f'execution outside code: {pc:x}'
            w=self.integer(pc,4); target=exec_one(w,pc)
            if target is None: pc+=4; continue
            assert exec_one(self.integer(pc+4,4),pc+4) is None
            if w>>26==3:
                if target==SPRINTF:
                    fmt=self.cstring(r[5])
                    args=[signed(v,32) for v in [r[6],r[7],self.integer(r[29]+16,4),self.integer(r[29]+20,4)]]
                    self.put(r[29]+4,struct.pack('<III',r[5],r[6],r[7]))
                    result=(fmt%tuple(args)).encode()+b'\0'
                    assert len(result)<=32
                    self.put(r[4],result)
                elif target==DRAW:draws.append((self.cstring(r[4]),r[5],r[6]))
                else:raise AssertionError(hex(target))
                for reg in list(range(2,16))+[24,25]:r[reg]=0xfeedface
                target=pc+8
            pc=target
        raise AssertionError('did not return to original code')
    @staticmethod
    def assert_writes(stores,sp):
        for addr,n in stores:
            assert (addr,n) in ((0x801ff000+STATE,1),(sp-64+16,4),(sp-64+20,4)),hex(addr)

class TestSelect(unittest.TestCase):
    def test_clean_toggle_and_repeat(self):
        h=Harness()
        self.assertEqual(h.frame(),[])
        for count in (1,1,2,3,3,4):
            self.assertEqual(h.frame(1,count),[])
            self.assertEqual(h.state,6)
        self.assertEqual(h.frame(),[('P2 X0 Y1766 Z-3072',12,48)])
        self.assertEqual(h.frame(),[('P2 X0 Y1766 Z-3072',12,48)])
        for count in (1,2,2):
            self.assertTrue(h.frame(1,count))
        self.assertEqual(h.frame(),[])
        self.assertEqual(h.state,0)
    def test_combo_never_toggles(self):
        # SELECT + R2 in either order, simultaneous, or another button.
        for other in (2,4,128,1024,4096,8192):
            for seq in [[(1|other,1),(1|other,2),(1,3),(0,0)],
                        [(1,1),(1|other,2),(1,3),(0,0)],
                        [(other,0),(1|other,1),(1,2),(0,0)],
                        [(1,1),(other,0),(0,0)]]:
                h=Harness()
                for mask,count in seq:
                    self.assertEqual(h.frame(mask,count),[])
                self.assertEqual(h.state,0)
    def test_slot_independent_and_pointer(self):
        for slot in (-1,0,1,2,3,8):
            for player in (0,1,2,3):
                h=Harness()
                self.assertEqual(h.frame(1,3,slot=slot,player=player),[])
                self.assertEqual(h.frame(slot=slot,player=player),[('P2 X0 Y1766 Z-3072',12,48)])
                self.assertEqual(h.frame(pointer=0),[])
                self.assertEqual(h.state,1)
                self.assertTrue(h.frame(1,5,slot=slot,player=player))
                self.assertEqual(h.frame(slot=slot,player=player),[])
    def test_state_writes_only_on_transition(self):
        h=Harness()
        for mask,expect in ((0,False),(1,True),(1,False),(0,True),(0,False),(0,False),(1,True),(1,False),(0,True),(0,False)):
            h.frame(mask)
            self.assertEqual((0x801ff000+STATE,1) in h.stores,expect)
    def test_exhaustive_input_sequences(self):
        # Independent state rule, including first observations where
        # the pad counter has already advanced (slower HUD than polling).
        for seq in itertools.product((0,1,128,129),repeat=5):
            h=Harness(); enabled=False; eligible=False; previous_select=False; held=0
            for raw in seq:
                select=bool(raw&1)
                held=held+2 if select else 0
                if raw==0:
                    enabled^=eligible; eligible=False
                elif raw==1:
                    if not previous_select:eligible=True
                else:eligible=False
                previous_select=select
                for _ in range(2):
                    draws=h.frame(raw,held)
                    self.assertEqual(bool(draws),enabled)
                    self.assertEqual(h.state,int(enabled)|2*int(eligible)|4*int(previous_select))
    def test_rapid_repeated_taps_and_long_holds(self):
        h=Harness()
        for cycle in range(10):
            for counter in (2,5,12,44):
                self.assertEqual(bool(h.frame(1,counter)), bool(cycle%2))
            self.assertEqual(bool(h.frame()), not bool(cycle%2))
        self.assertEqual(h.state,0)
    def test_chord_while_enabled_preserved(self):
        h=Harness(); h.frame(1,10); h.frame()
        for mask,count in ((129,3),(1,5),(1,20),(0,0),(128,0),(129,2),(1,7),(0,0)):
            self.assertTrue(h.frame(mask,count))
        self.assertEqual(h.state,1)
    def test_maximum_coordinate_width(self):
        h=Harness(); h.put(0x80099df2,b'\xff')
        h.put(0x80088384,struct.pack('<3h',-32768,-32768,-32768))
        h.frame(1)
        self.assertEqual(h.frame(),[('P255 X-32768 Y-32768 Z-32768',12,48)])
    def test_ppf_record(self):
        raw=bytearray(314244); raw[START-BASE:END-BASE]=program()
        struct.pack_into('<I',raw,FRAME-BASE,0x27BDFC90)
        struct.pack_into('<I',raw,INIT-BASE,0xA3A00368)
        raw[HOOK-BASE:HOOK-BASE+8]=hook()
        records=list(data_records(raw)); patch=ppf(records)
        self.assertEqual(patch[:6],b'PPF10\0')
        pos=56; parsed=[]
        while pos<len(patch):
            offset,n=struct.unpack_from('<IB',patch,pos); pos+=5
            parsed.append((offset,patch[pos:pos+n])); pos+=n
        self.assertEqual(parsed,records)
        self.assertEqual(len(records),4)
        self.assertEqual(records[2][1],program())
        self.assertEqual(records[3][1],hook())
        self.assertEqual(struct.unpack_from('<II',program()),(0x08000000|((END>>2)&0x3ffffff),0))
        self.assertEqual(records[0][1],struct.pack("<I",0x27BDFC90))
        self.assertEqual(records[1][1],struct.pack("<I",0xA3A00368))

if __name__=='__main__':unittest.main()
