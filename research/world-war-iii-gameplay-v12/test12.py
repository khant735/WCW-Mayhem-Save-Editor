from v12 import *
from cpu5 import CPU,s32
from itertools import product
N=0
def check(v,*m):
 global N
 assert v,m
 N+=1
centres=[(0,0),(-1904,-1904),(0,-3808)]
def setup(patch,ring,xy,otherxy,region=3,otherregion=2,event=13,slot=0,other_ring=None,override=0):
 c=CPU(patch)
 a=0x800f99a8+slot*0x1a0;b=0x800f99a8+(1-slot)*0x1a0
 c.put(0x8009c47b,1,event)
 for ptr,loc,rr,reg,idx,other in [(a,xy,ring,region,slot,b),(b,otherxy,ring if other_ring is None else other_ring,otherregion,1-slot,a)]:
  x,z=loc;dx,dz=centres[rr]
  for off,n,v in [(4,2,idx),(6,2,x+dx),(8,2,z+dz),(10,2,400),(12,2,x+dx),(14,2,z+dz),(0x22,2,x+dx),(0x24,2,z+dz),(0x68,4,reg),(0x70,4,reg),(0x17c,4,other),(0x194,4,0x41000+idx*0x100),(0xB8,1,override if ptr==a else 0)]:
   c.put(ptr+off,n,v)
 c.r[4]=a;c.put(0x800D8B24+slot,1,1)
 return c,a,b
full=bp|words(core)
# Compare exact translated native apron predicate on same local side/target, including thresholds, overrides and both slots.
sides=[(800,0),(-800,0),(0,800),(0,-800),(800,250),(-800,-250),(250,800),(-250,-800)]
for ring,slot,(x,z),dx,dz,override,rr in product(range(3),range(2),sides,[-300,-240,-239,0,239,240,300],[-300,-240,-239,0,239,240,300],[0,1],[2,1]):
 # All apron sample roots within nearest ring cell.
 target=(x+dx,z+dz)
 c,a,b=setup(full,ring,(x,z),target,slot=slot,override=override,otherregion=rr)
 d,aa,bb=setup({},0,(x,z),target,slot=slot,override=override,otherregion=rr)
 before=dict(c.m);v=c.run(0x800C4B00);expected=d.run(0x800C4B00)
 check(v==expected,ring,slot,x,z,target,v,expected)
 check(c.m==before)
# Native no-WW3 exact return even outside ring-centre; no rebase.
for root,target in product(sides,sides):
 c,a,b=setup(full,2,root,target,event=2);d,aa,bb=setup(bp,2,root,target,event=2)
 check(c.run(0x800C4B00)==d.run(0x800C4B00))
# Pursuit continuation when target not on floor, selected ring awareness. Run from native branch.
for ring,other,slot,region,event in product(range(3),range(3),range(2),[0,1,2,3,5],[13,2]):
 c,a,b=setup(full,ring,(800,0),(0,0),slot=slot,other_ring=other,otherregion=region,event=event)
 c.r[16]=a;c.r[4]=b;c.r[5]=region
 c.run(0x800C07B4,stop=(0x800C07BC,0x800C07E4,0x800C07F0))
 check(c.last_pc==(0x800C07BC if region==2 else 0x800C07E4 if region in (1,3) and ring!=other and event==13 else 0x800C07F0),ring,other,region,event,hex(c.last_pc))
# Inward facing point: compare local native C4C30 for same ring, and outward for other-ring canvas targets.
# Stub only trigonometry function, capture input arguments and actor root at entry; wrapper may pass local points.
def capture(c,pc):
 a=c.r[4]
 return (s32(c.r[5])-sx(c.get(a+6,2)),s32(c.r[6])-sx(c.get(a+8,2)),c.r[7])
def face(patch,ring,other,root,slot,event):
 c,a,b=setup(patch,ring,root,(0,0),slot=slot,other_ring=other,otherregion=1,event=event)
 args=[]
 def stub(q):
  args.append(capture(q,0));q.r[2]=1
 before=bytes(c.get(a+i,1) for i in range(0x1a0))
 c.run(0x800C4C30,{0x800B6E58:stub})
 check(len(args)==1,ring,other,root,args)
 check(bytes(c.get(a+i,1) for i in range(0x1a0))==before,ring,other,root)
 return args[0]
for ring,other,slot,root,event in product(range(3),range(3),range(2),sides,[13,2]):
 v=face(full,ring,other,root,slot,event)
 if event==2:
  expected=face(bp,ring,other,root,slot,event)
 elif ring==other:
  expected=face({},0,0,root,slot,event)
 else:
  x,z=root;expected=((1600 if x>=0 else -1600)-x,0,128) if abs(x)>abs(z) else (0,(1600 if z>=0 else -1600)-z,128)
 check(v==expected,ring,other,root,v,expected)
# Transition-facing wrapper: actual native helper, heading only stubbed; preserve wrestler fields after frame translation.
for ring,slot,root in product(range(3),range(2),sides):
 c,a,b=setup(full,ring,root,(0,0),slot=slot)
 c.r[5]=128;args=[]
 def stub(q):args.append(capture(q,0));q.r[2]=1
 before=bytes(c.get(a+i,1) for i in range(0x1a0))
 c.run(0x80058990,{0x800B6E58:stub})
 x,z=root;expected=(8-x,0,128) if abs(x)>abs(z) else (0,8-z,128)
 check(args==[expected],ring,slot,root,args,expected)
 check(bytes(c.get(a+i,1) for i in range(0x1a0))==before)
# Diagnostic epilogue preserves return, restored regs and actor data; snapshot matches field words.
for slot in range(2):
 c,a,b=setup(bp|p,slot,(800,0),(0,0),slot=slot)
 c.r[18]=a;c.r[2]=0x1234;c.r[29]=0x30000
 for i,r in enumerate([16,17,18,19,31]):c.put(0x30010+4*i,4,c.end if r==31 else 0x7000+i)
 c.put(c.get(a+0x194,4)+0x40,4,0x80)
 before=bytes(c.get(a+i,1) for i in range(0x1a0))
 c.run(0x800C1F40)
 check(c.r[2]==0x1234)
 check(c.get(0x80048F00,4)==a)
 check(c.get(0x80048F04,4)==0x1234)
 check(c.get(0x80048F40,4)==0x80)
 check(c.get(0x80048F3C,4)==b)
 check(bytes(c.get(a+i,1) for i in range(0x1a0))==before)
 check(c.r[29]==0x30028)
# Native selector epilogue and post-dispatch instrumentation preserve original return/register semantics.
for slot in range(2):
 c,a,b=setup(bp|p,slot,(800,0),(0,0),slot=slot)
 c.r[16]=a;c.r[2]=0x20;c.r[29]=0x30000
 c.put(a+0xA8,4,0x01020304)
 for i in range(7):c.put(0x30010+4*i,4,c.end if i==6 else 0x7000+i)
 c.run(0x800C1730)
 check(c.r[2]==0x20);check(c.r[29]==0x30030)
 check(c.get(0x80048F5C,4)==a);check(c.get(0x80048F60,4)==0x20);check(c.get(0x80048F64,4)==1)
 check(c.get(0x80048F58,4)==0x01020304)
 c.r[16]=a;c.r[2]=4;c.put(a+0x5C,4,10);c.put(c.get(a+0x194,4)+0x40,4,0x80)
 c.run(0x800BF97C,stop=0x800BF988)
 check(c.r[17]==4 and c.r[3]==10 and c.r[2]==10)
 check(c.get(0x80048F68,4)==a and c.get(0x80048F6C,4)==4)
 check(c.get(0x80048F70,4)==0x80 and c.get(0x80048F74,4)==1)
check(read(out/'GS_100_Complete_WW3_V12.txt')==base|core)
check(read(out/'GS_Rollback_WW3_V12_to_V11.txt')=={x:restore[x] for x in core})
check(read(out/'GS_Restore_Stock_WW3_V12.txt')==stock|restore|runtime)
check(not core.keys()&dr.keys())
check(Path(out/'GS_100_Complete_WW3_V12.txt').read_text().startswith(Path('GS_100_Complete_WW3_V11.txt').read_text()))
print('PASS',N,'assertions')
