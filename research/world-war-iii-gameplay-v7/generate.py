from d import *
import csv,hashlib
from pathlib import Path
R={r:i for i,r in enumerate(regs)}
R['z']=0
class A:
 def __init__(self,base):self.base=base;self.w=[];self.labels={};self.fix=[]
 def pc(self):return self.base+4*len(self.w)
 def emit(self,w):self.w.append(w)
 def i(self,op,rt,rs,imm):self.emit(op<<26|R[rs]<<21|R[rt]<<16|(imm&65535))
 def r(self,fn,rd,rs,rt,sh=0):self.emit(R[rs]<<21|R[rt]<<16|R[rd]<<11|sh<<6|fn)
 def nop(self):self.emit(0)
 def label(self,n):self.labels[n]=self.pc()
 def b(self,op,rs,rt,n):self.fix.append((len(self.w),n));self.i(op,rt,rs,0)
 def j(self,t,link=False):self.emit((3 if link else 2)<<26|((t>>2)&0x3ffffff))
 def ptr(self,r,v):self.i(15,r,'z',(v+0x8000)>>16);self.i(9,r,r,v)
 def out(self,limit):
  for ix,n in self.fix:self.w[ix]|=((self.labels[n]-(self.base+4*ix+4))//4)&65535
  assert self.pc()<=limit,(hex(self.base),hex(self.pc()),hex(limit))
  return {self.base+4*i:w for i,w in enumerate(self.w)}
HOOK=0x8001B7A0; LOCK=0x8005BCC4
MAIN=0x800B5624; END=0x800B56F0
ROWS=0x8005BFE0; DRAW=0x80078FDC
# Draw helper and literal formats using existing candidate, with no heap use.
FORMATS=[b'CAM P%d S%d L%d M%d\0',b'XYZ %d %d %d\0',b'ROT %d %d Z%d\0',b'P1 %d %d P2 %d %d\0']
fmt=[];data=b'';fmtbase=DRAW+0x40
for f in FORMATS:fmt.append(fmtbase+len(data));data+=f
data=data.ljust((len(data)+3)//4*4,b'\0')
def lock(preset=2):
 a=A(LOCK);i=a.i
 # s3 has 800A0000 from surrounding original routine.
 i(36,'t0','s3',0xc47b);i(9,'t1','z',13);a.b(5,'t0','t1','stock');i(36,'t0','s3',0xc460)
 i(36,'t1','s3',0xc478);a.b(5,'t0','z','stock');i(9,'t2','z',2)
 a.b(5,'t1','t2','stock');a.nop()
 selector=a.pc();i(9,'a0','z',preset)
 i(11,'t0','a0',76);a.b(4,'t0','z','stock');i(9,'a1','s2',172)
 a.j(0x800189E4,True);i(9,'a2','z',1)
 a.label('stock');a.j(HOOK+8);i(33,'v0','s2',416)
 p=a.out(0x8005BDB0);p[HOOK]=0x08000000|(LOCK>>2&0x3ffffff);p[HOOK+4]=word(HOOK)
 return p,selector
LP,SELECT=lock()
def hud():
 p={}
 a=A(MAIN);i=a.i
 i(36,'v0','sp',0x308);a.b(5,'s2','z','skip');a.nop();a.b(5,'v0','z','skip');i(15,'t0','z',0x800a)
 i(36,'t1','t0',0xc47b);i(9,'t2','z',13);a.b(5,'t1','t2','skip');i(36,'t1','t0',0xc478)
 i(9,'t2','z',2);a.b(5,'t1','t2','skip');i(36,'t1','t0',0xc460)
 a.nop();a.b(5,'t1','z','skip');a.nop()
 i(9,'sp','sp',-128);i(43,'ra','sp',0x7c);i(43,'s0','sp',0x78);i(43,'s1','sp',0x74)
 a.ptr('s0',0x80099DF0);i(9,'s1','z',12)
 a.j(ROWS,True);a.nop()
 i(35,'ra','sp',0x7c);i(35,'s0','sp',0x78);i(35,'s1','sp',0x74);i(9,'sp','sp',128)
 a.label('skip');a.j(END);a.nop()
 p.update(a.out(END));p[0x800B561C]=0x08000000|(MAIN>>2&0x3ffffff)
 # Stock drawing section skips directly to END, so unused tail stays untouched.
 a=A(ROWS);i=a.i;r=a.r
 i(43,'ra','sp',0x70)
 # Native auto and secondary IDs, original mode flags (lower halfword)
 i(36,'a2','s0',2);i(36,'a3','s0',3);i(37,'t0','s0',0);i(9,'t1','z',-1)
 i(43,'t0','sp',0x14)
 # Check if the separate optional hook is active before reading its selector.
 a.ptr('t2',HOOK);i(35,'t2','t2',0);a.ptr('t3',LP[HOOK]);a.b(5,'t2','t3','nolock');a.ptr('t2',SELECT)
 # ptr emits two words, second is only executed if no branch, first in delay slot;
 # branch target does not use t2.
 i(33,'t1','t2',0);a.nop()
 a.label('nolock');i(43,'t1','sp',0x10);a.ptr('a1',fmt[0]);a.j(DRAW,True);a.nop()
 # output X/Y/Z
 for reg,off in [('a2',0xac),('a3',0xc4),('t0',0xdc)]:i(35,reg,'s0',off)
 r(3,'a2','z','a2',9);r(3,'a3','z','a3',9);r(3,'t0','z','t0',9)
 i(43,'t0','sp',0x10);a.ptr('a1',fmt[1]);a.j(DRAW,True);a.nop()
 # Angle and lens high signed halves; same fixed-point values as native.
 i(33,'a2','s0',0xf6);i(33,'a3','s0',0x10e);i(33,'t0','s0',0x126);a.nop()
 i(43,'t0','sp',0x10);a.ptr('a1',fmt[2]);a.j(DRAW,True);a.nop()
 # Two native actor roots, stride 416.
 a.ptr('t2',0x801099A8);i(33,'a2','t2',6);i(33,'a3','t2',8);i(33,'t0','t2',0x1a6);i(33,'t1','t2',0x1a8)
 i(43,'t0','sp',0x10);i(43,'t1','sp',0x14);a.ptr('a1',fmt[3]);a.j(DRAW,True);a.nop()
 i(35,'ra','sp',0x70);a.nop();a.r(8,'z','ra','z');a.nop()
 p.update(a.out(0x8005C0DC))
 a=A(DRAW);i=a.i
 i(43,'ra','sp',0x6c);a.j(0x8005d640,True);i(9,'a0','sp',0x20)
 i(9,'a0','sp',0x20);i(9,'a1','z',12);a.j(0x80040d04,True);a.r(33,'a2','s1','z')
 i(35,'ra','sp',0x6c);i(9,'s1','s1',14);a.r(8,'z','ra','z');a.nop()
 p.update(a.out(fmtbase));p.update({fmtbase+j:struct.unpack_from('<I',data,j)[0] for j in range(0,len(data),4)})
 assert fmtbase+len(data)<=0x800790CC
 return p
HP=hud()
def half(p):
 return {a+i:(w>>(i*8))&65535 for a,w in p.items() for i in (0,2)}
def write(path,p,restore=False):
 h=half(p)
 # payload first, activation hooks last; restore disables hooks first.
 hooks={HOOK,HOOK+2,HOOK+4,HOOK+6,0x800B561C,0x800B561E}
 order=sorted(h,key=lambda a:((a in hooks)!=restore,a))
 with open(path,'w') as f:
  for a in order:
   if a>=OBASE:f.write('D00B08E0 0006\n')
   v=(word(a&~3)>>(8*(a&2)))&65535 if restore else h[a]
   f.write(f'{a:08X} {v:04X}\n')
def main():
 expected={'SLUS_009.63':'967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a','GAME.OVR':'9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7','FLUFF.OVR':'d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426'}
 for f,h in expected.items():assert hashlib.sha256(Path(f).read_bytes()).hexdigest()==h
 used={int(r['Address'],16) for f in ('ring.csv','ww3.csv','travel.csv','v2.csv','v3.csv','v4.csv','v5.csv','v6.csv') for r in csv.DictReader(open(f))}
 assert not (set(half(HP))|set(half(LP)))&used
 assert not set(half(HP))&set(half(LP))
 for name,p in [('HUD',HP),('Lock_P02',LP)]:
  write('GS_WW3_V7_'+name+'.txt',p);write('GS_Restore_WW3_V7_'+name+'.txt',p,True)
 with open('Preset_Selector.csv','w') as f:
  f.write('Preset,Edit this code line\nAutomatic,'+f'{SELECT:08X} FFFF\n')
  for n in range(76):f.write(f'P{n:02},{SELECT:08X} {n:04X}\n')
 with open('Address_Audit.csv','w') as f:
  f.write('Address,Retail,V7,Module,Original binary,File offset\n')
  for name,p in [('HUD',HP),('Lock',LP)]:
   for a,v in sorted(half(p).items()):f.write(f'{a:08X},{(word(a&~3)>>(8*(a&2)))&65535:04X},{v:04X},{name},{"GAME.OVR" if a>=OBASE else "SLUS_009.63"},{a-OBASE if a>=OBASE else a-BASE+0x800:X}\n')
 print('HUD',len(half(HP)),'Lock',len(half(LP)),'selector',hex(SELECT),'zero overlaps')
if __name__=='__main__':main()
