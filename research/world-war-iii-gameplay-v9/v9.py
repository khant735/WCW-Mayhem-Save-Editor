from d import *
from cpu5 import CPU,s32
import csv,hashlib
from collections import Counter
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
def code(h):
 return ''.join(('D00B08E0 0006\n' if a>=OBASE else '')+f'{a:08X} {v:04X}\n' for a,v in h.items())
base=read('base.txt');stock=read('restore.txt');bp=words(base)
p={};groups={};group='Apron_Exit';pc=0x8005BDB0
def emit(w):
 global pc
 assert pc not in p;p[pc]=w;groups[pc]=group;pc+=4
def hook(a,w,expected):
 assert bp.get(a,word(a))==expected and a not in p,(hex(a),hex(bp.get(a,word(a))),hex(expected))
 p[a]=w;groups[a]=group
def stub(native,sites):
 a=pc
 emit(I(15,25,0,native>>16));emit(I(13,25,25,native));emit(J(2,0x80058780));emit(0)
 for s in sites:hook(s,J(3,a),J(3,native))
 return a
# Native input and its CPU target calculation run before the local comparison.
exitpc=pc
emit(R(33,24,31));emit(I(33,8,16,6));emit(I(33,9,16,8))
emit(J(3,0x800588C4));emit(0);emit(R(33,31,24))
emit(R(33,3,8,2));emit(R(33,14,9,3)) # v1 used for X, preserve Z in t6
# Above overwrote offset v1 before using it: calculate Z first instead.
p[exitpc+24]=R(33,14,9,3);p[exitpc+28]=R(33,3,8,2)
emit(J(2,0x800BA4A0));emit(0)
hook(0x800BA49C,J(2,exitpc),I(33,3,16,6))
hook(0x800BA4CC,R(33,3,14),I(33,3,16,8))
# CPU indirect input generation compares generated target to world root.
# Localize B69C8 only at B6B40's call (nested calls already local select ring 1).
cpu_input=stub(0x800B69C8,[0x800B6B9C])
# Untouched caller and state 48 code; native frame and delay slots.
group='Corner_Dive'
# Newly covered nudge sites (linked opponent and state 63), angle site.
nudge=stub(0x800B7D28,[0x800B935C,0x800CA664])
face_nudge=stub(0x800B71B8,[0x800CA670])
side=stub(0x800B72D8,[0x800C2C60,0x800C399C,0x800C9BB4])
distance=stub(0x800B73CC,[0x800BC704,0x800C76E0])
outward=stub(0x800B70DC,[0x800C9640])
hook(0x800B7244,J(3,0x8002102C),J(3,0x800B6E58))
# Dive input native writes rotated delta relative to origin, translate this single call.
dive_input=stub(0x800B69C8,[0x800C83FC])
# CPU dive facing native world opponent target remains untouched; fallback fixed point translated.
cpu_face=pc
emit(I(35,8,4,0x17c));emit(0)
emit(I(4,0,8,6));emit(0)
emit(I(36,8,8,0xa8));emit(0)
emit(I(5,0,8,2));emit(0)
emit(J(2,0x800B6E58));emit(0)
emit(J(2,0x8002102C));emit(0)
# first branch points at fallback jump (index 10), not its delay.
p[cpu_face+8]=I(4,0,8,7)
hook(0x800C845C,J(3,cpu_face),J(3,0x800B6E58))
assert pc<=0x8005BE9C
# Landing: optional, previously V5 optional failed as a whole. Test native apron clamp only.
group='Optional_Landing';pc=0x80048004
landing=stub(0x800CFAB8,[0x800C63D4])
assert pc<=0x800480EC
h=halves(p);assert not base.keys()&h.keys()
# Also no collision with old research audits, including superseded experiments.
for f in ('ring.csv','v5.csv','v6.csv','v7.csv','complete.csv'):
 used={int(r['Address'],16) for r in csv.DictReader(open(f))}
 allowed={a+i for a in [0x800B7244,0x800C83FC,0x800C9640,0x800C2C60,0x800C399C,0x800C9BB4,0x800BC704,0x800C76E0,0x800C845C,0x800C63D4] for i in (0,2)} if f=='v5.csv' else set()
 assert not (used&h.keys())-allowed,(f,[hex(a) for a in (used&h.keys())-allowed])
assert base.keys()==stock.keys()
for a,v in stock.items():assert v==(word(a&~3)>>(8*(a&2))&65535),(hex(a),hex(v))
rest=halves({a:word(a) for a in p})
core={a:v for a,v in h.items() if groups[a&~3]!='Optional_Landing'}
opt={a:v for a,v in h.items() if groups[a&~3]=='Optional_Landing'}
def output():
 out=Path('out9');out.mkdir(exist_ok=True)
 for g in ('Apron_Exit','Corner_Dive','Optional_Landing'):
  q={a:v for a,v in sorted(h.items()) if groups[a&~3]==g}
  (out/f'GS_100_WW3_V9_{g}.txt').write_text(code(q))
  (out/f'GS_Restore_WW3_V9_{g}.txt').write_text(code({a:rest[a] for a in q}))
 (out/'GS_100_Complete_WW3_V9.txt').write_text(Path('base.txt').read_text()+code(dict(sorted(core.items()))))
 (out/'GS_100_WW3_V9_Additional.txt').write_text(code(dict(sorted(core.items()))))
 (out/'GS_Rollback_WW3_V9_to_V8.txt').write_text(code(dict(sorted(rest.items()))))
 (out/'GS_Restore_Stock_WW3_V9.txt').write_text(code(dict(sorted(rest.items())))+Path('restore.txt').read_text())
 with (out/'Address_Audit.csv').open('w') as f:
  w=csv.writer(f);w.writerow(['Module','Address','Retail','V8','V9','Binary','File offset'])
  for a,v in sorted(h.items()):w.writerow([groups[a&~3],f'{a:08X}',f'{rest[a]:04X}',f'{rest[a]:04X}',f'{v:04X}','GAME.OVR' if a>=OBASE else 'SLUS_009.63',f'{a-OBASE if a>=OBASE else a-BASE+0x800:X}'])
 print('base',len(base),'core',len(core),'optional',len(opt),'total',len(base)+len(core))
if __name__=='__main__':output()
