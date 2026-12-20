"""USA R3: additive V8E + R2 preset editor; RAM-only, test build."""
import hashlib,struct,argparse
from pathlib import Path
from build_camera_menu_v8c_ppf import Asm, BASE, LBA, NAV, NAV_END, EXT, EXT_END, COLOUR, CLEANUP, STATE, DRAW, SPRINTF
from build_camera_resident_r2_ppf import BOOT_START,boot_program,records as exe_records,RAM_START
from build_camera_resident_decoder_ppf import ENTRY
from build_camera_hud_ppf import ppf
from prepare_recomp import EXPECTED
from test_camera_resident_decoder import parse_ppf
ACTIONS=0x800C5BA8
ACTION_END=0x800C5CEC
TITLE=0x800B567C
AUX=0x800D6F2C
AUX_END=0x800D7008
TABLE=EXT_END-48
TABLE2=AUX_END-48
YIELD=0x80088130
POINTER=0x80016BC8

def nav():
    a=Asm(NAV);i,r,j,n=a.i,a.r,a.jump,a.nop
    a.labels.update(render=EXT,action=ACTIONS)
    i(9,'sp','sp',-256);i(43,'s1','sp',224);i(43,'s2','sp',228)
    i(43,'s4','sp',232)
    j(EXT);r(33,'s0','z','z')
    a.label('yield')
    j(YIELD,True);i(9,'a0','z',1)
    i(35,'t0','s6',0xe988);i(9,'t1','s6',0xe580)
    a.beq('t0','z','render');r(33,'t2','t0','z')
    a.label('scan')
    i(12,'t3','t2',1);a.bne('t3','z','found');r(2,'t2','z','t2',1)
    a.beq('z','z','scan');i(9,'t1','t1',4)
    a.label('found')
    a.bne('t2','z','render');i(35,'t3','t1',0)
    i(12,'t1','t0',20);a.bne('t3','s5','render');i(12,'t2','t0',40)
    a.beq('t0','s5','close');i(12,'t3','t0',36)
    # +/-1 derived from UP or LEFT; direction not used for other keys.
    i(11,'t3','t3',1);r(0,'t3','z','t3',1)
    j(ACTIONS);i(9,'t3','t3',-1)
    a.label('close')
    i(35,'s1','sp',224);i(35,'s2','sp',228);i(35,'s4','sp',232)
    j(CLEANUP);i(9,'sp','sp',256)
    code=a.out();assert len(code)<=NAV_END-NAV,(len(code),NAV_END-NAV)
    return code.ljust(NAV_END-NAV,b'\0'),a.labels['yield']

def actions():
    a=Asm(ACTIONS);i,r,j,n=a.i,a.r,a.jump,a.nop
    a.labels.update(render=EXT,field=AUX)
    # t0 raw exact single edge, t1 vertical, t2 horizontal, t3 signed step.
    a.bne('t1','z','move');i(11,'t4','s0',2)
    i(9,'t1','z',0x400);a.beq('t0','t1','back');i(9,'t1','z',0x1000)
    a.beq('t4','z','editor');i(12,'t6','t0',0x1028)
    # Root: X or left/right toggles HUD; X opens editor.
    a.beq('t6','z','render');n()
    a.label('root')
    a.bne('s0','z','enter');i(15,'t4','z',0x800b)
    i(36,'t5','t4',STATE);n()
    i(14,'t5','t5',1);j(EXT);i(40,'t5','t4',STATE)
    a.label('enter')
    a.bne('t0','t1','render');i(15,'t4','z',0x8001)
    i(35,'t4','t4',POINTER);i(15,'t5','z',0x8020)
    i(9,'t5','t5',-4096);a.bne('t4','t5','render');i(36,'s1','s6',0x9df2)
    i(9,'s0','z',2)
    i(11,'t0','s1',76);a.bne('t0','z','render');n()
    j(EXT);i(9,'s1','z',2)
    a.label('back')
    a.bne('t4','z','render');n()
    j(EXT);i(9,'s0','z',1)
    a.label('move')
    a.beq('t4','z','moveedit');n()
    j(EXT);i(14,'s0','s0',1)
    a.label('moveedit')
    r(33,'s0','s0','t3');i(11,'t0','s0',2)
    a.beq('t0','z','mhigh');i(9,'t0','z',11)
    j(EXT);i(9,'s0','z',10)
    a.label('mhigh')
    a.bne('s0','t0','render');n()
    j(EXT);i(9,'s0','z',2)
    a.label('editor')
    # base pointer is checked on entry, native heap is never freed; fixed address
    i(15,'t4','z',0x8020);i(9,'t4','t4',-4096)
    i(9,'t5','s0',-9);i(11,'t6','t5',2)
    a.beq('t6','z','change');r(33,'t6','t4','s1')
    a.bne('t0','t1','render');i(9,'t7','t4',12)
    a.bne('t5','z','resetall');n()
    j(EXT);i(40,'z','t6',12)
    a.label('resetall')
    i(9,'t6','t4',88)
    a.label('resetloop')
    i(9,'t6','t6',-4);i(43,'z','t6',0)
    a.bne('t6','t7','resetloop');n()
    j(EXT);n()
    a.label('change')
    a.beq('t2','z','render');i(9,'t5','s0',-2)
    a.bne('t5','z','field');n()
    r(33,'s1','s1','t3');i(11,'t0','s1',76)
    a.bne('t0','z','render');n()
    # 0-1 -> 75; 75+1 -> 0
    a.branch(1,'s1','z','negative');n()
    j(EXT);r(33,'s1','z','z')
    a.label('negative')
    j(EXT);i(9,'s1','z',75)
    code=a.out();assert len(code)<=ACTION_END-ACTIONS,(len(code),ACTION_END-ACTIONS)
    return code.ljust(ACTION_END-ACTIONS,b'\0')
def field():
    a=Asm(AUX);i,r,j,n=a.i,a.r,a.jump,a.nop
    a.labels.update(render=EXT)
    i(9,'t5','t5',-1) # field 0..5
    r(0,'t6','z','t5',1);r(33,'t6','t6','t5');r(0,'t6','z','t6',3)
    r(33,'t6','t6','sp');i(35,'t7','t6',64)
    # step: position +/-64; angles +/-256 native units; projection +/-8
    i(11,'t6','t5',3);a.beq('t6','z','angle');i(13,'t6','z',0x8000)
    a.beq('z','z','delta');n()
    a.label('angle')
    i(9,'t6','z',5);a.beq('t5','t6','delta');i(15,'t6','z',8)
    i(15,'t6','z',0x100)
    a.label('delta')
    a.branch(7,'t3','z','add');n()
    r(35,'t6','z','t6')
    a.label('add')
    r(33,'t7','t7','t6')
    # Limit position to -16384..16383 and projection to -1024..1023.
    # Angles use signed native 16-bit turns; wrap is intentional.
    i(11,'t6','t5',3);a.bne('t6','z','limit');r(3,'t6','z','t7',23)
    i(9,'t6','z',5);a.bne('t5','t6','store');r(3,'t6','z','t7',26)
    a.label('limit')
    i(9,'t6','t6',1);i(11,'t6','t6',2);a.beq('t6','z','render');n()
    a.label('store')
    # Save word at base+88+24*p+4*field, then activate the mask bit.
    r(0,'t6','z','s1',1);r(33,'t6','t6','s1');r(0,'t6','z','t6',3)
    r(0,'t3','z','t5',2);r(33,'t6','t6','t3');r(33,'t6','t6','t4')
    i(43,'t7','t6',88)
    r(33,'t6','t4','s1');i(36,'t7','t6',12);i(9,'t3','z',1)
    r(4,'t3','t5','t3');r(37,'t7','t7','t3');j(EXT);i(40,'t7','t6',12)
    code=a.out();assert len(code)<=TABLE2-AUX,(len(code),TABLE2-AUX)
    return code.ljust(TABLE2-AUX,b'\0')

def render(yield_addr):
    a=Asm(EXT);i,r,j,n=a.i,a.r,a.jump,a.nop
    a.ptr('a0',TITLE);i(9,'a2','z',48)
    i(15,'a3','z',0xff);j(COLOUR,True);i(13,'a3','a3',0xff)
    i(11,'t0','s0',2);a.bne('t0','z','root');r(33,'s2','z','z')
    r(33,'a0','s1','z');j(ENTRY,True);i(9,'a1','sp',64)
    i(9,'s2','z',2)
    a.label('root')
    i(9,'s4','z',62)
    a.label('row')
    r(0,'t0','z','s2',3);i(11,'t1','s2',6)
    a.bne('t1','z','first');i(15,'a1','z',(TABLE+0x8000)>>16)
    a.ptr('a1',TABLE2-48);a.beq('z','z','tableaddr');n()
    a.label('first')
    i(9,'a1','a1',TABLE)
    a.label('tableaddr')
    r(33,'a1','a1','t0')
    r(33,'a2','s1','z');i(9,'t1','s2',-3);i(11,'t2','t1',6)
    a.beq('t2','z','static');r(0,'t0','z','t1',1)
    r(33,'t0','t0','t1');r(0,'t0','z','t0',3);r(33,'t0','t0','sp')
    i(35,'a2','t0',64);i(11,'t0','t1',3)
    a.beq('t0','z','angle');n()
    a.beq('z','z','fmt');r(3,'a2','z','a2',9)
    a.label('angle')
    a.beq('z','z','fmt');r(3,'a2','z','a2',16)
    a.label('static')
    a.bne('s2','z','fmt');i(15,'t0','z',0x800b)
    i(36,'t0','t0',STATE);n()
    a.beq('t0','z','fmt');n()
    a.ptr('a1',TABLE2+40)
    a.label('fmt')
    j(SPRINTF,True);i(9,'a0','sp',32)
    a.color('a3',0xffffff)
    a.bne('s2','z','selected');i(15,'t0','z',0x800b)
    i(36,'t0','t0',STATE);i(13,'a3','z',0xff)
    a.beq('t0','z','selected');n()
    i(13,'a3','z',0xff00)
    a.label('selected')
    a.bne('s0','s2','draw');i(9,'a0','sp',32)
    i(13,'a3','z',0xffff)
    a.label('draw')
    j(COLOUR,True);r(33,'a2','s4','z')
    i(9,'s2','s2',1);i(9,'t0','z',2)
    a.beq('s2','t0','done');i(9,'t0','z',11)
    a.bne('s2','t0','row');i(9,'s4','s4',12)
    a.label('done')
    j(yield_addr);n()
    code=a.out()
    table=b''.join(x.encode().ljust(8,b'\0') for x in ['HUD OFF','CamEdit','P%d','X %d','Y %d','Z %d','Yaw %d','Ptch %d','Zoom %d','Reset P','Rst All','HUD ON'])
    assert len(table)==96
    return code,table

V8E_SHA='dfcd0756da7d03a6a9609558c6f6556ebe6a4601c5a26af06175f1d2ec641dbe'
RANGES=((NAV,NAV_END),(EXT,EXT_END),(ACTIONS,ACTION_END),(AUX,AUX_END))
def v8e_image(game,patch):
    assert hashlib.sha256(game).hexdigest()==EXPECTED['GAME.OVR']
    assert hashlib.sha256(patch).hexdigest()==V8E_SHA
    result=bytearray(game)
    for offset,chunk in parse_ppf(patch):
        pos=(offset//2352-LBA)*2048+offset%2352-24
        assert 0<=pos<=len(game)-len(chunk)
        result[pos:pos+len(chunk)]=chunk
    return bytes(result)
def audit(game,exe):
    # Scan the retail GAME overlay and resident executable, not the unrelated
    # FLUFF overlay that shares this virtual address range.
    regions=((ACTIONS,ACTION_END),(AUX,AUX_END))
    for data,base in [(game,BASE),(exe,0x8000f800)]:
        ws=list(struct.iter_unpack('<I',data))
        for k,(w,) in enumerate(ws):
            pc=base+4*k;op=w>>26;dest=0
            if op in (2,3):dest=(pc&0xf0000000)|((w&0x3ffffff)<<2)
            elif op in (1,4,5,6,7):
                imm=w&65535;dest=pc+4+4*(imm-65536 if imm&32768 else imm)
            for lo,hi in regions:
                if lo<=pc<hi and base==BASE:continue
                if lo<=dest<hi or (lo<=w<hi and w%4==0):
                    raise ValueError(f'possible incoming reference {pc:08x}')
                if op in (8,9,13) and (w&65535)==(lo&65535):
                    # One observed low-half match materializes 800D5BA8.
                    if pc==0x8001431c and ws[k-1][0]==0x3c06800d:continue
                    raise ValueError(f'possible address materialization {pc:08x}')
def game_records(game):
    for lo,hi in RANGES:
        pos=lo-BASE;end=hi-BASE
        while pos<end:
            size=min(end-pos,2048-pos%2048)
            yield (LBA+pos//2048)*2352+24+pos%2048,game[pos:pos+size]
            pos+=size
def build(game,exe,v8e):
    assert hashlib.sha256(exe).hexdigest()==EXPECTED['SLUS_009.63']
    audit(game,exe)
    old=v8e_image(game,v8e)
    n,y=nav();ac=actions();f=field();rr,tab=render(y)
    assert len(rr)==TABLE-EXT
    new=bytearray(old)
    for addr,data in [(NAV,n),(EXT,rr+tab[:48]),(ACTIONS,ac),(AUX,f+tab[48:])]:
        new[addr-BASE:addr-BASE+len(data)]=data
    boot=boot_program()
    clean=boot[:52]+bytes(20)+boot[72:]
    def make(img,code,undo):
        p=ppf(list(game_records(img))+list(exe_records(BOOT_START,code)))
        name='Mayhem USA R3 Preset Editor'+(' Undo to R2' if undo else ' TEST')
        return p[:6]+name.encode().ljust(50,b' ')+p[56:]
    return make(new,clean,False),make(old,boot,True)
if __name__=='__main__':
    pa=argparse.ArgumentParser(description=__doc__)
    for n in ('game','exe','v8e','out'):pa.add_argument(n,type=Path)
    args=pa.parse_args();args.out.mkdir(parents=True,exist_ok=True)
    for name,data in zip(('Mayhem-USA-Camera-Resident-R3-Preset-Editor.ppf','Mayhem-USA-Camera-Resident-R3-Preset-Editor-Undo.ppf'),build(args.game.read_bytes(),args.exe.read_bytes(),args.v8e.read_bytes())):
        (args.out/name).write_bytes(data);print(name,len(data))
