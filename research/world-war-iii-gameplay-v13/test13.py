from v13 import *
from cpu5 import CPU,s32
from itertools import product
N=0
def check(v,*m):
 global N
 assert v,m
 N+=1
centres=[(0,0),(-1904,-1904),(0,-3808)]
full=words(base|add)
def setup(patch,ring,xy,otherxy=(0,0),region=1,otherregion=1,event=13,slot=0,stance=4,flag=1):
 c=CPU(patch);a=0x800f99a8+slot*0x1a0;b=0x800f99a8+(1-slot)*0x1a0
 c.put(0x8009c47b,1,event);dx,dz=centres[ring]
 for ptr,(x,z),reg,idx,other in [(a,xy,region,slot,b),(b,otherxy,otherregion,1-slot,a)]:
  for off,n,v in [(4,2,idx),(6,2,x+dx),(8,2,z+dz),(10,2,400),(12,2,x+dx),(14,2,z+dz),(0x22,2,x+dx),(0x24,2,z+dz),(0x68,4,reg),(0x70,4,reg),(0x17c,4,other),(0x194,4,0x41000+idx*0x100),(0x82,1,1),(0x79,1,flag),(0x40,2,stance),(0xc2,2,41)]:
   c.put(ptr+off,n,v)
 c.r[4]=a;c.put(c.get(a+0x194,4)+0x20,2,4);return c,a,b
def actor(c,a):return bytes(c.get(a+i,1) for i in range(0x1a0))
for ring,slot,stance,event,x,z in product(range(3),range(2),[0,4,5,6],[13,2],[-760,-472,-471,-264,-263,0,263,264,471,472,760],[-760,-472,-471,-264,-263,0,263,264,471,472,760]):
 c,a,_=setup(full,ring,(x,z),slot=slot,stance=stance,event=event,region=1)
 d,b,_=setup(bp,0 if event==13 else ring,(x,z),slot=slot,stance=stance,event=event,region=1)
 c.run(0x800BDB94);d.run(0x800BDB94)
 check(c.get(a+0x79,1)==d.get(b+0x79,1),ring,slot,stance,x,z)
 check(c.get(a+0xc2,2)==d.get(b+0xc2,2))
# dispatch from all ordinary rope midpoints and genuine corners.
samples=[(700,0,2),(-700,0,1),(0,700,8),(0,-700,4),(700,180,2),(-700,-180,1),(180,700,8),(-180,-700,4),(700,700,2),(-700,700,1),(700,-700,4),(-700,-700,4)]
def dispatch(patch,ring,xy,slot,stance,flag,inp):
 c,a,_=setup(patch,ring,xy,slot=slot,stance=stance,flag=flag)
 c.put(c.get(a+0x194,4)+0x40,4,inp)
 c.run(0x800BA52C,stop=0x800BA5E8)
 return c.r[5] if c.last_pc==0x800BA5E8 else 0
for ring,slot,stance,(x,z,direction) in product(range(3),range(2),[4,5],samples):
 # ring 1 stock gate requires a true producer flag, extra rings explicitly suppress a stale bit.
 ref=dispatch(bp,0,(x,z),slot,stance,int(abs(x)>=(472 if stance<5 else 264) and abs(z)>=(472 if stance<5 else 264)),16|direction)
 val=dispatch(full,ring,(x,z),slot,stance,1 if ring else int(abs(x)>=(472 if stance<5 else 264) and abs(z)>=(472 if stance<5 else 264)),16|direction)
 check(val==ref,ring,slot,stance,x,z,val,ref)
# Native target approach with target on apron, preserve signed tangential coordinate and both actors.
for ring,slot,region,xy in product(range(3),range(2),[1,2,3],[(800,0),(-800,0),(0,800),(0,-800),(800,300),(-800,-300),(300,800),(-300,-800),(700,700),(-700,-700)]):
 c,a,b=setup(full,ring,(0,0),xy,region=region,otherregion=3,slot=slot)
 d,aa,bb=setup({},0,(0,0),xy,region=region,otherregion=3,slot=slot,event=2)
 before=actor(c,a);ob=actor(c,b)
 c.run(0x800B866C);d.run(0x800B866C)
 dx,dz=centres[ring]
 check(sx(c.get(a+0x22,2))==sx(d.get(aa+0x22,2))+dx,ring,slot,xy)
 check(sx(c.get(a+0x24,2))==sx(d.get(aa+0x24,2))+dz,ring,slot,xy)
 check(actor(c,a)[:0x22]==before[:0x22] and actor(c,a)[0x26:]==before[0x26:])
 check(actor(c,b)==ob)
# Native floor approach to canvas at corner, translated equivalence.
for ring,slot,x,z in product(range(3),range(2),[-1400,-1144,-761,-760,0,760,761,1144,1400],[-1400,-1144,-761,-760,0,760,761,1144,1400]):
 c,a,b=setup(full,ring,(x,z),(0,0),region=2,otherregion=1,slot=slot)
 d,aa,bb=setup({},0,(x,z),(0,0),region=2,otherregion=1,slot=slot,event=2)
 c.run(0x800B866C);d.run(0x800B866C);dx,dz=centres[ring]
 check(sx(c.get(a+0x22,2))==sx(d.get(aa+0x22,2))+dx,ring,x,z)
 check(sx(c.get(a+0x24,2))==sx(d.get(aa+0x24,2))+dz,ring,x,z)
# Floor route actual patched instructions, data bytes loaded as code writes.
def routing(src,dst,region=2,state=4,event=13,human=0):
 c,a,b=setup(full,0,src,dst,region=region,otherregion=2,event=event)
 c.put(a+0x22,2,dst[0]);c.put(a+0x24,2,dst[1]);c.put(a+0x60,4,state);c.put(a+0x82,1,human)
 for i,v in enumerate(data):c.put(dataaddr+i,1,v)
 before=actor(c,a)
 c.run(route,stubs={0x800D2948:lambda c:None})
 result=(sx(c.get(a+0x22,2)),sx(c.get(a+0x24,2)))
 check(actor(c,a)[:0x22]==before[:0x22] and actor(c,a)[0x26:]==before[0x26:])
 return result,c.calls
for s,d in product(range(20),repeat=2):
 got,calls=routing(coords[s],coords[d]);delta=nextstep(s,d)
 check(got==(coords[s+delta] if delta else coords[d]),s,d,got)
 check(not calls)
 # Each hop is adjacent, avoids blocked cells; repeated next hops reaches target or its neighboring approach.
 if s not in blocked:
  cur=s;visited=set()
  while True:
   check(cur not in visited,s,d,cur)
   visited.add(cur);delta=nextstep(cur,d)
   if not delta:check(cur==d or d in adjacent(cur),s,d,cur);break
   nxt=cur+delta;check(nxt in adjacent(cur) and nxt not in blocked,s,d,cur,nxt);cur=nxt
for region,state,event,human in [(1,4,13,0),(2,3,13,0),(2,4,2,0),(2,4,13,1)]:
 got,calls=routing(coords[0],coords[19],region,state,event,human);check(got==coords[19] and calls==[0x800D2948])
for src,dst in [((0,2000),(0,0)),((0,0),(0,2000)),((-4000,0),(0,0))]:
 got,calls=routing(src,dst);check(got==dst and calls==[0x800D2948])
check(read(out/'GS_100_Complete_WW3_V13.txt')==base|add)
check(read(out/'GS_Restore_Stock_WW3_V13.txt')==stock|{x:v for x,v in rollback.items() if x not in stock})
check(read(out/'GS_Rollback_WW3_V13_to_V12.txt')==rollback)
check(read(out/'GS_100_Complete_WW3_V13_Corner_Only.txt')==base|over)
check(read(out/'GS_100_Complete_WW3_V13_Diagnostic.txt')==base|add|read('GS_100_WW3_V12_AI_Diagnostic.txt'))
# Reproduce V12 false climb on both user-reported sides and confirm corrected native dispatch.
for x,z,di in [(700,0,2),(-700,0,1),(0,700,8),(0,-700,4)]:
 for slot in range(2):
  check(dispatch(bp,2,(x,z),slot,4,1,16|di)==43)
  check(dispatch(full,2,(x,z),slot,4,1,16|di)==45)
print('PASS',N,'assertions')
