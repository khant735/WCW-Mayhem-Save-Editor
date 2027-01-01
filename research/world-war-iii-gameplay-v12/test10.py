from v10 import *
from cpu5 import CPU,s32
from itertools import product
N=0
def check(v):
 global N
 assert v
 N+=1
full=bp|p
centres=[(0,0),(-1904,-1904),(0,-3808)]
def setup(patch,ring,xy,slot=0,event=13):
 c=CPU(patch);a=0x800f99a8+slot*0x1a0;b=0x800f99a8+(1-slot)*0x1a0;x,z=xy;dx,dz=centres[ring]
 c.put(0x8009c47b,1,event)
 for off,n,v in [(4,2,slot),(6,2,x+dx),(8,2,z+dz),(10,2,400),(12,2,x+dx),(14,2,z+dz),(0x22,2,x+dx),(0x24,2,z+dz),(0x68,4,1),(0x17c,4,b),(0x194,4,0x41000+slot*0x100),(0x82,1,int(slot==0))]:c.put(a+off,n,v)
 c.r[4]=a
 return c,a,b,dx,dz
def ss(c,a):return sx(c.get(a,2))
# Paired native fixed anchor and doubled facing point, both wrestler slots.
for ring,slot,(x,z) in product(range(3),range(2),[(696,696),(-696,696),(696,-696),(-696,-696),(0,0),(0,696),(696,0)]):
 c,a,b,dx,dz=setup(full,ring,(x,z),slot);d,aa,bb,*_=setup(bp,0,(x,z),slot)
 for q,j,k in [(c,a,b),(d,aa,bb)]:q.r[19]=j;q.r[4]=k
 c.run(0x800B8E04,stop=0x800B8E40);d.run(0x800B8E04,stop=0x800B8E40)
 check(s32(c.r[17])-dx==s32(d.r[17]));check(s32(c.r[18])-dz==s32(d.r[18]))
 check(ss(c,c.r[29]+0x60)-dx==ss(d,d.r[29]+0x60));check(sx(c.r[30]&65535)-dz==sx(d.r[30]&65535))
 check(c.r[4]==b and d.r[4]==bb);check((ss(c,a+6),ss(c,a+8))==(x+dx,z+dz))
# +/-664 gate (enter at earlier native delay-slot instruction, stop at native branch destination).
for ring,slot,tx,tz in product(range(3),range(2),[-760,-665,-664,0,664,665,760],[-760,-665,-664,0,664,665,760]):
 c,a,b,dx,dz=setup(full,ring,(100,100),slot);d,aa,bb,*_=setup(bp,0,(100,100),slot)
 for q,j,ox,oz in [(c,a,dx,dz),(d,aa,0,0)]:
  q.r[19]=j;q.r[17]=(tx+ox)&0xffffffff;q.r[18]=(tz+oz)&0xffffffff;q.r[3]=(tz+oz)&0xffffffff
  q.run(0x800B92C8,stop=(0x800B92EC,0x800B9474))
 check(c.last_pc==d.last_pc)
# Full native bone cache proximity, multiple bone positions, both tables and ring centres.
for ring,slot,margin,region,bonepos in product(range(3),range(2),[64,144,288,320],[1,2],[(0,0),(695,0),(-695,0),(0,695),(0,-695),(472,472),(471,471),(800,800)]):
 c,a,b,dx,dz=setup(full,ring,(200,200),slot);d,aa,bb,*_=setup(bp,0,(200,200),slot)
 for q,j,ox,oz in [(c,a,dx,dz),(d,aa,0,0)]:
  q.put(j+0x68,4,region);q.r[5]=margin
  q.put(0x800D8854,1,0);q.put(0x800D8855,1,1);q.put(0x800D8856,1,255)
  t=0x800A2590+slot*160
  for i,(xx,zz) in enumerate([(0,0),bonepos]):q.put(t+i*8,2,xx+ox);q.put(t+i*8+4,2,zz+oz)
 c0=dict(c.m);check(c.run(0x800BDA64)==d.run(0x800BDA64));check(c.m==c0)
# Approach quadrant gate: test against native code at every side and target direction.
for ring,slot,(x,z),tx,tz in product(range(3),range(2),[(696,0),(-696,0),(0,696),(0,-696),(696,696),(-696,-696),(0,0)],[-800,0,800],[-800,0,800]):
 c,a,b,dx,dz=setup(full,ring,(120,120),slot);d,aa,bb,*_=setup(bp,0,(120,120),slot)
 for q,j,k,ox,oz in [(c,a,b,dx,dz),(d,aa,bb,0,0)]:
  q.put(k+6,2,x+ox);q.put(k+8,2,z+oz);q.put(j+0x22,2,tx+ox);q.put(j+0x24,2,tz+oz)
  q.r[16]=j;q.r[2]=k;q.run(0x800B9A04,stop=0x800B9ACC)
 check(c.r[2]==d.r[2]);check(c.get(a+0x22,2)==(tx+dx)&65535)
# Predicted landing: execute original classification/trajectory-correction branch
# through its native calculation, stopping before animation duration division.
for ring,slot,xy,landing,anim,kind in product(range(3),range(2),[(696,696),(-696,-696)],[(0,0),(760,760),(761,0),(952,952),(953,0),(1000,0),(0,-1000),(1800,0),(-1800,-1800)],[310,433,434,106],[0,12]):
 c,a,b,dx,dz=setup(full,ring,xy,slot);d,aa,bb,*_=setup(bp,0,xy,slot)
 for q,j,ox,oz in [(c,a,dx,dz),(d,aa,0,0)]:
  q.r[16]=j;q.r[2]=0x8008e0c0;q.r[18]=q.r[17]=0;q.r[19]=0
  q.put(0x8008e0c0,2,landing[0]+ox);q.put(0x8008e0c2,2,400);q.put(0x8008e0c4,2,landing[1]+oz)
  q.put(j+0xd0,2,anim);q.put(j+0x104,4,0x40000);q.put(0x40009,1,kind)
  q.run(0x800CC988,stop=(0x800CCCA4,0x800CCC94))
 check(c.last_pc==d.last_pc)
 check(c.get(a+0x16c,4)==d.get(aa+0x16c,4))
 check(tuple(c.r[n] for n in (17,18,19))==tuple(d.r[n] for n in (17,18,19)))
 check((ss(c,0x8008e0c0),ss(c,0x8008e0c4))==(landing[0]+dx,landing[1]+dz))
 check((ss(c,a+6),ss(c,a+8))==(xy[0]+dx,xy[1]+dz))
# No new writes to V9: unchanged real apron exit gate, native state 48 mutation.
for ring,slot,side in product(range(3),range(2),range(4)):
 x,z=[(-840,0),(840,0),(0,-840),(0,840)][side]
 c,a,b,*_=setup(full,ring,(x,z),slot);d,aa,bb,*_=setup(bp,ring,(x,z),slot)
 for q,j in [(c,a),(d,aa)]:
  q.put(j+0x68,4,3);q.put(j+0x60,4,3);q.put(q.get(j+0x194,4)+0x40,4,0x10|(1<<side))
  q.run(0x800BA468)
 check(c.r[2]==d.r[2]==1);check(c.m==d.m)
# State 101/102: native quadrant motion, execute division and all rate writes.
for ring,slot,xy,entry in product(range(3),range(2),[(696,696),(-696,696),(696,-696),(-696,-696),(0,0),(0,696),(696,0)],[0x800CBA28,0x800CBAE0]):
 c,a,b,dx,dz=setup(full,ring,xy,slot);d,aa,bb,*_=setup(bp,0,xy,slot)
 for q,j in [(c,a),(d,aa)]:q.r[16]=j;q.run(entry,stop=0x800CCD74)
 for off in [0x148,0x12c,0x130,0x134,0x138,0x150,0x154,0x128]:check(c.get(a+off,4)==d.get(aa+off,4))
 check((ss(c,a+12),ss(c,a+14))==(xy[0]+dx,xy[1]+dz))
# State 100: native axis choice and paired rate writes, no change to time.
for ring,slot,xy,opp in product(range(3),range(2),[(760,760),(-760,760),(760,-760),(-760,-760),(0,0),(625,625)],[(760,0),(-760,0),(0,760),(0,-760),(759,759),(0,0)]):
 c,a,b,dx,dz=setup(full,ring,xy,slot);d,aa,bb,*_=setup(bp,0,xy,slot)
 for q,j,k,ox,oz in [(c,a,b,dx,dz),(d,aa,bb,0,0)]:
  q.put(k+6,2,opp[0]+ox);q.put(k+8,2,opp[1]+oz);q.put(k+12,2,opp[0]+ox);q.put(k+14,2,opp[1]+oz);q.r[16]=j
  q.run(0x800CBC14,stop=(0x800CCC94,0x800CCD74))
 check(c.last_pc==d.last_pc)
 for j,k in [(a,aa),(b,bb)]:
  for off in (0x148,0x130,0x134,0x128):check(c.get(j+off,4)==d.get(k+off,4))
# Paired native projected landing states: preserve world stack vectors and compare
# native classification path without executing the subsequent animation/rotation.
for ring,slot,xy,landing,region,entry in product(range(3),range(2),[(696,696),(-696,-696)],[(0,0),(952,0),(953,0),(0,-953),(952,952),(-1800,-1800)],[1,2],[0x800CC030,0x800CC164]):
 c,a,b,dx,dz=setup(full,ring,xy,slot);d,aa,bb,*_=setup(bp,0,xy,slot)
 for q,j,k,ox,oz in [(c,a,b,dx,dz),(d,aa,bb,0,0)]:
  q.r[16]=j;q.r[2]=0x8008e0c0;q.put(k+0x68,4,region)
  q.put(0x8008e0c0,2,landing[0]+ox);q.put(0x8008e0c2,2,400);q.put(0x8008e0c4,2,landing[1]+oz)
  q.run(entry,stop=(0x800CC088,0x800CC0A0,0x800CC22C,0x800CC5A4))
 check(c.last_pc==d.last_pc)
 off=0x80 if entry==0x800CC030 else 0x90
 check((ss(c,c.r[29]+off)-dx,ss(c,c.r[29]+off+2)-dz)==landing)
 check((ss(c,0x8008e0c0),ss(c,0x8008e0c4))==(landing[0]+dx,landing[1]+dz))
# Full stream and rollback exact
out=Path('out10')
check(read(out/'GS_100_Complete_WW3_V10.txt')==base|h)
check(read(out/'GS_Rollback_WW3_V10_to_V9.txt')==restore)
check(read(out/'GS_Restore_Stock_WW3_V10.txt')==stock|restore)
print('PASS',N,'isolated assertions')
