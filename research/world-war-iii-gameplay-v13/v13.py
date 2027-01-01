from v10 import *
import v10,heapq
base=read('GS_100_Complete_WW3_V12.txt');stock=read('GS_Restore_Stock_WW3_V12.txt');bp=words(base)
assert base.keys()<=stock.keys() and all(v==((word(a&~3)>>(8*(a&2)))&65535) for a,v in stock.items())
p={};groups={};v10.p=p;v10.groups=groups;v10.bp=bp
hook=v10.hook;redirect=v10.redirect
# Correct V11's exclusive X-offset predicate. Both extra rings have nonzero Z offset.
g='Corner_Ring3';over={}
for addr in (0x8005930C,0x80047EDC):
 old=bp[addr];assert old>>26==4 and (old>>21)&31==2 and (old>>16)&31==0
 new=old^(1<<21);over[addr+2]=new>>16
# Target apron side: calculate axis using TARGET's local root, then use original +/-272 in world coordinates.
g='Target_Approach'
a=A(0x800636EC,0x8006377C,g);target=a.pc
a.r(33,13,8);a.r(33,4,2);a.select(4)
a.r(33,14,8,2);a.r(33,15,9,3)
a.r(33,10,14);a.b(1,10,1,'z');a.nop();a.r(35,10,0,10)
a.label('z');a.r(33,11,15);a.b(1,11,1,'axis');a.nop();a.r(35,11,0,11)
a.label('axis');a.r(42,12,11,10);a.b(4,12,0,'zaxis');a.nop()
a.b(6,14,0,'xp');a.nop();a.r(35,13,0,13)
a.label('xp');a.r(33,8,8,13);a.i(41,8,5,0x22);a.j(0x800B8768);a.i(41,9,5,0x24)
a.label('zaxis');a.b(6,15,0,'zp');a.nop();a.r(35,13,0,13)
a.label('zp');a.r(33,9,9,13);a.i(41,8,5,0x22);a.j(0x800B8768);a.i(41,9,5,0x24);a.finish()
redirect(g,0x800B86AC,target)
# Floor approach to canvas: preserve native corner rule and side offset but in target ring frame.
a=A(0x8007114C,0x800711D8,g);floor=a.pc
a.i(35,8,4,0x68);a.i(9,9,0,2);a.b(5,8,9,'native');a.nop()
a.i(35,5,4,0x17c);a.nop();a.b(4,5,0,'native');a.nop();a.select(5)
a.i(33,8,4,6);a.i(33,9,4,8);a.r(33,8,8,2);a.r(33,9,9,3)
a.r(33,10,8);a.b(1,10,1,'z');a.nop();a.r(35,10,0,10)
a.label('z');a.r(33,11,9);a.b(1,11,1,'check');a.nop();a.r(35,11,0,11)
a.label('check');a.j(0x80072D78);a.nop();a.label('native');a.j(0x800B85D4);a.nop();a.finish()
a=A(0x80072D78,0x80072DFC,g);a.i(10,12,10,761);a.b(5,12,0,'done');a.i(10,12,11,761);a.b(5,12,0,'done');a.r(42,12,11,10)
a.b(4,12,0,'zaxis');a.i(9,13,0,1144)
a.b(1,8,1,'xp');a.nop();a.r(35,13,0,13)
a.label('xp');a.r(35,13,13,2);a.e(R(8,0,31));a.i(41,13,4,0x22)
a.label('zaxis');a.b(1,9,1,'zp');a.nop();a.r(35,13,0,13)
a.label('zp');a.r(35,13,13,3);a.i(41,13,4,0x24)
a.label('done');a.e(R(8,0,31));a.nop();a.finish()
assert word(0x800B8760)==J(3,0x800B85D4);hook(g,0x800B8760,J(3,floor))
# Floor cell graph. The 3 blocked cells correspond to complete apron footprints.
xs=(-3608,-2856,-952,952,1705);zs=(-5512,-4760,-2856,-952,952,1705)
cx=(-3232,-1904,0,1328);cz=(-5136,-3808,-1904,0,1328)
coords=[(x,z) for z in cz for x in cx];blocked={6,9,14}
def adjacent(i):
 row,col=divmod(i,4)
 return [n for n in (i-4 if row else -1,i+4 if row<4 else -1,i-1 if col else -1,i+1 if col<3 else -1) if n>=0]
def dist(i,j):return sum(abs(x-y) for x,y in zip(coords[i],coords[j]))
def nextstep(src,dst):
 if src in blocked or src==dst or dst in adjacent(src):return 0
 # Dijkstra to destination with blocked destination allowed as terminal, never intermediate.
 q=[(0,src,src)];seen=set()
 while q:
  d,n,first=heapq.heappop(q)
  if n in seen:continue
  seen.add(n)
  if n==dst:return first-src
  for m in adjacent(n):
   if m in blocked and m!=dst:continue
   if m not in seen:heapq.heappush(q,(d+dist(n,m),m,m if n==src else first))
 raise AssertionError((src,dst))
table=[nextstep(i,j)&15 for i in range(20) for j in range(20)]
packed=bytes(table[i]|table[i+1]<<4 for i in range(0,400,2))
import struct
data=packed+b''.join(struct.pack('<hh',*pos) for pos in coords)
g='Floor_Route';dataaddr=0x8006D6E8
a=A(dataaddr,0x8006D818,g)
for (w,) in struct.iter_unpack('<I',data):a.e(w)
# classifier: a0=x a1=z, v0=cell or -1. preserve t7,t8,t9.
a=A(0x8007340C,0x8007350C,g);cell=a.pc
a.i(10,8,4,xs[0]);a.b(5,8,0,'bad');a.i(10,8,4,xs[-1]);a.b(4,8,0,'bad');a.i(10,8,5,zs[0]);a.b(5,8,0,'bad');a.i(10,8,5,zs[-1]);a.b(4,8,0,'bad');a.r(33,2,0)
for i,bnd in enumerate(xs[1:-1]):
 a.i(10,8,4,bnd);a.b(5,8,0,'row');a.nop();a.i(9,2,2,1)
a.label('row')
for i,bnd in enumerate(zs[1:-1]):
 a.i(10,8,5,bnd);a.b(5,8,0,'ret');a.nop();a.i(9,2,2,4)
a.label('ret');a.e(R(8,0,31));a.nop()
a.label('bad');a.e(R(8,0,31));a.i(9,2,0,-1);a.finish()
# code cave for route wrapper.
a=A(0x8004F3EC,0x8004F51C,g);route=a.pc
a.i(15,8,0,0x800A);a.i(36,8,8,0xC47B);a.i(9,9,0,13);a.b(5,8,9,'native');a.nop()
a.i(36,8,4,0x82);a.i(35,9,4,0x68);a.b(5,8,0,'native');a.i(9,8,0,2);a.b(5,9,8,'native');a.nop()
a.i(35,8,4,0x60);a.nop();a.i(9,8,8,-4);a.i(11,8,8,2);a.b(4,8,0,'native');a.nop()
a.r(33,25,31);a.r(33,24,4)
a.i(33,4,24,6);a.i(33,5,24,8);a.j(cell,True);a.nop()
a.b(1,2,0,'fallback');a.r(33,15,2)
a.i(33,4,24,0x22);a.i(33,5,24,0x24);a.j(cell,True);a.nop()
a.b(1,2,0,'fallback');a.nop()
# table offset = source*10 + destination/2.
a.e((15<<16)|(8<<11)|(3<<6));a.e((15<<16)|(9<<11)|(1<<6));a.r(33,8,8,9)
a.e((2<<16)|(9<<11)|(1<<6)|2);a.r(33,8,8,9)
a.i(15,10,0,0x8006);a.i(13,10,10,0xD6E8);a.r(33,8,8,10);a.i(36,9,8,0);a.i(12,2,2,1)
a.b(4,2,0,'low');a.nop();a.e((9<<16)|(9<<11)|(4<<6)|2)
a.label('low');a.i(12,9,9,15);a.b(4,9,0,'done');a.nop()
a.e((9<<16)|(9<<11)|(28<<6));a.e((9<<16)|(9<<11)|(28<<6)|3)
a.r(33,9,9,15);a.e((9<<16)|(9<<11)|(2<<6));a.r(33,10,10,9)
a.i(37,8,10,200);a.i(37,9,10,202);a.i(41,8,24,0x22);a.i(41,9,24,0x24)
a.label('done');a.e(R(8,0,25));a.r(33,31,25)
a.label('fallback');a.r(33,4,24);a.r(33,31,25)
a.label('native');a.j(0x800D2948);a.nop();a.finish()
assert word(0x800CB0BC)==J(3,0x800D2948);hook(g,0x800CB0BC,J(3,route))
h=halves(p);assert not h.keys()&stock.keys()
assert over.keys()<=base.keys()
add=over|h;rollback={x:base[x] if x in over else (word(x&~3)>>(8*(x&2)))&65535 for x in add}
out=Path('out13')
def output():
 out.mkdir(exist_ok=True)
 def write(n,q):(out/n).write_text(code(q))
 groups2={x:groups[x&~3] for x in h}|{x:'Corner_Ring3' for x in over}
 for g in sorted(set(groups2.values())):
  q={x:v for x,v in sorted(add.items()) if groups2[x]==g};write('GS_100_WW3_V13_'+g+'.txt',q)
  write('GS_Rollback_WW3_V13_'+g+'.txt',{x:rollback[x] for x in q})
 # Do not stack complete V12 with two conflicting V13 overrides. Consolidation merges them exactly once.
 write('GS_100_Complete_WW3_V13.txt',base|add)
 write('GS_100_Complete_WW3_V13_Corner_Only.txt',base|over)
 diag=read('GS_100_WW3_V12_AI_Diagnostic.txt');assert not diag.keys()&(base.keys()|add.keys()) and diag.keys()<=stock.keys()
 write('GS_100_Complete_WW3_V13_Diagnostic.txt',base|add|diag)
 write('GS_Restore_Stock_WW3_V13.txt',{x:v for x,v in rollback.items() if x not in stock}|stock)
 write('GS_Rollback_WW3_V13_to_V12.txt',rollback)
 # Separate compatible additions for testing; corner replacement not additive.
 write('GS_100_WW3_V13_AI_Additional.txt',h)
 with (out/'Address_Audit.csv').open('w') as f:
  w=csv.writer(f);w.writerow(['Module','Address','V12','V13','Stock','Binary'])
  for x,v in sorted(add.items()):w.writerow([groups2[x],f'{x:08X}',f'{rollback[x]:04X}',f'{v:04X}',f'{(word(x&~3)>>(8*(x&2)))&65535:04X}','GAME.OVR' if x>=OBASE else 'SLUS_009.63'])
 print('additional',len(add),'overlaps',len(over),'complete',len(base|add),'stock',len(stock|h))
if __name__=='__main__':output()
