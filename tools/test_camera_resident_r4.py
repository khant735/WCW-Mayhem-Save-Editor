"""Instruction-level R4 menu and final-camera hook, not full PS1 emulation."""
import struct,unittest
from pathlib import Path
import build_camera_resident_r4_ppf as p
import build_camera_resident_r3_ppf as r3
from test_camera_resident_r3 import CPU as R3CPU,GAME,EXE,V8E,PATCH as R3PATCH,NEW as R3GAME,NEWEXE as R3EXE,STOCK,apply,enter
from test_camera_menu_v8c_ppf import open_menu,palette,SEL,UP,DOWN,LEFT,RIGHT,TRI,X,signed
import build_camera_menu_v8c_ppf as v
from test_camera_resident_r2 import CPU as ResidentCPU,apply as apply2
import build_camera_resident_r2_ppf as r2
FLUFF=Path('upload/03-FLUFF.OVR').read_bytes()
PATCH,UNDO=p.build(GAME,EXE,FLUFF,V8E,R3PATCH)
R2EXE=apply2(EXE,r2.build(EXE)[0])
_,R3FULL=apply(R3GAME,R2EXE,R3PATCH)
NEW,NEWEXE=apply(R3GAME,R3FULL,PATCH)

class CPU(R3CPU):
    def __init__(self):
        super().__init__()
        for lo,hi in ((v.START,v.STAMINA_SKIP),(v.GATE,v.GATE_END),*r3.RANGES,(p.HELP,p.HELP_END)):
            self.put(lo,NEW[lo-r3.BASE:hi-r3.BASE])
    def run(self,pc,stops):
        for _ in range(2000000):
            if pc in stops:return pc
            assert any(lo<=pc<hi for lo,hi in ((v.START,v.FMT),(v.GATE,v.GATE_END),*r3.RANGES,(p.HELP,p.HELP_END))),hex(pc)
            ins=self.u(pc,4);target=self.one(ins,pc)
            if target is None:pc+=4;continue
            assert self.one(self.u(pc+4,4),pc+4) is None
            if ins>>26==3 and target!=r3.COLOUR:
                self.calls.append(target)
                if target==v.DRAW:
                    self.draws.append((self.cstring(self.r[4]),self.r[5],self.r[6]))
                    self.colors.append(self.u(self.u(v.FONT_PTR,4)+8,4))
                elif target==v.SPRINTF:
                    fmt=self.cstring(self.r[5]);n=fmt.count('%d')
                    args=[signed(x,32) for x in (self.r[6],self.r[7],self.u(self.r[29]+16,4),self.u(self.r[29]+20,4))]
                    self.put(self.r[4],(fmt%tuple(args[:n])).encode()+b'\0')
                elif target==r3.ENTRY:
                    preset,dest=self.r[4:6];assert 0<=preset<76 and dest%4==0
                    out=bytearray(STOCK[preset])
                    for j in range(6):
                        if self.mask(preset)&(1<<j):out[24*j:24*j+4]=self.get(r3.RAM_START+88+24*preset+4*j,4)
                    self.put(dest,out)
                elif target==r3.YIELD:
                    assert self.u(self.u(v.FONT_PTR,4)+8,4)==0x9a7fe1d2
                    self.frames.append(list(zip(self.draws,self.colors)))
                    self.draws.clear();self.colors.clear()
                    assert self.input,'menu never closed'
                    self.press(*self.input.pop(0))
                elif target in (0x8002CEA4,0x800D4FB0):pass
                else:raise AssertionError(hex(target))
                for reg in list(range(2,16))+[24,25]:self.r[reg]=0xfeedface
                target=pc+8
            pc=target
        raise AssertionError('did not reach expected continuation')
    def lock(self):return self.u(r3.RAM_START,1)
    def hud(self):
        self.value(v.STATE,1,1);self.draws.clear();self.colors.clear()
        self.run(0x800B5684,{v.RESUME})
        return self.draws[-1][0]

class CameraCPU(ResidentCPU):
    def __init__(self,lock,native,frontend=0,pointer=r3.RAM_START):
        super().__init__(NEWEXE)
        self.r[19]=0x800a0000;self.r[29]=0x801fe000
        self.write(0x8009c460,frontend,1);self.write(r3.POINTER,pointer)
        self.write(r3.RAM_START,lock,1);self.write(0x80099df2,native,1)
        self.write(0x80099f90,0x1234,2)
        self.evals=[]
    def step(self,pc):
        w=self.read(pc);op=w>>26
        if op==11:
            rs,rt=(w>>21)&31,(w>>16)&31
            a=self.r[rs];old,self.pending=self.pending,None
            if old:self.reg(*old)
            self.reg(rt,int(a<(signed(w&65535,16)&0xffffffff)))
            return None
        return super().step(pc)
    def stub(self,pc):
        if pc==p.EVALUATE:
            self.evals.append(tuple(self.r[4:7]))
            assert self.r[5]==0x80099e9c and self.r[6]==1
            # Distinct output marker: the actual native decoder is verified
            # independently; the complex camera evaluator is modeled here.
            self.write(0x80099e9c,self.r[4]+0x1000)
            return True
        return super().stub(pc)

class Tests(unittest.TestCase):
    def test_select_lock_and_release(self):
        h=CPU()
        open_menu(h,enter()+[(RIGHT,1)]*36+[(X,1),(SEL,1)])
        self.assertEqual(h.lock(),39)
        self.assertEqual(palette(h.frames[-1])['LCK P38'],0xffff)
        self.assertTrue(h.hud().startswith('P38 '))
        # Native changes its internal area ID; lock stays effective.
        h.value(0x80099df2,14,1)
        self.assertTrue(h.hud().startswith('P38 '))
        h.frames=[]
        open_menu(h,enter()+[(RIGHT,1),(SEL,1)])
        self.assertEqual(h.lock(),40)
        self.assertEqual(palette(h.frames[-1])['LCK P39'],0xffff)
        h.frames=[]
        open_menu(h,enter()+[(X,1),(SEL,1)])
        self.assertEqual(h.lock(),0)
        self.assertEqual(palette(h.frames[-1])['AUT P39'],0xffff)
        self.assertTrue(h.hud().startswith('P14 '))
    def test_wrap_edits_reset_and_input(self):
        h=CPU();h.value(0x80099df2,0,1)
        open_menu(h,enter()+[(LEFT,1),(X,1),(RIGHT,1),(RIGHT,2),(RIGHT|DOWN,1),
                             (DOWN,1),(RIGHT,1),(TRI,1),(SEL,1)])
        self.assertEqual(h.lock(),1);self.assertEqual(h.mask(0),1)
        expected=struct.unpack_from('<i',STOCK[0],0)[0]+32768
        self.assertEqual(h.field(0,0),expected)
        self.assertEqual(palette(h.frames[3])['AUT P75'],0xffff)
        self.assertEqual(palette(h.frames[4])['LCK P75'],0xffff)
        self.assertEqual(palette(h.frames[5])['LCK P0'],0xffff)
        self.assertEqual(palette(h.frames[6])['LCK P0'],0xffff)
        self.assertEqual(palette(h.frames[7])['LCK P0'],0xffff)
        self.assertEqual(palette(h.frames[-1])['CamEdit'],0xffff)
        self.assertEqual(h.r[29],0x801ff000)
    def test_original_editor_and_hud(self):
        h=CPU();open_menu(h,[(X,1)]+enter()+[(DOWN,1),(DOWN,1),(RIGHT,1),(SEL,1)])
        self.assertEqual(h.u(v.STATE,1),1)
        self.assertEqual(h.mask(2),2)
        self.assertEqual(h.field(2,1)>>9,1830)
        self.assertEqual(h.lock(),0)
        self.assertTrue(h.hud().startswith('P2 '))
        h.value(r3.RAM_START,255,1)
        self.assertTrue(h.hud().startswith('P2 '))
    def test_all_camera_ids_and_automatic_guards(self):
        for native in (2,12,14,38,50,75):
            for lock in range(1,77):
                c=CameraCPU(lock,native);c.run(p.HOOK,p.CONTINUE)
                # Execute first original continuation instruction to settle
                # displaced LH's R3000 load delay.
                c.step(p.CONTINUE)
                self.assertEqual(c.evals,[(lock-1,0x80099e9c,1)])
                self.assertEqual(c.read(0x80099df2,1),native)
                self.assertEqual(c.r[18],0x80099df0)
                self.assertEqual(c.r[2],0x1234)
        for lock,frontend,pointer in [(0,0,r3.RAM_START),(77,0,r3.RAM_START),(255,0,r3.RAM_START),(39,1,r3.RAM_START),(39,0,0)]:
            c=CameraCPU(lock,2,frontend,pointer);before=c.read(0x80099e9c)
            c.run(p.HOOK,p.CONTINUE);c.step(p.CONTINUE)
            self.assertEqual(c.evals,[]);self.assertEqual(c.read(0x80099e9c),before)
            self.assertEqual(c.read(0x80099df2,1),2)
            self.assertEqual(c.r[2],0x1234)
    def test_exact_undo(self):
        self.assertEqual(apply(NEW,NEWEXE,UNDO),(R3GAME,R3FULL))
        self.assertEqual(apply(NEW,NEWEXE,PATCH),(NEW,NEWEXE))
    def test_ram_and_static_audit(self):
        p.audit(EXE,GAME,FLUFF,[x.read_bytes() for x in Path('upload').glob('*.bin')])
if __name__=='__main__':unittest.main(verbosity=2)
