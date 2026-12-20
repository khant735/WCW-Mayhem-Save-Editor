"""V8C: navigable debug menu; HUD toggle only, camera modes previewed.
Both obsolete debug displays are retired. One additional code range is statically unreferenced in retail,
not proven unused by exhaustive runtime testing. Retail hashes mandatory.
"""
import argparse, hashlib, struct
from pathlib import Path
import build_camera_menu_v8b_ppf as b8
from build_camera_select_v4_ppf import Asm as OriginalAsm
from build_camera_hud_ppf import BASE, LBA, repair
from inspect_disc import Disc
from prepare_recomp import EXPECTED

START,END,STATE,FMT,HOOK,RESUME = b8.START,b8.END,b8.STATE,b8.FMT,b8.HOOK,b8.RESUME
GATE,GATE_END,NORMAL,NATIVE_CHECK,CLEANUP = b8.GATE,b8.GATE_END,b8.NORMAL,b8.NATIVE_CHECK,b8.CLEANUP
STAMINA_BODY,STAMINA_SKIP,FONT_PTR,DRAW,SPRINTF = b8.STAMINA_BODY,b8.STAMINA_SKIP,b8.FONT_PTR,b8.DRAW,b8.SPRINTF
NAV=b8.END; NAV_END=STAMINA_SKIP
EXT=0x800B9ADC; EXT_END=0x800B9C2C
RENDER=EXT+0x54; RENDER_END=EXT_END
# Existing V8B menu replaced by jump and scoped RGB helper.
COLOUR=0x800B5634
TABLE=RENDER_END-80  # 6*12 rows and alternate HUD row
TITLE=b8.TITLE
WHITE=0xffffff; YELLOW=0x00ffff; GREY=0x808080; GREEN=0x00ff00; RED=0x0000ff

class Asm(OriginalAsm):
    def __init__(self,base):
        super().__init__();self.base=base
    def label(self,name): self.labels[name]=self.base+4*len(self.words)
    def out(self): return b8.encode(self,self.base)
    def ptr(self,reg,val):
        self.i(15,reg,'z',(val+0x8000)>>16);self.i(9,reg,reg,val)
    def color(self,reg,val):
        self.i(15,reg,'z',val>>16);self.i(13,reg,reg,val)
    def beq(self,rs,rt,label):self.branch(4,rs,rt,label)
    def bne(self,rs,rt,label):self.branch(5,rs,rt,label)

def program():
    code,labels=b8.program()
    a=Asm(labels['menu']);i,r,j,n=a.i,a.r,a.jump,a.nop
    j(NAV);n()
    assert a.base+4*len(a.words)==COLOUR
    # Preserve entire colour word, including fourth byte; no yield while modified.
    i(9,'sp','sp',-32);i(43,'ra','sp',24)
    i(35,'t0','s6',0x16ac);n()
    i(35,'t1','t0',8);i(43,'t0','sp',16)
    i(43,'t1','sp',20);i(15,'t2','z',0xff00)
    r(36,'t2','t1','t2');r(37,'a3','a3','t2')
    j(DRAW,True);i(43,'a3','t0',8)
    i(35,'t0','sp',16);i(35,'t1','sp',20);i(35,'ra','sp',24)
    i(43,'t1','t0',8);r(8,'z','ra','z');i(9,'sp','sp',32)
    patch=a.out();start=labels['menu']-START;end=labels['hud']-START
    assert len(patch)<=end-start
    code=struct.pack('<I',0x08000000|((STAMINA_SKIP>>2)&0x3ffffff))+code[4:]
    return code[:start]+patch.ljust(end-start,b'\0')+code[end:],labels

def nav():
    a=Asm(NAV);i,r,j,n=a.i,a.r,a.jump,a.nop
    a.labels.update(render=RENDER,action=EXT,adjust=EXT+16)
    i(9,'sp','sp',-32);i(43,'s1','sp',16);i(43,'s2','sp',20)
    j(RENDER);r(33,'s0','z','z')
    a.label('yield')
    j(0x80088130,True);i(9,'a0','z',1)
    # Exact one-bit logical input and edge counter == 1 (no repeat/chords).
    i(35,'t0','s6',0xe988);i(9,'t1','s6',0xe580)
    a.beq('t0','z','render');r(33,'t2','t0','z')
    a.label('scan')
    i(12,'t3','t2',1);a.bne('t3','z','found');r(2,'t2','z','t2',1)
    a.beq('z','z','scan');i(9,'t1','t1',4)
    a.label('found')
    a.bne('t2','z','render');i(35,'t3','t1',0)
    i(12,'t1','t0',20);a.bne('t3','s5','render');n()
    a.beq('t0','s5','close');i(12,'t2','t0',40)
    a.bne('t1','z','move');n()
    a.bne('t2','z','adjust');i(9,'t1','z',0x400)
    j(EXT);n()
    a.label('move')
    i(11,'t1','s0',2);j(RENDER);r(38,'s0','s0','t1')
    a.label('close')
    i(35,'s1','sp',16);i(35,'s2','sp',20)
    j(CLEANUP);i(9,'sp','sp',32)
    data=a.out();assert len(data)<=NAV_END-NAV,len(data)
    return data.ljust(NAV_END-NAV,b'\0'),a.labels

def actions():
    a=Asm(EXT);i,r,j,n=a.i,a.r,a.jump,a.nop
    a.labels.update(render=RENDER)
    # Triangle backs out of the mode page; X enters/confirms. Other keys ignored.
    a.beq('t0','t1','back');i(9,'t1','z',0x1000)
    a.bne('t0','t1','render');n()
    a.label('adjust')
    # Direction adjustment reaches here with non-X raw input.
    a.bne('s0','z','not_hud');i(15,'t1','z',0x800b)
    i(36,'t0','t1',STATE);n()
    i(14,'t0','t0',1);j(RENDER);i(40,'t0','t1',STATE)
    a.label('not_hud')
    i(9,'t1','z',0x1000);a.bne('t0','t1','render');i(9,'t1','z',3)
    j(RENDER);r(38,'s0','s0','t1')
    a.label('back')
    i(11,'t1','s0',2);a.bne('t1','z','render');n()
    j(RENDER);i(9,'s0','z',1)
    data=a.out();assert len(data)<=RENDER-EXT,(len(data),RENDER-EXT)
    return data.ljust(RENDER-EXT,b'\0')

def render(yield_pc):
    a=Asm(RENDER);i,r,j,n=a.i,a.r,a.jump,a.nop
    a.labels['yield']=yield_pc
    a.ptr('a0',TITLE);i(9,'a1','z',12);i(9,'a2','z',48)
    j(COLOUR,True);i(13,'a3','z',YELLOW)
    i(11,'t0','s0',2);r(33,'s1','z','z');i(9,'s2','z',2)
    a.bne('t0','z','row');i(9,'s4','z',72)
    i(9,'s1','z',2);i(9,'s2','z',6)
    a.label('row')
    r(0,'t0','z','s1',2);r(0,'t1','z','s1',3);r(33,'t1','t1','t0')
    a.ptr('a0',TABLE);r(33,'a0','a0','t1')
    i(11,'t0','s1',3);i(15,'a3','z',0x0080);a.beq('t0','z','highlight');i(13,'a3','a3',0x8080)
    a.color('a3',WHITE)
    a.label('highlight')
    a.bne('s1','z','selected');i(15,'t0','z',0x800b)
    i(36,'t1','t0',STATE);i(13,'a3','z',RED)
    a.beq('t1','z','selected');n()
    i(9,'a0','a0',72);i(13,'a3','z',GREEN)
    a.label('selected')
    a.bne('s0','s1','drawrow');i(9,'a1','z',12)
    i(13,'a3','z',YELLOW)
    a.label('drawrow')
    j(COLOUR,True);r(33,'a2','s4','z')
    i(9,'s1','s1',1);a.bne('s1','s2','row');i(9,'s4','s4',16)
    j(yield_pc);n()
    data=a.out()
    rows=['HUD: OFF','Camera Mode','Automatic','Preset Lock','Freeze','Free Camera']
    table=b''.join(x.encode().ljust(12,b'\0') for x in rows)+b'HUD: ON\0'
    assert len(table)==80
    assert len(data)<=TABLE-RENDER,(len(data),TABLE-RENDER)
    return data.ljust(TABLE-RENDER,b'\0')+table

def audit_references(main,game):
    """Conservative direct incoming branch/jump/pointer check for the extra range."""
    for raw,base in [(main,0x8000f800),(game,BASE)]:
        for k,(w,) in enumerate(struct.iter_unpack('<I',raw[:len(raw)//4*4])):
            pc=base+k*4;op=w>>26
            dest=0
            if op in (2,3): dest=(pc&0xf0000000)|((w&0x3ffffff)<<2)
            elif op in (1,4,5,6,7):
                imm=w&65535;dest=pc+4+4*(imm-65536 if imm&32768 else imm)
            for lo,hi in [(EXT,EXT_END)]:
                if lo<=pc<hi:continue
                if lo<=dest<hi or lo<=w<hi:raise ValueError(f'incoming reference {pc:08x} -> {dest:08x}/{w:08x}')
            # Check exact start-address low half: no addi/addiu/ori materialization.
            if op in (8,9,13) and (w&65535)==(EXT&65535):
                raise ValueError(f'possible address materialization {pc:08x}')
    # Verify only the known external branch can enter retired display code.
    incoming=[]
    for k,(w,) in enumerate(struct.iter_unpack('<I',game[:len(game)//4*4])):
        pc=BASE+k*4
        if START<=pc<STAMINA_SKIP:continue
        op=w>>26;dest=0
        if op in (2,3):dest=(pc&0xf0000000)|((w&0x3ffffff)<<2)
        elif op in (1,4,5,6,7):
            imm=w&65535;dest=pc+4+4*(imm-65536 if imm&32768 else imm)
        if START<=dest<STAMINA_SKIP or START<=w<STAMINA_SKIP:incoming.append((pc,dest))
    if incoming!=[(0x800B5584,START)]:raise ValueError(f'unexpected debug block references: {incoming}')


def patch_overlay(data,main):
    for name,d in [('GAME.OVR',data),('SLUS_009.63',main)]:
        if hashlib.sha256(d).hexdigest()!=EXPECTED[name]:raise ValueError('wrong retail '+name)
    audit_references(main,data)
    out=bytearray(b8.patch_overlay(data));code,labels=program();navcode,names=nav()
    out[START-BASE:END-BASE]=code
    out[NAV-BASE:NAV_END-BASE]=navcode
    out[EXT-BASE:RENDER-BASE]=actions()
    out[RENDER-BASE:RENDER_END-BASE]=render(names['yield'])
    return bytes(out)

def data_records(data,lba=LBA):
    for lo,hi in [(START-BASE,STAMINA_SKIP-BASE),(HOOK-BASE,HOOK-BASE+8),(GATE-BASE,GATE_END-BASE),(EXT-BASE,EXT_END-BASE)]:
        while lo<hi:
            sector=lo//2048;end=min(hi,(sector+1)*2048)
            yield (lba+sector)*2352+24+lo%2048,data[lo:end]
            lo=end

def ppf(records):
    data=bytearray(b8.ppf(records));data[6:56]=b'Mayhem USA V8C Camera Debug Menu TEST'.ljust(50,b' ');return bytes(data)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    src=p.add_mutually_exclusive_group(required=True);src.add_argument('--bin',type=Path);src.add_argument('--game',type=Path)
    p.add_argument('--exe',type=Path);p.add_argument('--out',type=Path,required=True);p.add_argument('--undo',type=Path,required=True);args=p.parse_args()
    if args.bin:
        with args.bin.open('rb') as f:
            disc=Disc(f,args.bin.stat().st_size);entries={n:(l,s) for n,l,s in disc.root()}
            for name in EXPECTED:
                if hashlib.sha256(disc.read(*entries[name])).hexdigest()!=EXPECTED[name]:raise ValueError('wrong retail '+name)
            lba,size=entries['GAME.OVR'];assert lba==LBA
            new=patch_overlay(disc.read(lba,size),disc.read(*entries['SLUS_009.63']))
            sectors={}
            for off,chunk in data_records(new,lba):
                start=off//2352*2352
                if start not in sectors:
                    f.seek(start);old=f.read(2352);assert repair(old)==old
                    sectors[start]=(old,bytearray(old))
                old,updated=sectors[start];idx=off-start;updated[idx:idx+len(chunk)]=chunk
            records=[];undo=[]
            for start,(old,updated) in sectors.items():
                fixed=repair(updated);assert repair(fixed)==fixed
                k=0
                while k<2352:
                    if old[k]==fixed[k]:k+=1;continue
                    end=k+1
                    while end<2352 and old[end]!=fixed[end]:end+=1
                    records.append((start+k,fixed[k:end]));undo.append((start+k,old[k:end]));k=end
    else:
        if not args.exe:p.error('--game requires --exe for retail reference audit')
        old=args.game.read_bytes();new=patch_overlay(old,args.exe.read_bytes())
        records=list(data_records(new));undo=list(data_records(old))
    with args.out.open('xb') as f:f.write(ppf(records))
    with args.undo.open('xb') as f:f.write(ppf(undo))
    print('Full sector repair' if args.bin else 'Verified extracted files; data-only PPF')
if __name__=='__main__':main()
