"""Actual R3 menu MIPS, modeled native draw/format/decode/yield/pause calls."""
from pathlib import Path
import struct,unittest
import build_camera_resident_r3_ppf as p
import build_camera_menu_v8c_ppf as v
import decode_retail_camera_presets as dec
from test_camera_menu_v8c_ppf import CPU as BaseCPU, signed, open_menu, palette, SEL,UP,RIGHT,DOWN,LEFT,TRI,X
from test_camera_resident_decoder import parse_ppf
from build_camera_resident_r2_ppf import BOOT_START,BOOT_END,original,boot_program
from build_camera_resident_decoder_ppf import EXE_BASE,LBA as EXE_LBA
ROOT=Path('upload')
GAME=(ROOT/'02-GAME.OVR').read_bytes()
EXE=(ROOT/'01-SLUS_009.63').read_bytes()
V8E=next(Path('chat_files').glob('*/Mayhem-USA-Camera-Debug-Menu-V8E.ppf')).read_bytes()
STOCK=[bytes.fromhex(row['decoded_hex']) for row in dec.decode_executable(EXE)]
OLD=p.v8e_image(GAME,V8E)
PATCH,UNDO=p.build(GAME,EXE,V8E)

def apply(game,exe,patch):
    g,e=bytearray(game),bytearray(exe)
    for off,data in parse_ppf(patch):
        lba,within=divmod(off,2352)
        assert 24<=within<=2072-len(data)
        if lba>=p.LBA:arr,base=g,p.LBA
        else:arr,base=e,EXE_LBA
        loc=(lba-base)*2048+within-24
        assert 0<=loc<=len(arr)-len(data)
        arr[loc:loc+len(data)]=data
    return bytes(g),bytes(e)
NEW,NEWEXE=apply(OLD,EXE,PATCH)
class CPU(BaseCPU):
    def __init__(self):
        super().__init__()
        for lo,hi in ((v.START,v.STAMINA_SKIP),(v.GATE,v.GATE_END),*p.RANGES):
            self.put(lo,NEW[lo-p.BASE:hi-p.BASE])
        self.value(p.POINTER,p.RAM_START)
        self.r[20]=0x456789ab
        self.put(p.RAM_START,bytes(2048))
    def one(self,w,pc):
        op=w>>26;rs=(w>>21)&31;rt=(w>>16)&31;rd=(w>>11)&31;fn=w&63
        if op==41 or (op==0 and fn in (3,4)):
            x,y=self.r[rs],self.r[rt];old,self.pending=self.pending,None
            if old:self.write(*old)
            if op==41:
                addr=(x+signed(w&65535,16))&0xffffffff
                self.value(addr,y,2);self.stores.append((addr,2))
            elif fn==3:self.write(rd,signed(y,32)>>((w>>6)&31))
            elif fn==4:self.write(rd,y<<(x&31))
            return None
        return super().one(w,pc)
    def run(self,pc,stops):
        for _ in range(2000000):
            if pc in stops:return pc
            assert any(lo<=pc<hi for lo,hi in ((v.START,v.FMT),(v.GATE,v.GATE_END),*p.RANGES)),hex(pc)
            w=self.u(pc,4);target=self.one(w,pc)
            if target is None:pc+=4;continue
            assert self.one(self.u(pc+4,4),pc+4) is None
            if w>>26==3 and target!=p.COLOUR:
                self.calls.append(target)
                if target==p.DRAW:
                    self.draws.append((self.cstring(self.r[4]),self.r[5],self.r[6]))
                    self.colors.append(self.u(self.u(v.FONT_PTR,4)+8,4))
                elif target==p.SPRINTF:
                    fmt=self.cstring(self.r[5]);arg=signed(self.r[6],32)
                    self.put(self.r[4],(fmt%arg if '%d' in fmt else fmt).encode()+b'\0')
                elif target==p.ENTRY:
                    preset,dest=self.r[4:6];assert 0<=preset<76 and dest%4==0
                    buf=bytearray(STOCK[preset])
                    mask=self.u(p.RAM_START+12+preset,1)
                    for field in range(6):
                        if mask&(1<<field):
                            buf[24*field:24*field+4]=self.get(p.RAM_START+88+24*preset+4*field,4)
                    self.put(dest,buf)
                elif target==p.YIELD:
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
    def mask(self,preset):return self.u(p.RAM_START+12+preset,1)
    def field(self,preset,j):return signed(self.u(p.RAM_START+88+preset*24+j*4,4),32)
def enter():return [(DOWN,1),(X,1)]
class Tests(unittest.TestCase):
    def test_edit_all_fields(self):
        h=CPU();inputs=enter()
        for _ in range(6):inputs.extend([(DOWN,1),(RIGHT,1)])
        inputs.extend([(SEL,1)])
        open_menu(h,inputs)
        self.assertEqual(h.mask(2),63)
        for j,step in enumerate([32768]*3+[0x1000000]*2+[0x80000]):
            self.assertEqual(h.field(2,j),struct.unpack_from('<i',STOCK[2],24*j)[0]+step)
        f=palette(h.frames[-1]);self.assertEqual(f['P2'],0xffffff)
        self.assertEqual(f['Zoom -209'],0xffff)
        self.assertEqual(len(h.frames[-1]),10)
        self.assertEqual(h.r[17:19],[0x12345678,0x23456789])
        self.assertEqual(h.r[29],0x801ff000)
        allowed={v.STATE,0x8009d16c,0x800a1338,0x800a133a}
        self.assertTrue(all(a in allowed or 0x801feee0<=a<0x801ff000 or p.RAM_START+12<=a<p.RAM_START+1912 for a,n in h.stores))
    def test_preset_wrap_and_reset(self):
        h=CPU();h.value(0x80099df2,0,1)
        open_menu(h,enter()+[(LEFT,1),(DOWN,1),(RIGHT,1),(UP,1),(RIGHT,1),(DOWN,1),(LEFT,1),(DOWN,1),(DOWN,1),(DOWN,1),(DOWN,1),(DOWN,1),(DOWN,1),(X,1),(SEL,1)])
        self.assertEqual(h.mask(75),1);self.assertEqual(h.mask(0),0)
        self.assertEqual(palette(h.frames[3])['P75'],0xffff)
        h.input=[];h.frames=[]
        open_menu(h,enter()+[(UP,1),(X,1),(SEL,1)])
        self.assertEqual(h.get(p.RAM_START+12,76),bytes(76))
    def test_back_toggle_chords_hold(self):
        h=CPU()
        open_menu(h,[(RIGHT,1),(DOWN,1),(X,1),(RIGHT,2),(RIGHT|DOWN,1),(TRI,1),(SEL,1)])
        self.assertEqual(h.u(v.STATE,1),1)
        self.assertEqual(palette(h.frames[2])['HUD ON'],0xff00)
        self.assertEqual(palette(h.frames[3])['P2'],0xffff)
        self.assertEqual(palette(h.frames[4])['P2'],0xffff)
        self.assertEqual(palette(h.frames[5])['P2'],0xffff)
        self.assertEqual(palette(h.frames[6])['CamEdit'],0xffff)
    def test_guard_and_invalid_preset(self):
        h=CPU();h.value(p.POINTER,0)
        open_menu(h,enter()+[(SEL,1)])
        self.assertEqual(palette(h.frames[-1])['CamEdit'],0xffff)
        h=CPU();h.value(0x80099df2,255,1)
        open_menu(h,enter()+[(SEL,1)])
        self.assertEqual(palette(h.frames[-1])['P2'],0xffff)
    def test_bounds(self):
        h=CPU();h.value(p.RAM_START+14,1,1);h.value(p.RAM_START+88+48,(16383<<9))
        open_menu(h,enter()+[(DOWN,1),(RIGHT,1),(SEL,1)])
        self.assertEqual(h.field(2,0),16383<<9)
    def test_exact_undo_and_ranges(self):
        ex=bytearray(EXE);ex[BOOT_START-EXE_BASE:BOOT_END-EXE_BASE]=boot_program()
        a,b=apply(OLD,ex,PATCH)
        self.assertEqual(apply(a,b,UNDO),(OLD,bytes(ex)))
        self.assertEqual(b[BOOT_START-EXE_BASE+52:BOOT_START-EXE_BASE+72],bytes(20))
        self.assertEqual(apply(a,b,PATCH),(a,b))
        self.assertEqual(a,NEW)
    def test_boot_and_native_decoder(self):
        import build_camera_resident_r2_ppf as r2
        from test_camera_resident_r2 import CPU as BootCPU, apply as apply2
        from test_camera_override_note import execute
        r2exe=apply2(EXE,r2.build(EXE)[0])
        _,r3exe=apply(OLD,r2exe,PATCH)
        b=BootCPU(r3exe);b.run(BOOT_START,0x800575e0)
        self.assertEqual(b.mem[0x1ff000:0x1ff800],bytes(2048))
        b.r[29]-=72;b.run(r2.HEAP_START,0x80015320)
        self.assertEqual(b.read(p.POINTER),p.RAM_START)
        self.assertEqual(b.mem[0x1ff000:0x1ff800],bytes(2048))
        h=CPU();open_menu(h,enter()+[(DOWN,1),(DOWN,1),(RIGHT,1),(SEL,1)])
        payload=h.get(p.RAM_START,2048)
        got,stores=execute(2,bytes(156),payload,True,EXE,resident=True,payload_address=p.RAM_START)
        expected=bytearray(STOCK[2]);struct.pack_into('<i',expected,24,struct.unpack_from('<i',expected,24)[0]+32768)
        self.assertEqual(got,expected);self.assertEqual(stores,[24])
    def test_ram_reference_scan(self):
        for path in ROOT.glob('*.bin'):
            for (w,) in struct.iter_unpack('<I',path.read_bytes()):
                if w%4==0 and any(lo<=w<hi for lo,hi in [(p.ACTIONS,p.ACTION_END),(p.AUX,p.AUX_END)]):
                    self.fail(f'{path.name}: {w:08x} points into candidate')
if __name__=='__main__':unittest.main(verbosity=2)
