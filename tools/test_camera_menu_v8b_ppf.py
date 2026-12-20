"""Instruction-level tests for V8B; native callbacks are modeled, not emulated."""
import itertools
import struct
import unittest
from pathlib import Path
import build_camera_menu_v8b_ppf as p

def signed(v,bits):
    return v-(1<<bits) if v&(1<<(bits-1)) else v

class CPU:
    def __init__(self):
        self.m={};self.r=[0]*32;self.pending=None
        self.r[22]=0x800a0000;self.r[23]=0x8009c460
        self.r[21]=1;self.r[30]=1;self.r[29]=0x801ff000
        self.code,self.labels=p.program()
        self.put(p.START,self.code);self.put(p.END,p.stamina_gate());self.put(p.GATE,p.gate(self.labels['probe']))
        self.put(p.GATE_END,struct.pack('<I',0x03c01021))
        self.put(p.TITLE,b'WCW Camera Note\0')
        self.put(0x800883c8,struct.pack('<I',0x80088360))
        self.put(0x80088384,struct.pack('<hhh',0,1766,-3072))
        self.put(0x80099df2,b'\x02')
        self.draws=[];self.calls=[];self.stores=[];self.input=[];self.colors=[]
        self.value(p.FONT_PTR,0x800a1330)
        self.value(0x800a1338,0x007fe1d2)
        self.put(self.r[29],b'\xa5'*64)
    def put(self,a,b):self.m.update((a+i,v) for i,v in enumerate(b))
    def get(self,a,n):return bytes(self.m.get(a+i,0) for i in range(n))
    def u(self,a,n):return int.from_bytes(self.get(a,n),'little')
    def value(self,a,v,n=4):self.put(a,(v&((1<<(8*n))-1)).to_bytes(n,'little'))
    def cstring(self,a):
        result=bytearray()
        while self.m.get(a,0):result.append(self.m[a]);a+=1
        return result.decode()
    def write(self,i,v):
        if i:self.r[i]=v&0xffffffff
    def one(self,w,pc):
        op=w>>26;rs=(w>>21)&31;rt=(w>>16)&31;rd=(w>>11)&31
        sh=(w>>6)&31;fn=w&63;x,y=self.r[rs],self.r[rt]
        old,self.pending=self.pending,None
        if old:self.write(*old)
        imm=signed(w&65535,16);addr=(x+imm)&0xffffffff
        if op==0:
            if fn==0:self.write(rd,y<<sh)
            elif fn==33:self.write(rd,x+y)
            elif fn==36:self.write(rd,x&y)
            else:raise AssertionError(hex(w))
        elif op==15:self.write(rt,(w&65535)<<16)
        elif op==9:self.write(rt,addr)
        elif op==12:self.write(rt,x&(w&65535))
        elif op==14:self.write(rt,x^(w&65535))
        elif op in (33,35,36):
            n={33:2,35:4,36:1}[op];v=self.u(addr,n)
            self.pending=(rt,signed(v,16) if op==33 else v)
        elif op in (40,43):
            n={40:1,43:4}[op];self.value(addr,y,n);self.stores.append((addr,n))
        elif op in (1,4,5,7):
            if op==1:
                assert rt==0;take=signed(x,32)<0
            elif op==7:take=signed(x,32)>0
            else:take=(x==y)==(op==4)
            return pc+4+4*imm if take else pc+8
        elif op in (2,3):
            if op==3:self.write(31,pc+8)
            return 0x80000000|((w&0x3ffffff)<<2)
        else:raise AssertionError(hex(w))
        return None
    def buttons(self,select=0,x=0,raw=0):
        self.value(0x8009e580,select);self.value(0x8009e5b0,x)
        self.value(0x8009e988,raw)
    def run(self,pc,stops):
        for _ in range(2000):
            if pc in stops:return pc
            assert p.START<=pc<p.FMT or p.END<=pc<p.STAMINA_BODY or p.GATE<=pc<p.GATE_END,hex(pc)
            w=self.u(pc,4);target=self.one(w,pc)
            if target is None:pc+=4;continue
            assert self.one(self.u(pc+4,4),pc+4) is None
            if w>>26==3:
                self.calls.append(target)
                if target==p.DRAW:
                    self.draws.append((self.cstring(self.r[4]),self.r[5],self.r[6]))
                    self.colors.append(self.u(self.u(p.FONT_PTR,4)+8,4))
                elif target==p.SPRINTF:
                    fmt=self.cstring(self.r[5])
                    args=[signed(v,32) for v in (self.r[6],self.r[7],self.u(self.r[29]+16,4),self.u(self.r[29]+20,4))]
                    self.put(self.r[4],(fmt%tuple(args)).encode()+b'\0')
                elif target==0x80088130:
                    assert self.u(self.u(p.FONT_PTR,4)+8,4)==0x007fe1d2
                    assert self.input,'menu failed to close'
                    self.buttons(*self.input.pop(0))
                elif target in (0x8002CEA4,0x800D4FB0):pass
                else:raise AssertionError(hex(target))
                for reg in list(range(2,16))+[24,25]:self.r[reg]=0xfeedface
                target=pc+8
            pc=target
        raise AssertionError('did not reach expected continuation')

class Tests(unittest.TestCase):
    def test_gate_equivalence(self):
        for flag,bit,timer,special,busy in itertools.product((0,1),(0,0x10000),(-1,1),(-1,0),(0,1)):
            h=CPU();h.value(0x8009c46f,flag,1);h.value(0x8009cfb4,bit);h.value(0x8009ac20,timer,2)
            h.value(0x8009c3e0,special,2);h.value(0x800d71c4,busy)
            target=h.run(p.GATE,{p.NORMAL,p.NATIVE_CHECK})
            expected=p.NORMAL if not(flag or bit or timer>0 or special>=0) else p.NATIVE_CHECK
            self.assertEqual(target,expected)
            self.assertEqual(0x800D4FB0 in h.calls,not(flag or bit or timer>0) and special>=0 and not busy)
            self.assertEqual(h.stores,[])
    def test_menu_toggle_and_close(self):
        h=CPU();h.value(0x8009c3e0,-1,2);h.buttons(1,0,1)
        h.input=[(2,0,1),(0,0,0),(0,1,0x4000),(0,2,0x4000),(0,0,0),(1,0,1)]
        self.assertEqual(h.run(p.GATE,{p.CLEANUP}),p.CLEANUP)
        self.assertEqual(h.u(p.STATE,1),1)
        self.assertEqual(h.u(0x8009d16c,1),1)
        self.assertEqual(h.calls.count(0x8002CEA4),1)
        self.assertEqual(set(h.stores),{(0x8009d16c,1),(p.STATE,1),(0x800a133a,1)})
        self.assertTrue(all(c==0x0000e1d2 for c in h.colors))
        self.assertEqual(h.u(0x800a1338,4),0x007fe1d2)
        self.assertTrue(all(t[0]=='WCW Camera Note' for t in h.draws))
        h.draws.clear();h.stores.clear()
        self.assertEqual(h.run(h.labels['hud'],{p.RESUME}),p.RESUME)
        self.assertEqual(h.draws,[('P2 X0 Y1766 Z-3072',12,48)])
        self.assertEqual(h.colors[-1],0x007fe100)
        self.assertEqual(h.u(0x800a1338,4),0x007fe1d2)
        self.assertEqual(h.r[29],0x801ff000)
        self.assertEqual(h.get(h.r[29],64),b'\xa5'*64)
        self.assertFalse(any(a>=h.r[29] for a,n in h.stores))
        # Holding the closing SELECT cannot reopen the menu.
        h.buttons(2,0,1);h.calls.clear()
        self.assertEqual(h.run(p.GATE,{p.NORMAL}),p.NORMAL)
        self.assertEqual(h.calls,[])
        # Reopen and turn HUD off.
        h.buttons(1,0,1);h.input=[(0,0,0),(0,1,0x4000),(1,0,1)]
        h.run(p.GATE,{p.CLEANUP})
        self.assertEqual(h.u(p.STATE,1),0)
        h.draws.clear();h.run(h.labels['hud'],{p.RESUME})
        self.assertEqual(h.draws,[])
    def test_chords_and_guard(self):
        for select,raw in ((0,0),(1,9),(1,0x4001),(2,1)):
            h=CPU();h.value(0x8009c3e0,-1,2);h.buttons(select,0,raw)
            self.assertEqual(h.run(p.GATE,{p.NORMAL}),p.NORMAL)
            self.assertFalse(h.calls)
        h=CPU();h.value(0x8009c46f,1,1);h.buttons(1,0,1)
        self.assertEqual(h.run(p.GATE,{p.NATIVE_CHECK}),p.NATIVE_CHECK)
        self.assertFalse(h.calls)
    def test_null_camera(self):
        h=CPU();h.value(p.STATE,1,1);h.value(0x800883c8,0)
        h.run(h.labels['hud'],{p.RESUME})
        self.assertFalse(h.draws)
    def test_stamina_gate_equivalence(self):
        for flags,hidden,a,b in itertools.product((0,0x1000,0x2000,0x3000),(0,1),(0,1),(0,1)):
            h=CPU();h.value(0x8009cfb4,flags);h.value(h.r[29]+0x308,hidden,1)
            h.value(0x800d72e4,a);h.value(0x800d71c4,b)
            expected=p.STAMINA_BODY if flags&0x2000 and not hidden and (a or b) else p.STAMINA_SKIP
            self.assertEqual(h.run(p.END,{p.STAMINA_BODY,p.STAMINA_SKIP}),expected)
            self.assertEqual(h.stores,[])
    def test_patch_undo_and_ranges(self):
        path=Path('upload/02-GAME.OVR')
        if not path.exists():self.skipTest('local verified retail overlay unavailable')
        old=path.read_bytes();new=p.patch_overlay(old)
        patches=list(p.data_records(new));undo=list(p.data_records(old))
        def apply(raw,records):
            out=bytearray(raw)
            for off,b in records:
                pos=(off//2352-p.LBA)*2048+off%2352-24
                out[pos:pos+len(b)]=b
            return bytes(out)
        self.assertEqual(apply(old,patches),new)
        self.assertEqual(apply(new,undo),old)
        self.assertEqual(new[p.GATE_END-p.BASE:p.GATE_END-p.BASE+4],old[p.GATE_END-p.BASE:p.GATE_END-p.BASE+4])
        self.assertEqual(new[0x800B5B68-p.BASE:0x800B5C5C-p.BASE],old[0x800B5B68-p.BASE:0x800B5C5C-p.BASE])
        self.assertEqual(new[p.STAMINA_BODY-p.BASE:p.STAMINA_BODY-p.BASE+16],old[p.STAMINA_BODY-p.BASE:p.STAMINA_BODY-p.BASE+16])

if __name__=='__main__':unittest.main()
