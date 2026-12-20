"""R4 additive on R3. Preset lock is a final-camera-evaluation override.
No stock camera preset ID writes, no controller remapping, no save-card writes.
"""
import argparse,hashlib,struct
from pathlib import Path
import build_camera_resident_r3_ppf as r3
from build_camera_menu_v8c_ppf import Asm,BASE,LBA
from build_camera_resident_r2_ppf import records as exe_records
from build_camera_resident_decoder_ppf import EXE_BASE
from build_camera_hud_ppf import ppf
from prepare_recomp import EXPECTED
from test_camera_resident_decoder import parse_ppf

HOOK=0x8001B7A0
CONTINUE=HOOK+8
EVALUATE=0x800189E4
CAMERA_CAVE=0x800191A0
CAMERA_END=0x800191E8
HELP=0x800CEF64
HELP_END=0x800CF000
HUD_HOOK=0x800B56A4
HUD_RETURN=HUD_HOOK+8
LOCKSTR=0x800B578C
LOCKOFF=0
# Private byte: 0 = native Automatic, 1..76 = locked preset 0..75.
# Camera code is never entered from FLUFF's overlay.
def camera():
    a=Asm(CAMERA_CAVE);i,r,j,n=a.i,a.r,a.jump,a.nop
    i(9,'s2','s3',0x9df0) # displaced stock instruction
    i(36,'t0','s3',0xc460);i(15,'t1','z',0x8001)
    a.bne('t0','z','stock');i(35,'t0','t1',r3.POINTER)
    i(15,'t1','z',0x8020);i(9,'t1','t1',-4096)
    a.bne('t0','t1','stock');i(36,'a0','t1',LOCKOFF)
    i(9,'a1','s2',172);i(9,'a0','a0',-1)
    i(11,'t0','a0',76);a.beq('t0','z','stock');i(9,'a2','z',1)
    j(EVALUATE,True);n()
    a.label('stock')
    j(CONTINUE);i(33,'v0','s2',416)
    d=a.out();assert len(d)==CAMERA_END-CAMERA_CAVE
    return d

def helpers(fmt):
    a=Asm(HELP);i,r,j,n=a.i,a.r,a.jump,a.nop
    a.labels.update(render=r3.EXT,fmt=fmt,hudreturn=HUD_RETURN)
    # t0 input, t1 X, t2 horizontal, t3 direction, t4 payload.
    a.label('preset')
    i(36,'t5','t4',LOCKOFF);a.bne('t0','t1','direction');i(9,'t6','s1',1)
    a.beq('t5','z','save');n()
    j(r3.EXT);i(40,'z','t4',LOCKOFF)
    a.label('direction')
    a.beq('t2','z','render');n()
    r(33,'s1','s1','t3');i(11,'t0','s1',76)
    a.bne('t0','z','valid');n()
    a.branch(1,'s1','z','valid');i(9,'s1','z',75)
    r(33,'s1','z','z')
    a.label('valid')
    a.beq('t5','z','render');i(9,'t6','s1',1)
    a.label('save')
    j(r3.EXT);i(40,'t6','t4',LOCKOFF)
    a.label('modefmt')
    i(9,'t0','z',2);a.bne('s2','t0','fmt');i(15,'t0','z',0x8020)
    i(36,'t0','t0',-4096);n()
    a.beq('t0','z','fmt');n()
    j(fmt);i(9,'a1','a1',LOCKSTR-(r3.TABLE+16))
    a.label('hud')
    i(15,'t2','z',0x8020);i(36,'t2','t2',-4096);n()
    i(9,'t2','t2',-1);i(11,'t3','t2',76)
    a.beq('t3','z','hudreturn');i(35,'s0','t0',0x16ac)
    j(HUD_RETURN);r(33,'a2','t2','z')
    data=a.out();assert len(data)<=HELP_END-HELP,(len(data),HELP_END-HELP)
    return data.ljust(HELP_END-HELP,b'\0'),a.labels

# R3 code layout retained. Replace only entry/selection and format branch.
def actions(preset):
    a=Asm(r3.ACTIONS);i,r,j,n=a.i,a.r,a.jump,a.nop
    a.labels.update(render=r3.EXT,field=r3.AUX,preset=preset)
    a.bne('t1','z','move');i(11,'t4','s0',2)
    i(9,'t1','z',0x400);a.beq('t0','t1','back');i(9,'t1','z',0x1000)
    a.beq('t4','z','editor');i(12,'t6','t0',0x1028)
    a.beq('t6','z','render');n()
    a.bne('s0','z','enter');i(15,'t4','z',0x800b)
    i(36,'t5','t4',r3.STATE);n()
    i(14,'t5','t5',1);j(r3.EXT);i(40,'t5','t4',r3.STATE)
    a.label('enter')
    a.bne('t0','t1','render');i(15,'t4','z',0x8001)
    i(35,'t4','t4',r3.POINTER);i(15,'t5','z',0x8020)
    i(9,'t5','t5',-4096);a.bne('t4','t5','render');i(36,'s1','s6',0x9df2)
    # Re-enter on locked preset when active; otherwise on game's current preset.
    i(36,'t0','t5',LOCKOFF);i(9,'s0','z',2)
    i(9,'t0','t0',-1);i(11,'t1','t0',76)
    a.beq('t1','z','clamp');n()
    j(r3.EXT);r(33,'s1','t0','z')
    a.label('clamp')
    i(11,'t0','s1',76);a.bne('t0','z','render');n()
    j(r3.EXT);i(9,'s1','z',2)
    a.label('back')
    a.bne('t4','z','render');n()
    j(r3.EXT);i(9,'s0','z',1)
    a.label('move')
    a.beq('t4','z','moveedit');n()
    j(r3.EXT);i(14,'s0','s0',1)
    a.label('moveedit')
    r(33,'s0','s0','t3');i(11,'t0','s0',2)
    a.beq('t0','z','mhigh');i(9,'t0','z',11)
    j(r3.EXT);i(9,'s0','z',10)
    a.label('mhigh')
    a.bne('s0','t0','render');n()
    j(r3.EXT);i(9,'s0','z',2)
    a.label('editor')
    i(15,'t4','z',0x8020);i(9,'t4','t4',-4096)
    i(9,'t5','s0',-9);i(11,'t6','t5',2)
    a.beq('t6','z','change');r(33,'t6','t4','s1')
    a.bne('t0','t1','render');i(9,'t7','t4',12)
    a.bne('t5','z','resetall');n()
    j(r3.EXT);i(40,'z','t6',12)
    a.label('resetall')
    i(9,'t6','t4',88)
    a.label('resetloop')
    i(9,'t6','t6',-4);i(43,'z','t6',0)
    a.bne('t6','t7','resetloop');n()
    j(r3.EXT);n()
    a.label('change')
    i(9,'t5','s0',-2);a.beq('t5','z','preset');n()
    a.beq('t2','z','render');n()
    j(r3.AUX);n()
    code=a.out();assert len(code)<=r3.ACTION_END-r3.ACTIONS,(len(code),r3.ACTION_END-r3.ACTIONS)
    return code.ljust(r3.ACTION_END-r3.ACTIONS,b'\0')

def jump(addr):
    return struct.pack('<I',0x08000000|((addr>>2)&0x3ffffff))

def branch(pc,target,rs,rt,op):
    d=target-(pc+4);assert d%4==0 and -131072<=d<131072
    return struct.pack('<I',op<<26|rs<<21|rt<<16|(d//4&65535))

def audit(exe,game,fluff,dumps=()):
    regions=((CAMERA_CAVE,CAMERA_END),(HELP,HELP_END))
    for dat,base,is_game in [(exe,EXE_BASE,False),(game,BASE,True),(fluff,BASE,False)]:
        for k,(w,) in enumerate(struct.iter_unpack('<I',dat)):
            pc=base+4*k;op=w>>26;dest=0
            if op in (2,3):dest=(pc&0xf0000000)|((w&0x3ffffff)<<2)
            elif op in (1,4,5,6,7):
                imm=w&65535;dest=pc+4+4*(imm-65536 if imm&32768 else imm)
            for lo,hi in regions:
                # FLUFF has its own code at GAME addresses; never changed.
                if lo==HELP and base==BASE and not is_game:continue
                if lo<=pc<hi and (is_game or base==EXE_BASE):continue
                if lo<=dest<hi or (lo<=w<hi and w%4==0):
                    raise ValueError(f'candidate incoming reference at {pc:08x}')
                if op in (8,9,13) and (w&65535) in (lo&65535,(lo+52)&65535,(lo+104)&65535):
                    # Only separate GAME function starts and camera cave start.
                    if lo==CAMERA_CAVE and (w&65535)!=(lo&65535):continue
                    raise ValueError(f'possible address materialization at {pc:08x}')
    for dump in dumps:
        for (w,) in struct.iter_unpack('<I',dump):
            if w%4==0 and any(lo<=w<hi for lo,hi in regions):raise ValueError(f'RAM reference {w:08x}')

def overlay_records(addr,data):
    pos=addr-BASE
    while data:
        n=min(len(data),2048-pos%2048)
        yield (LBA+pos//2048)*2352+24+pos%2048,data[:n]
        pos+=n;data=data[n:]

def build(game,exe,fluff,v8e,r3patch,dumps=()):
    for name,data in [('GAME.OVR',game),('SLUS_009.63',exe),('FLUFF.OVR',fluff)]:
        assert hashlib.sha256(data).hexdigest()==EXPECTED[name]
    audit(exe,game,fluff,dumps)
    expected,_=r3.build(game,exe,v8e);assert r3patch==expected
    old=bytearray(r3.v8e_image(game,v8e))
    for off,chunk in parse_ppf(r3patch):
        lba,within=divmod(off,2352)
        if lba>=LBA:
            pos=(lba-LBA)*2048+within-24
            old[pos:pos+len(chunk)]=chunk
    # R3 renderer static branch is 800B9B7C; fmt continuation 800B9B9C.
    fmt=0x800B9B9C;static=0x800B9B7C
    helper,lab=helpers(fmt)
    assert old[LOCKSTR-BASE:LOCKSTR-BASE+8]==bytes(8)
    assert struct.unpack_from('<II',exe,HOOK-EXE_BASE)==(0x26729df0,0x864201a0)
    assert struct.unpack_from('<II',old,HUD_HOOK-BASE)==(0x8d1016ac,0x27bdffc0)
    assert struct.unpack_from('<I',old,static-BASE)[0]==0x16400007
    assert old[r3.TABLE-BASE+16:r3.TABLE-BASE+24]==b'P%d\0\0\0\0\0'
    game_changes=[
        (r3.ACTIONS,actions(lab['preset'])),
        (HELP,helper),
        (LOCKSTR,b'LCK P%d\0'),
        (r3.TABLE+16,b'AUT P%d\0'),
        (static,branch(static,lab['modefmt'],18,0,5)),
        (HUD_HOOK,jump(lab['hud'])+struct.pack('<I',0x27bdffc0)),
    ]
    exe_changes=[(CAMERA_CAVE,camera()),(HOOK,jump(CAMERA_CAVE)+bytes(4))]
    def make(undo):
        rec=[]
        for addr,d in game_changes:
            rec.extend(overlay_records(addr,old[addr-BASE:addr-BASE+len(d)] if undo else d))
        for addr,d in exe_changes:
            rec.extend(exe_records(addr,exe[addr-EXE_BASE:addr-EXE_BASE+len(d)] if undo else d))
        raw=ppf(rec);name='Mayhem USA R4 Preset Lock'+(' Undo to R3' if undo else ' TEST')
        return raw[:6]+name.encode().ljust(50,b' ')+raw[56:]
    return make(False),make(True)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('game','exe','fluff','v8e','r3','out'):p.add_argument(name,type=Path)
    p.add_argument('--dumps',nargs='*',type=Path,default=[])
    a=p.parse_args();a.out.mkdir(exist_ok=True,parents=True)
    result=build(*(getattr(a,n).read_bytes() for n in ('game','exe','fluff','v8e','r3')),[x.read_bytes() for x in a.dumps])
    for name,data in zip(('Mayhem-USA-Camera-Resident-R4-Preset-Lock.ppf','Mayhem-USA-Camera-Resident-R4-Preset-Lock-Undo.ppf'),result):
        (a.out/name).write_bytes(data);print(name,len(data))
