from v10 import I,R,J,read,words,halves,code,word,dis,sx,BASE,OBASE,Path,csv,A
import v10
base=read('GS_100_Complete_WW3_V11.txt');stock=read('GS_Restore_Stock_WW3_V11.txt');bp=words(base)
assert base.keys()<=stock.keys()
assert all(v==((word(a&~3)>>(8*(a&2)))&65535) for a,v in stock.items())
p={};groups={};v10.p=p;v10.groups=groups;v10.bp=bp
hook=v10.hook;redirect=v10.redirect
g='Apron_Routing'
# Native C4B00: local dominant side and local sign of target; keep world tangential delta.
a=A(0x800586E0,0x80058780,g);entry=a.pc
a.select(4);a.r(33,7,8,2);a.r(33,6,9,3)
a.i(33,14,5,6);a.i(33,15,5,8);a.r(33,14,14,2);a.r(33,15,15,3)
a.j(0x800C4B40);a.nop()
redirect(g,0x800C4B38,entry)
for addr in [0x800C4B6C,0x800C4B84,0x800C4BD0,0x800C4BE8]:
 assert word(addr) in (0x84A20006,0x84A20008)
 hook(g,addr,R(33,2,14 if word(addr)&65535==6 else 15))
# Predicate: a0 actor, a1 target; compare event-aware selected ring centre, return v0=1 when different.
a=A(0x8007EA5C,0x8007EAF8,g);different=a.pc
a.r(33,25,31);a.i(33,8,4,6);a.i(33,9,4,8);a.j(0x800588C4,True);a.nop()
a.r(33,14,2);a.r(33,15,3);a.i(33,8,5,6);a.i(33,9,5,8);a.j(0x800588C4,True);a.nop()
a.r(38,2,2,14);a.r(38,3,3,15);a.r(37,2,2,3);a.r(43,2,0,2);a.e(R(8,0,25));a.r(33,31,25)
# C063C apron pursuit: native state48 for floor targets; same transition for distant other-ring canvas/apron target.
pursuit=a.pc
a.i(9,2,0,2);a.b(4,5,2,'floor');a.i(9,2,0,1)
a.b(4,5,2,'compare');a.i(9,2,0,3)
a.b(5,5,2,'same');a.nop();a.label('compare')
a.r(33,5,4);a.r(33,4,16);a.j(different,True);a.nop()
a.b(5,2,0,'exit');a.nop()
a.label('same');a.j(0x800C07F0);a.nop()
a.label('floor');a.j(0x800C07BC);a.nop()
a.label('exit');a.j(0x800C07E4);a.nop();a.finish()
# Original function's frame already preserves ra; registers after continuation are dead/reloaded.
redirect(g,0x800C07B4,pursuit)
# C4C30: if target is on another ring and not on floor, face outward from apron rather than toward wrong/current ring.
a=A(0x800596B0,0x80059748,g);face=a.pc
a.i(35,5,16,0x17c);a.r(33,4,16);a.i(35,6,5,0x68);a.i(9,2,0,2)
a.b(4,6,2,'native');a.i(11,2,6,5)
a.b(4,2,0,'native');a.nop();a.b(4,6,0,'native');a.nop();a.j(different,True);a.nop()
a.b(4,2,0,'native');a.nop()
a.r(33,4,16);a.j(0x800589A0,True);a.i(9,5,0,128)
a.j(0x800C4D2C);a.nop()
a.label('native');a.i(35,2,16,0x17c);a.nop();a.j(0x800C4C9C);a.nop()
a.finish();redirect(g,0x800C4C94,face)
# Native inward target: reproduce dominant local axis and world point (+8 relative to centre).
a=A(0x80087888,0x80087920,g);inward=a.pc
a.select(16);a.r(33,10,8,2);a.r(33,11,9,3)
a.r(33,5,8);a.r(33,6,9)
a.b(1,10,1,'z');a.nop();a.r(35,10,0,10)
a.label('z');a.b(1,11,1,'axis');a.nop();a.r(35,11,0,11)
a.label('axis');a.r(42,12,11,10);a.b(4,12,0,'zaxis');a.nop()
a.i(9,5,0,8);a.j(0x800C4D10);a.r(35,5,5,2)
a.label('zaxis');a.i(9,6,0,8);a.j(0x800C4D10);a.r(35,6,6,3);a.finish()
redirect(g,0x800C4CD0,inward)
# State48 centre facing (native state already selected) and other native inward/outward helpers.
g='Transition_Facing'
# Use established V4 local wrapper on uncovered direct call sites.
for addr,dest,original in [(0x800C1374,0x80058990,0x800B71B8),(0x800CA6EC,0x80058990,0x800B71B8),(0x800CA700,0x80058990,0x800B71B8),(0x800CA910,0x80058990,0x800B71B8),(0x800CAA80,0x800589A0,0x800B7134)]:
 assert word(addr)==J(3,original);hook(g,addr,J(3,dest))
# Optional trace: epilogue hook C1F40, no state changes; data in same screened cave.
g='AI_Diagnostic'
a=A(0x80048DD8,0x80048F00,g);diag=a.pc
a.i(15,8,0,0x8004);a.i(13,8,8,0x8f00)
a.i(43,18,8,0);a.i(43,2,8,4)
a.i(35,9,8,0x54);a.nop();a.i(9,9,9,1);a.i(43,9,8,0x54)
for src,dst in [(4,8),(8,12),(12,16),(0x60,20),(0x68,24),(0x80,28),(0x98,32),(0x9C,36),(0xBC,40),(0xF8,44),(0xC0,48),(0xC8,52),(0xD0,56),(0x17C,60)]:
 a.i(35,9,18,src);a.nop();a.i(43,9,8,dst)
a.i(35,9,18,0x194);a.nop();a.i(35,9,9,0x40);a.nop();a.i(43,9,8,64)
# Target root/projected coordinates and region if target pointer non-null.
a.i(35,10,18,0x17c);a.nop();a.b(4,10,0,'done');a.nop()
for src,dst in [(4,68),(8,72),(12,76),(0x68,80)]:
 a.i(35,9,10,src);a.nop();a.i(43,9,8,dst)
a.label('done');a.e(word(0x800C1F40));a.j(0x800C1F48);a.e(word(0x800C1F44));a.finish()
redirect(g,0x800C1F40,diag)
# Separate native attack-selector return + post-input-dispatch observations.
a=A(0x8006365C,0x800636EC,g);sel=a.pc
a.i(15,8,0,0x8004);a.i(13,8,8,0x8f00);a.i(43,16,8,0x5c);a.i(43,2,8,0x60)
a.i(35,9,8,0x64);a.i(35,10,16,0xa8);a.i(9,9,9,1);a.i(43,10,8,0x58);a.i(43,9,8,0x64)
a.e(word(0x800C1730));a.j(0x800C1738);a.e(word(0x800C1734))
redirect(g,0x800C1730,sel)
post=a.pc
a.i(15,8,0,0x8004);a.i(13,8,8,0x8f00);a.i(43,16,8,0x68);a.i(43,2,8,0x6c)
a.i(35,9,16,0x194);a.i(35,10,8,0x74);a.i(35,9,9,0x40);a.i(9,10,10,1);a.i(43,9,8,0x70);a.i(43,10,8,0x74)
a.e(word(0x800BF97C));a.j(0x800BF984);a.e(word(0x800BF980))
redirect(g,0x800BF97C,post)
a.finish()
h=halves(p);assert not h.keys()&stock.keys()
restore={x:(word(x&~3)>>(8*(x&2)))&65535 for x in h}
runtime={x:(word(x&~3)>>(8*(x&2)))&65535 for x in range(0x80048F00,0x80048F78,2)}
assert not runtime.keys()&(stock.keys()|h.keys())
core={x:v for x,v in sorted(h.items()) if groups[x&~3]!='AI_Diagnostic'}
dr={x:v for x,v in sorted(h.items()) if groups[x&~3]=='AI_Diagnostic'}
out=Path('out12')
def output():
 out.mkdir(exist_ok=True)
 def write(n,q): (out/n).write_text(code(q))
 for g in sorted(set(groups.values())):
  q={x:v for x,v in sorted(h.items()) if groups[x&~3]==g};write(f'GS_100_WW3_V12_{g}.txt',q)
  write(f'GS_Restore_WW3_V12_{g}.txt',{x:restore[x] for x in q}|(runtime if g=='AI_Diagnostic' else {}))
 write('GS_100_WW3_V12_Additional.txt',core)
 (out/'GS_100_Complete_WW3_V12.txt').write_text(Path('GS_100_Complete_WW3_V11.txt').read_text()+code(core))
 write('GS_Rollback_WW3_V12_to_V11.txt',{x:restore[x] for x in core})
 (out/'GS_Restore_Stock_WW3_V12.txt').write_text(code(restore|runtime)+Path('GS_Restore_Stock_WW3_V11.txt').read_text())
 with (out/'Address_Audit.csv').open('w') as f:
  w=csv.writer(f);w.writerow(['Module','Address','Retail/V11','V12','Binary','File offset'])
  for x,v in sorted(h.items()):w.writerow([groups[x&~3],f'{x:08X}',f'{restore[x]:04X}',f'{v:04X}','GAME.OVR' if x>=OBASE else 'SLUS_009.63',f'{x-OBASE if x>=OBASE else x-BASE+0x800:X}'])
  for x,v in runtime.items():w.writerow(['Diagnostic runtime-only',f'{x:08X}',f'{v:04X}','runtime','SLUS_009.63',f'{x-BASE+0x800:X}'])
 print('baseline',len(base),'additional',len(core),'complete',len(base)+len(core),'diagnostic',len(dr),'stock',len(stock)+len(h)+len(runtime))
if __name__=='__main__':output()
