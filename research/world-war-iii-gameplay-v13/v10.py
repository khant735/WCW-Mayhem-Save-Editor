from d import *
import csv
from pathlib import Path
def I(op,rt,rs,n):return op<<26|rs<<21|rt<<16|(n&65535)
def R(fn,rd,rs,rt=0):return rs<<21|rt<<16|rd<<11|fn
def J(op,a):return op<<26|(a>>2&0x3ffffff)
def read(p):
 h={};guard=False
 for l in Path(p).read_text().splitlines():
  if not l.strip():continue
  a,v=map(lambda x:int(x,16),l.split())
  if a==0xD00B08E0:assert v==6 and not guard;guard=True;continue
  assert a>>24==0x80 and guard==(a>=OBASE),(hex(a),guard)
  assert a not in h;h[a]=v;guard=False
 assert not guard
 return h
def halves(p):return {a+i:(w>>(8*i))&65535 for a,w in p.items() for i in (0,2)}
def words(h):return {a:h.get(a,word(a)&65535)|(h.get(a+2,word(a)>>16)<<16) for a in {x&~3 for x in h}}
def code(h):return ''.join(('D00B08E0 0006\n' if a>=OBASE else '')+f'{a:08X} {v:04X}\n' for a,v in h.items())
base=read('GS_100_Complete_WW3_V9.txt');stock=read('GS_Restore_Stock_WW3_V9.txt');bp=words(base)
for a,v in stock.items():assert v==((word(a&~3)>>(8*(a&2)))&65535)
assert base.keys()<=stock.keys()
p={};groups={}
class A:
 def __init__(self,pc,end,g):self.pc=pc;self.end=end;self.g=g;self.labels={};self.fix=[]
 def e(self,w):
  assert self.pc<self.end and self.pc not in p
  p[self.pc]=w;groups[self.pc]=self.g;self.pc+=4
 def i(self,*x):self.e(I(*x))
 def r(self,*x):self.e(R(*x))
 def j(self,a,link=False):self.e(J(3 if link else 2,a))
 def nop(self):self.e(0)
 def label(self,n):self.labels[n]=self.pc
 def b(self,op,rs,rt,n):self.fix.append((self.pc,op,rs,rt,n));self.nop()
 def finish(self):
  for a,op,rs,rt,n in self.fix:p[a]=I(op,rt,rs,(self.labels[n]-a-4)//4)
 def select(self,actor):
  self.r(33,24,31);self.i(33,8,actor,6);self.i(33,9,actor,8);self.j(0x800588C4,True);self.nop();self.r(33,31,24)
def hook(g,a,w):
 assert a not in p and a not in bp
 p[a]=w;groups[a]=g
def redirect(g,a,target):
 hook(g,a,J(2,target));hook(g,a+4,0)
# 1: paired state 50 anchor / facing point. Native uses +/-504 and double that for facing.
g='Paired_Anchor';a=A(0x8002755c,0x80027628,g);anchor=a.pc
a.select(19);a.r(33,8,8,2);a.r(33,9,9,3)
a.b(6,8,0,'negx');a.i(9,17,0,-504);a.i(9,17,0,504);a.label('negx')
a.b(6,9,0,'negz');a.i(9,18,0,-504);a.i(9,18,0,504);a.label('negz')
# world facing point = 2*local anchor - offset, not 2*world anchor.
a.e((17<<16)|(10<<11)|(1<<6));a.e((18<<16)|(30<<11)|(1<<6))
a.r(35,10,10,2);a.r(35,30,30,3);a.i(41,10,29,0x60)
a.r(35,17,17,2);a.r(35,18,18,3);a.j(0x800B8E40);a.nop();a.finish()
redirect(g,0x800B8E04,anchor)
# paired anchor boundary check: localize s1 and s2 only for the +/-664 comparison.
bound=a.pc;a.select(19);a.r(33,2,17,2);a.r(33,3,18,3);a.i(9,2,2,664);a.i(12,2,2,65535)
# displaced branch at B92D0 must remain; hook only B92CC, use original preceding addiu delay.
a.j(0x800B92D0);a.nop()
hook(g,0x800B92CC,J(2,bound))
# B92D0 is branch? actually sltiu, now in delay and would execute with old v0.
# Replace it with nop and replay after the translation.
hook(g,0x800B92D0,0);p[a.pc-8]=J(2,0x800B92D4);p[a.pc-4]=I(11,2,2,1329)
# 2: bone gate. Select from actual actor root, leave world skeleton cache alone.
g='Bone_Proximity';a=A(0x8002C4A0,0x8002C568,g);bone=a.pc
a.select(4);a.r(33,14,2);a.r(33,15,3);a.e(word(0x800BDA64));a.j(0x800BDA6C);a.e(word(0x800BDA68))
redirect(g,0x800BDA64,bone)
load=a.pc;a.i(33,4,2,0);a.i(33,5,2,4);a.r(33,4,4,14);a.r(33,5,5,15);a.j(0x800BDAD4);a.nop()
redirect(g,0x800BDACC,load)
# 3: predicted landing point produced by native 800439A4 (shared scratch).
# Preserve scratch and actual world root. Copy X,Y,Z to stack input vector now dead.
g='Predicted_Landing';a=A(0x80061660,0x80061718,g);land=a.pc
a.r(33,7,2);a.select(16);a.i(33,10,7,0);a.i(33,11,7,4);a.i(37,12,7,2)
a.r(33,10,10,2);a.r(33,11,11,3);a.i(41,10,29,0x90);a.i(41,11,29,0x94);a.i(41,12,29,0x92)
a.i(9,4,29,0x90);a.i(33,3,4,0);a.j(0x800CC990);a.nop()
redirect(g,0x800CC988,land)
# 4: running corner/rope attack target direction after BDA64. Use local quadrant +
# same local frame for target; return to stock epilogue without changing either actor.
g='Approach_Gate';a=A(0x8005BCC4,0x8005BDB0,g);approach=a.pc
a.r(33,7,2);a.select(7);a.r(33,8,8,2);a.r(33,9,9,3)
a.r(33,10,8);a.b(1,8,1,'absx');a.nop();a.r(35,10,0,8);a.label('absx')
a.r(33,11,9);a.b(1,9,1,'absz');a.nop();a.r(35,11,0,9);a.label('absz')
a.r(42,12,11,10);a.b(4,12,0,'zaxis');a.nop()
a.i(33,10,16,0x22);a.nop();a.r(33,10,10,2);a.b(7,8,0,'xp');a.nop()
a.b(4,8,0,'fail');a.nop();a.r(42,2,10,8);a.j(0x800B9ACC);a.nop()
a.label('xp');a.r(42,2,8,10);a.j(0x800B9ACC);a.nop()
a.label('zaxis');a.i(33,10,16,0x24);a.nop();a.r(33,10,10,3);a.b(7,9,0,'zp');a.nop()
a.b(4,9,0,'fail');a.nop();a.r(42,2,10,9);a.j(0x800B9ACC);a.nop()
a.label('zp');a.r(42,2,9,10);a.j(0x800B9ACC);a.nop()
a.label('fail');a.j(0x800B9ACC);a.r(33,2,0);a.finish()
redirect(g,0x800B9A04,approach)
# 5: native state 100 axial paired motion and 101/102 quadrant motion.
# Localize projected coordinates in scratch registers, never in either wrestler.
g='Paired_Motion';a=A(0x80061854,0x8006190C,g)
# Entry stubs for 101/102: use t9 as continuation, selector preserves it.
a102=a.pc;a.i(9,6,0,10);a.i(15,25,0,0x800d);a.i(9,25,25,0xBA30);a.j(a.pc+28);a.nop()
a101=a.pc;a.i(9,6,0,15);a.i(15,25,0,0x800d);a.i(9,25,25,0xBAE8);a.j(a.pc+8);a.nop()
common=a.pc;assert common==a102+40
a.select(16);a.i(33,14,16,12);a.i(33,15,16,14);a.r(33,14,14,2);a.r(33,15,15,3);a.e(R(8,0,25));a.r(33,3,14)
redirect(g,0x800CBA28,a102);redirect(g,0x800CBAE0,a101)
for addr in [0x800CBA44,0x800CBA60,0x800CBA70,0x800CBA8C,0x800CBA9C,0x800CBAB8,0x800CBAC8,0x800CBAFC,0x800CBB14,0x800CBB24,0x800CBB40,0x800CBB50,0x800CBB6C,0x800CBB7C]:
 w=word(addr);assert w in (0x8602000C,0x8602000E);hook(g,addr,R(33,2,14 if w&0xffff==12 else 15))
# state 100 opponent-side selection: local projected point, native threshold logic unchanged.
opp=a.pc;a.select(5);a.i(33,14,5,12);a.i(33,15,5,14);a.r(33,14,14,2);a.r(33,15,15,3);a.j(0x800CBC24);a.r(33,3,15)
redirect(g,0x800CBC1C,opp);hook(g,0x800CBC3C,R(33,3,14))
# Use the same local projected point routine for own axis, but use separate scratch cave.
a=A(0x80062668,0x8006271C,g)
ownz=a.pc;a.i(15,25,0,0x800d);a.i(9,25,25,0xBC74);a.j(a.pc+24);a.i(9,7,0,14)
ownx=a.pc;a.i(15,25,0,0x800d);a.i(9,25,25,0xBCD8);a.j(a.pc+8);a.i(9,7,0,12)
a.select(16);a.r(33,7,16,7);a.i(33,14,7,0);a.nop()
# compare continuation to choose offset: z continuation is BC74, x BCD8.
a.i(13,15,0,0xBC74);a.i(12,7,25,65535);a.b(5,7,15,'x');a.nop();a.j(0x800CBC74);a.r(33,3,14,3)
a.label('x');a.j(0x800CBCD8);a.r(33,3,14,2);a.finish()
redirect(g,0x800CBC6C,ownz);redirect(g,0x800CBCD0,ownx)
# 6: other predicted motion paths: preserve world stack points for subsequent
# paired-animation vector subtraction; use local scratch for region tests only.
g='Paired_Landing';a=A(0x8007EF1C,0x8007EFC4,g)
c99=a.pc;a.i(15,25,0,0x800d);a.i(9,25,25,0xC038);a.j(a.pc+24);a.nop()
c98=a.pc;a.i(15,25,0,0x800d);a.i(9,25,25,0xC16C);a.j(a.pc+8);a.nop()
a.r(33,7,2);a.select(16);a.i(33,14,7,0);a.i(33,15,7,4);a.r(33,14,14,2);a.r(33,15,15,3);a.r(33,2,7);a.i(37,3,7,0);a.e(R(8,0,25));a.nop()
for start,xshift,zshift in [(0x800CC030,0x800CC03C,0x800CC068),(0x800CC164,0x800CC170,0x800CC19C)]:
 redirect(g,start,c99 if start==0x800CC030 else c98)
 hook(g,xshift,R(33,3,14));hook(g,xshift+4,0)
 hook(g,zshift,R(33,2,15));hook(g,zshift+4,0)
hook(g,0x800CC1D4,R(33,2,14));hook(g,0x800CC1F4,R(33,2,15))
# Validate no overlaps, including optional V9 landing restore.
h=halves(p);assert not stock.keys()&h.keys()
restore={a:(word(a&~3)>>(8*(a&2)))&65535 for a in h}
def output():
 out=Path('out10');out.mkdir(exist_ok=True)
 for g in sorted(set(groups.values())):
  q={a:v for a,v in sorted(h.items()) if groups[a&~3]==g}
  (out/f'GS_100_WW3_V10_{g}.txt').write_text(code(q))
  (out/f'GS_Restore_WW3_V10_{g}.txt').write_text(code({a:restore[a] for a in q}))
  print(g,len(q))
 (out/'GS_100_WW3_V10_Additional.txt').write_text(code(dict(sorted(h.items()))))
 (out/'GS_100_Complete_WW3_V10.txt').write_text(Path('GS_100_Complete_WW3_V9.txt').read_text()+code(dict(sorted(h.items()))))
 (out/'GS_Rollback_WW3_V10_to_V9.txt').write_text(code(dict(sorted(restore.items()))))
 (out/'GS_Restore_Stock_WW3_V10.txt').write_text(code(dict(sorted(restore.items())))+Path('GS_Restore_Stock_WW3_V9.txt').read_text())
 with (out/'Address_Audit.csv').open('w') as f:
  w=csv.writer(f);w.writerow(['Module','Address','Retail/V9','V10','Binary','File offset'])
  for a,v in sorted(h.items()):w.writerow([groups[a&~3],f'{a:08X}',f'{restore[a]:04X}',f'{v:04X}','GAME.OVR' if a>=OBASE else 'SLUS_009.63',f'{a-OBASE if a>=OBASE else a-BASE+0x800:X}'])
 print('baseline',len(base),'additional',len(h),'complete',len(base)+len(h),'stock',len(stock)+len(h))
if __name__=='__main__':output()

