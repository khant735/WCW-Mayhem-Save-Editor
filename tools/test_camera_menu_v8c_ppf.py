"""Instruction-level V8C tests. Native draws and yields are modeled."""
import itertools, struct, unittest
from pathlib import Path
import build_camera_menu_v8c_ppf as p
import build_camera_menu_v8b_ppf as b8
from test_camera_menu_v8b_ppf import CPU as BaseCPU, signed

class CPU(BaseCPU):
    def __init__(self):
        super().__init__()
        self.code,self.labels=p.program()
        self.put(p.START,self.code);self.put(p.GATE,b8.gate(self.labels['probe']))
        nav,labels=p.nav();self.put(p.NAV,nav);self.put(p.EXT,p.actions());self.put(p.RENDER,p.render(labels['yield']))
        self.frames=[];self.input=[]
        # Check preservation of registers not dead at native cleanup.
        self.r[17]=0x12345678;self.r[18]=0x23456789
        self.value(0x800a1338,0x9a7fe1d2)
    def buttons(self,select=0,x=0,raw=0):
        # Compatibility with prior gate tests.
        self.value(0x8009e580,select);self.value(0x8009e5b0,x)
        self.value(0x8009e988,raw)
    def press(self,raw,count=1):
        self.value(0x8009e988,raw)
        for k in range(16):self.value(0x8009e580+4*k,count if raw&(1<<k) else 0)
    def one(self,w,pc):
        op=w>>26;rs=(w>>21)&31;rt=(w>>16)&31;rd=(w>>11)&31;fn=w&63
        if op in (11,13) or (op==0 and fn in (2,8,35,37,38)):
            x,y=self.r[rs],self.r[rt];old,self.pending=self.pending,None
            if old:self.write(*old)
            if op==11:self.write(rt,int(x<(signed(w&65535,16)&0xffffffff)))
            elif op==13:self.write(rt,x|(w&65535))
            elif fn==2:self.write(rd,y>>((w>>6)&31))
            elif fn==8:return x
            elif fn==35:self.write(rd,x-y)
            elif fn==37:self.write(rd,x|y)
            elif fn==38:self.write(rd,x^y)
            return None
        return super().one(w,pc)
    def run(self,pc,stops):
        for _ in range(60000):
            if pc in stops:return pc
            assert (p.START<=pc<p.FMT or p.END<=pc<p.STAMINA_BODY or p.GATE<=pc<p.GATE_END
                    or p.NAV<=pc<p.NAV_END or p.EXT<=pc<p.TABLE),hex(pc)
            w=self.u(pc,4);target=self.one(w,pc)
            if target is None:pc+=4;continue
            assert self.one(self.u(pc+4,4),pc+4) is None
            if w>>26==3 and target!=p.COLOUR:
                self.calls.append(target)
                if target==p.DRAW:
                    self.draws.append((self.cstring(self.r[4]),self.r[5],self.r[6]))
                    self.colors.append(self.u(self.u(p.FONT_PTR,4)+8,4))
                elif target==p.SPRINTF:
                    fmt=self.cstring(self.r[5]);args=[signed(v,32) for v in (self.r[6],self.r[7],self.u(self.r[29]+16,4),self.u(self.r[29]+20,4))]
                    self.put(self.r[4],(fmt%tuple(args)).encode()+b'\0')
                elif target==0x80088130:
                    assert self.u(self.u(p.FONT_PTR,4)+8,4)==0x9a7fe1d2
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

SEL,UP,RIGHT,DOWN,LEFT,TRI,X=1,4,8,16,32,0x400,0x1000
def open_menu(h,inputs):
    h.value(0x8009c3e0,-1,2);h.press(SEL);h.input=inputs.copy()
    assert h.run(p.GATE,{p.CLEANUP})==p.CLEANUP
def palette(frame):return {t[0]:c&0xffffff for t,c in frame}
class Tests(unittest.TestCase):
    def test_navigation(self):
        h=CPU();open_menu(h,[(SEL,2),(0,0),(X,1),(X,2),(DOWN,1),(X,1),(DOWN,1),(UP,1),(TRI,1),(UP,1),(LEFT,1),(RIGHT,1),(DOWN,1),(SEL,1)])
        f=list(map(palette,h.frames))
        self.assertEqual(f[0]['HUD: OFF'],p.YELLOW)
        self.assertEqual(f[3]['HUD: ON'],p.YELLOW);self.assertEqual(f[4]['HUD: ON'],p.YELLOW)
        self.assertEqual(f[5]['Camera Mode'],p.YELLOW);self.assertEqual(f[5]['HUD: ON'],p.GREEN)
        for i in (6,7,8):
            self.assertEqual(f[i]['Automatic'],p.YELLOW)
            for name in ('Preset Lock','Freeze','Free Camera'):self.assertEqual(f[i][name],p.GREY)
        self.assertEqual(f[9]['Camera Mode'],p.YELLOW)
        self.assertEqual(f[10]['HUD: ON'],p.YELLOW);self.assertEqual(f[11]['HUD: OFF'],p.YELLOW)
        self.assertEqual(f[12]['HUD: ON'],p.YELLOW)
        self.assertEqual(f[-1]['Camera Mode'],p.YELLOW);self.assertEqual(h.u(p.STATE,1),1)
        self.assertEqual(h.r[29],0x801ff000);self.assertEqual(h.r[17:19],[0x12345678,0x23456789])
        self.assertEqual(h.u(p.FONT_PTR,4),0x800a1330);self.assertEqual(h.u(0x800a1338,4),0x9a7fe1d2)
        allowed={p.STATE,0x8009d16c,0x800a1338}
        self.assertTrue(all(a in allowed or 0x801fefc0<=a<0x801ff000 for a,n in h.stores))
        h.draws.clear();h.colors.clear()
        h.run(h.labels['hud'],{p.RESUME})
        self.assertEqual(h.draws,[('P2 X0 Y1766 Z-3072',12,48)])
        self.assertEqual(h.colors,[0x9a7fe100]);self.assertEqual(h.u(0x800a1338,4),0x9a7fe1d2)
    def test_wrap_chords_and_root_back(self):
        h=CPU();open_menu(h,[(TRI,1),(UP,1),(DOWN,1),(X|DOWN,1),(SEL|X,1),(X,2),(SEL,1)])
        f=list(map(palette,h.frames))
        self.assertEqual(f[1]['HUD: OFF'],p.YELLOW);self.assertEqual(f[2]['Camera Mode'],p.YELLOW)
        self.assertEqual(f[2]['HUD: OFF'],p.RED)
        self.assertTrue(all(x['HUD: OFF']==p.YELLOW for x in f[3:]))
        self.assertEqual(h.u(p.STATE,1),0)
    def test_mode_confirm_and_select_from_subpage(self):
        for inputs in ([(DOWN,1),(X,1),(SEL,1)],[(DOWN,1),(X,1),(X,1),(SEL,1)],[(DOWN,1),(X,1),(UP,1),(X,1),(SEL,1)]):
            h=CPU();open_menu(h,inputs)
            self.assertEqual(palette(h.frames[2])['Automatic'],p.YELLOW)
            self.assertEqual(h.u(p.STATE,1),0)
    def test_reject_unmapped_and_mode_adjust(self):
        h=CPU();open_menu(h,[(0x40,1),(0x8000,1),(DOWN,1),(LEFT,1),(RIGHT,1),(X,1),(LEFT,1),(RIGHT,1),(SEL,1)])
        f=list(map(palette,h.frames))
        self.assertEqual(f[2]['HUD: OFF'],p.YELLOW)
        self.assertEqual(f[5]['Camera Mode'],p.YELLOW)
        self.assertEqual(f[8]['Automatic'],p.YELLOW)
        self.assertEqual(h.u(p.STATE,1),0)
    def test_gate_and_stamina_guards(self):
        for flag,bit,timer,special,busy in itertools.product((0,1),(0,0x10000),(-1,1),(-1,0),(0,1)):
            h=CPU();h.value(0x8009c46f,flag,1);h.value(0x8009cfb4,bit);h.value(0x8009ac20,timer,2);h.value(0x8009c3e0,special,2);h.value(0x800d71c4,busy)
            expected=p.NORMAL if not(flag or bit or timer>0 or special>=0) else p.NATIVE_CHECK
            self.assertEqual(h.run(p.GATE,{p.NORMAL,p.NATIVE_CHECK}),expected)
        for flags,hidden,a,b in itertools.product((0,0x1000,0x2000,0x3000),(0,1),(0,1),(0,1)):
            h=CPU();h.value(0x8009cfb4,flags);h.value(h.r[29]+0x308,hidden,1)
            h.value(0x800d72e4,a);h.value(0x800d71c4,b)
            self.assertEqual(h.run(p.START,{p.STAMINA_SKIP}),p.STAMINA_SKIP)
            self.assertEqual(h.stores,[])

    def test_patch_undo(self):
        root=Path('upload');game=root/'02-GAME.OVR';main=root/'01-SLUS_009.63'
        if not game.exists() or not main.exists():self.skipTest('retail files absent')
        old=game.read_bytes();new=p.patch_overlay(old,main.read_bytes())
        def apply(data,patch):
            out=bytearray(data);i=56
            while i<len(patch):
                off,n=struct.unpack_from('<IB',patch,i);i+=5
                pos=(off//2352-p.LBA)*2048+off%2352-24
                out[pos:pos+n]=patch[i:i+n];i+=n
            self.assertEqual(i,len(patch));return bytes(out)
        self.assertEqual(apply(old,p.ppf(p.data_records(new))),new)
        self.assertEqual(apply(new,p.ppf(p.data_records(old))),old)
        self.assertEqual(new[p.STAMINA_SKIP-p.BASE:p.STAMINA_SKIP-p.BASE+16],old[p.STAMINA_SKIP-p.BASE:p.STAMINA_SKIP-p.BASE+16])
        self.assertEqual(new[0x800b5b68-p.BASE:0x800b5c5c-p.BASE],old[0x800b5b68-p.BASE:0x800b5c5c-p.BASE])
if __name__=='__main__':unittest.main()
