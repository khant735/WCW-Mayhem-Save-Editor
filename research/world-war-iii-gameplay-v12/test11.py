from v11 import *
from cpu5 import CPU
from itertools import product
N=0
def check(v,*msg):
 global N
 assert v,msg
 N+=1
centres=[(0,0),(-1904,-1904),(0,-3808)]
full=bp|p
def setup(patch,ring,xy,slot,event,stance,flag,region=1):
 c=CPU(patch);a=0x800f99a8+slot*0x1a0;b=0x800f99a8+(1-slot)*0x1a0;x,z=xy;dx,dz=centres[ring]
 c.put(0x8009c47b,1,event)
 for off,n,v in [(4,2,slot),(6,2,x+dx),(8,2,z+dz),(10,2,400),(12,2,x+dx),(14,2,z+dz),(0x22,2,x+dx),(0x24,2,z+dz),(0x68,4,region),(0x70,4,region),(0x17c,4,b),(0x194,4,0x41000+slot*0x100),(0x82,1,1),(0x79,1,flag),(0x40,2,stance),(0xc2,2,41)]:
  c.put(a+off,n,v)
 c.r[4]=a;c.put(c.get(a+0x194,4)+0x20,2,4)
 return c,a
def actor(c,a):return bytes(c.get(a+i,1) for i in range(0x1a0))
# Native root corner flag classification, all four sides and threshold boundaries.
for ring,slot,stance,event,x,z in product(range(3),range(2),[0,4,5,6],[13,2],[-760,-632,-472,-471,-264,-263,0,263,264,471,472,632,760],[-760,-632,-472,-471,-264,-263,0,263,264,471,472,632,760]):
 c,a=setup(full,ring,(x,z),slot,event,stance,3)
 d,b=setup(bp,0 if ring==1 and event==13 else ring,(x,z),slot,event,stance,3)
 ca=actor(c,a);c.run(0x800BDB94);d.run(0x800BDB94)
 check(c.get(a+0x79,1)==d.get(b+0x79,1),ring,slot,stance,event,x,z)
 check(c.get(a+0xc2,2)==42)
 check(actor(c,a)[:0x79]==ca[:0x79])
 check(actor(c,a)[0x7a:0xc2]==ca[0x7a:0xc2])
 check(actor(c,a)[0xc4:]==ca[0xc4:])
# Entire normal state-selection path. Native BA0D8 -> BA1D8/BA7A18 -> BA5E8
# (stop at actual native state dispatch; no move script or physics simulated).
# Stale corner flag deliberately set 1. Input bit 0x10 plus outward direction.
samples=[(700,0,2),(-700,0,1),(0,700,8),(0,-700,4),(700,180,2),(-700,-180,1),(180,700,8),(-180,-700,4),(700,700,2),(-700,700,1),(700,-700,4),(-700,-700,4)]
def dispatch(patch,ring,xy,slot,event,stance,flag,inp):
 c,a=setup(patch,ring,xy,slot,event,stance,flag)
 c.put(c.get(a+0x194,4)+0x40,4,inp)
 before=actor(c,a)
 c.run(0x800BA52C,stop=0x800BA5E8)
 return c,a,(c.r[5] if c.last_pc==0x800BA5E8 else 0),before
for slot,stance,(x,z,direction) in product(range(2),[4,5],samples):
 c,a,state,before=dispatch(full,1,(x,z),slot,13,stance,1,0x10|direction)
 old,oa,oldstate,_=dispatch(bp,1,(x,z),slot,13,stance,1,0x10|direction)
 ref,ra,refstate,_=dispatch(bp,0,(x,z),slot,13,stance,int(abs(x)>=(472 if stance<5 else 264) and abs(z)>=(472 if stance<5 else 264)),0x10|direction)
 check(state==refstate,slot,stance,x,z,state,refstate)
 check(state== (45 if not x or not z or abs(x)==180 or abs(z)==180 else 43),state)
 check(actor(c,a)[:0x74]==before[:0x74]);check(c.get(a+0x79,1)==1)
 if abs(x)<264 or abs(z)<264:
  # Prior V10 chooses state 43 for these exact sampled rope positions.
  check(oldstate==43,slot,stance,x,z,oldstate)
# ring 1, ring 3, non-WW3 and input timing/flags unchanged
for ring,event,slot,stance,flag,(x,z,direction),inp in product(range(3),[13,2],range(2),[4,5],[0,1],samples,[0,16]):
 if ring==1 and event==13:continue
 c,a,state,_=dispatch(full,ring,(x,z),slot,event,stance,flag,inp|direction)
 d,b,oldstate,_=dispatch(bp,ring,(x,z),slot,event,stance,flag,inp|direction)
 check(state==oldstate,ring,event,slot,x,z,state,oldstate)
 check(actor(c,a)==actor(d,b))
check(read(out/'GS_100_Complete_WW3_V11.txt')==base|h)
check(read(out/'GS_Rollback_WW3_V11_to_V10.txt')==restore)
check(read(out/'GS_Restore_Stock_WW3_V11.txt')==stock|restore)
print('PASS',N,'assertions')
