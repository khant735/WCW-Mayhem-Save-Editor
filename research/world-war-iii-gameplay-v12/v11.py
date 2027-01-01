from v10 import I,R,J,read,words,halves,code,word,dis,sx,BASE,OBASE,Path,csv
from v10 import A as A10
import hashlib
base=read('GS_100_Complete_WW3_V10.txt')
stock=read('GS_Restore_Stock_WW3_V10.txt')
bp=words(base)
for a,v in stock.items():assert v==(word(a&~3)>>(8*(a&2)))&65535
p={};groups={}
# Reuse assembler but keep its patch map local to this generator.
import v10
v10.p=p;v10.groups=groups;v10.bp=bp
A=A10
def redirect(g,a,target):v10.redirect(g,a,target)
# Detect ring 2 using existing event-aware selector. Only ring 2 needs correction.
# Root-derived corner flags: keep timer, region, native thresholds and writes.
g='Corner_Flag';a=A(0x800592F0,0x80059394,g);entry=a.pc
a.r(33,13,2) # saved original timer v0
a.select(16)
a.b(4,2,0,'unchanged');a.nop()
a.r(33,8,8,2);a.r(33,9,9,3)
a.label('unchanged')
a.r(33,4,8);a.r(33,3,9);a.i(35,19,16,0x68)
a.j(0x800BDCA0);a.r(33,2,13);a.finish()
assert word(0x800BDC94)==0x96040006 and word(0x800BDC98)==0x8E130068
redirect(g,0x800BDC94,entry)
# Dispatch gate: only reject stale corner bit in ring2 when on canvas and
# either local axis lies strictly inside the stock corner threshold.
# Keep pre-existing input bits, actor flag and normal dispatch branches.
g='Corner_Dispatch';a=A(0x80047EBC,0x80047F5C,g);entry=a.pc
a.r(33,13,2)
a.select(16)
a.i(36,14,16,0x79)
a.b(4,2,0,'done');a.i(35,15,16,0x68)
a.i(9,12,0,1)
a.b(5,15,12,'done');a.r(33,8,8,2)
a.r(33,9,9,3)
a.i(33,15,16,0x40);a.nop()
a.i(10,12,15,5);a.b(5,12,0,'abs');a.i(9,12,0,472)
a.i(9,12,0,264)
a.label('abs')
a.b(1,8,1,'z');a.nop();a.r(35,8,0,8)
a.label('z');a.b(1,9,1,'check');a.nop();a.r(35,9,0,9)
a.label('check');a.r(42,15,8,12);a.b(5,15,0,'clear');a.r(42,15,9,12)
a.b(4,15,0,'done');a.nop()
a.label('clear');a.i(12,14,14,0xfffe)
a.label('done');a.r(33,3,14);a.j(0x800BA158);a.r(33,2,13);a.finish()
assert word(0x800BA150)==0x92030079 and word(0x800BA154)==0
redirect(g,0x800BA150,entry)
h=halves(p);assert not h.keys()&stock.keys()
restore={a:(word(a&~3)>>(8*(a&2)))&65535 for a in h}
out=Path('out11')
def output():
 out.mkdir(exist_ok=True)
 for g in sorted(set(groups.values())):
  q={a:v for a,v in sorted(h.items()) if groups[a&~3]==g}
  (out/f'GS_100_WW3_V11_{g}.txt').write_text(code(q))
  (out/f'GS_Restore_WW3_V11_{g}.txt').write_text(code({a:restore[a] for a in q}))
  print(g,len(q))
 (out/'GS_100_WW3_V11_Additional.txt').write_text(code(dict(sorted(h.items()))))
 (out/'GS_100_Complete_WW3_V11.txt').write_text(Path('GS_100_Complete_WW3_V10.txt').read_text()+code(dict(sorted(h.items()))))
 (out/'GS_Rollback_WW3_V11_to_V10.txt').write_text(code(dict(sorted(restore.items()))))
 (out/'GS_Restore_Stock_WW3_V11.txt').write_text(code(dict(sorted(restore.items())))+Path('GS_Restore_Stock_WW3_V10.txt').read_text())
 with (out/'Address_Audit.csv').open('w') as f:
  w=csv.writer(f);w.writerow(['Module','Address','Retail/V10','V11','Binary','File offset'])
  for a,v in sorted(h.items()):w.writerow([groups[a&~3],f'{a:08X}',f'{restore[a]:04X}',f'{v:04X}','GAME.OVR' if a>=OBASE else 'SLUS_009.63',f'{a-OBASE if a>=OBASE else a-BASE+0x800:X}'])
 print('baseline',len(base),'additional',len(h),'complete',len(base)+len(h),'stock',len(stock)+len(h))
if __name__=='__main__':output()
