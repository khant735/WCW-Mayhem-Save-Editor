from v9 import *
from itertools import product
N=0
def check(v):
 global N
 assert v
 N+=1
def setup(patch,ring,local,actor=0,event=13,region=3):
 c=CPU(patch);a=0x800f99a8+actor*0x1a0;c.r[4]=a
 x,z=local;dx,dz=[(0,0),(-1904,-1904),(0,-3808)][ring]
 c.put(0x8009c47b,1,event)
 for off,n,v in [(6,2,x+dx),(8,2,z+dz),(10,2,400),(12,2,x+dx),(14,2,z+dz),(0x1e,2,x+dx),(0x20,2,z+dz),(0x22,2,x+dx),(0x24,2,z+dz),(0x68,4,region),(0x60,4,3),(0x82,1,int(actor==0)),(0x194,4,0x40000+actor*0x100),(0x17c,4,0x800f99a8+(1-actor)*0x1a0),(0x10c,2,x+dx-32),(0x10e,2,x+dx+32),(0x110,2,z+dz-32),(0x112,2,z+dz+32)]:
  c.put(a+off,n,v)
 return c,a,dx,dz
full=bp|p
# Gate: real native input read and state change, no stubs. Human / CPU actor address,
# direct input path at 800B6B80 (CPU AI input generation upstream not executed).
for ring,actor,sideidx,mag,isout,action,region in product(range(3),range(2),range(4),[759,760,840,952],[False,True],[False,True],[1,3]):
 x,z=[(-mag,0),(mag,0),(0,-mag),(0,mag)][sideidx]
 inp=(1<<(sideidx if isout else sideidx^1))|(0x10 if action else 0)
 c,a,dx,dz=setup(full,ring,(x,z),actor,region=region)
 c.put(c.get(a+0x194,4)+0x40,4,inp)
 expected=int(mag>=760 and isout and action and region==3)
 got=c.run(0x800BA468)
 check(got==expected)
 check(c.get(a+0x60,4)==(48 if expected else 3))
 check(c.get(a+0xbe,2)==(0x1000 if expected else 0))
 check((sx(c.get(a+6,2)),sx(c.get(a+8,2)))==(x+dx,z+dz))
 check(c.get(a+10,2)==400)
 if ring==0:
  d,b,*_=setup(bp,ring,(x,z),actor,region=region);d.put(d.get(b+0x194,4)+0x40,4,inp)
  check(d.run(0x800BA468)==got and c.m==d.m)
# Native CPU indirect input path, rotate target with fixed sin/cos samples;
# real B69C8 and B6B40 executed, not AI decision generator.
for ring,actor,loc,flags in product(range(3),range(2),[(840,0),(-840,0),(0,840),(0,-840)],[0x11,0x12,0x14,0x18]):
 c,a,dx,dz=setup(full,ring,loc,actor);d,b,*_=setup(bp,0,loc,actor)
 for q,j in [(c,a),(d,b)]:
  q.put(j+0x83,1,1);q.put(j+0x82,1,1)
  q.put(q.get(j+0x194,4)+0x40,4,flags)
  q.put(0x800883c8,4,0x41000);q.put(0x41064,2,0)
 def cos(q):q.r[2]=1024
 def sin(q):q.r[2]=0
 st={0x8001C9C8:cos,0x8001C99C:sin}
 check(c.run(0x800B6B40,st)==d.run(0x800B6B40,st))
 check((sx(c.get(a+0x22,2))-dx,sx(c.get(a+0x24,2))-dz)==loc)
# Native corner read-only helpers + nudge: compare exact root-relative results
for ring,actor,loc,angle in product(range(3),range(2),[(700,690),(-700,690),(700,-690),(-700,-690),(755,10),(-10,-755)],[0,1024,2048,3072]):
 for stub,native,arg in [(side,0x800B72D8,0),(distance,0x800B73CC,0),(nudge,0x800B7D28,8)]:
  c,a,dx,dz=setup(full,ring,loc,actor);d,b,*_=setup(bp,0,loc,actor)
  for t,j in [(c,a),(d,b)]:
   t.put(j+0x44,2,angle);t.put(j+0x46,2,angle);t.r[5]=arg
  got=c.run(stub);exp=d.run(native)
  # nudge v0 is local return (native caller discards it); compare local root as well
  check(got==exp)
  check((sx(c.get(a+6,2))-dx,sx(c.get(a+8,2))-dz)==(sx(d.get(b+6,2)),sx(d.get(b+8,2))))
  check(c.get(a+10,2)==d.get(b+10,2)==400)
# Real angle routine caller verified; capture arguments instead of trigonometry engine.
for ring,actor,loc in product(range(3),range(2),[(700,690),(-700,690),(700,-690),(-700,-690)]):
 for entry,native in [(face_nudge,0x800B71B8),(outward,0x800B70DC),(0x800B722C,0x800B722C)]:
  c,a,dx,dz=setup(full,ring,loc,actor);d,b,*_=setup(bp,0,loc,actor);seen=[]
  def ang(q):
   r=q.r;seen.append((s32(r[5])-sx(q.get(r[4]+6,2)),s32(r[6])-sx(q.get(r[4]+8,2)),r[7]));r[2]=0
  c.r[5]=d.r[5]=128;c.run(entry,{0x800B6E58:ang});d.run(native,{0x800B6E58:ang})
  check(len(seen)==2 and seen[0]==seen[1])
# Dive direction target: actual native B69C8, stub only trig functions.
for ring,actor,loc,flags in product(range(3),range(2),[(700,690),(-700,-690)],[1,2,4,8,5,10]):
 c,a,dx,dz=setup(full,ring,loc,actor);d,b,*_=setup(bp,0,loc,actor)
 for q,j in [(c,a),(d,b)]:
  q.put(q.get(j+0x194,4)+0x40,4,flags)
  q.put(0x800883c8,4,0x41000);q.put(0x41064,2,0)
 c.run(dive_input,st);d.run(0x800B69C8,st)
 check((sx(c.get(a+0x22,2))-dx,sx(c.get(a+0x24,2))-dz)==(sx(d.get(b+0x22,2)),sx(d.get(b+0x24,2))))
 check((sx(c.get(a+6,2))-dx,sx(c.get(a+8,2))-dz)==loc)
# Non-WW3 selector bypass even at coordinates of ring 3.
for event in (0,1,14):
 c,a,*_=setup(full,2,(0,840),event=event);d,b,*_=setup(bp,2,(0,840),event=event)
 for q,j in [(c,a),(d,b)]:q.put(q.get(j+0x194,4)+0x40,4,0x18)
 check(c.run(0x800BA468)==d.run(0x800BA468))
 check(c.get(a+0x60,4)==d.get(b+0x60,4))
# CPU fallback target (world opponent must not shift); no actual AI logic.
for ring,actor,loc,mode in product(range(3),range(2),[(700,690),(-700,-690)],['none','inactive','active']):
 c,a,dx,dz=setup(full,ring,loc,actor);opp=c.get(a+0x17c,4)
 if mode=='none':c.put(a+0x17c,4,0)
 elif mode=='inactive':c.put(opp+0xa8,1,1)
 c.r[5],c.r[6]=(123,456) if mode=='active' else (8,8)
 seen=[]
 def ang(q):seen.append((s32(q.r[5]),s32(q.r[6])));q.r[2]=1
 c.run(cpu_face,{0x800B6E58:ang})
 check(seen==[(123,456) if mode=='active' else (8+dx,8+dz)])
# Optional clamp: load actual table and compare native local root results at apron sides.
for ring,actor,loc in product(range(3),range(2),[(940,0),(-940,0),(0,940),(0,-940),(735,15),(-735,-15)]):
 c,a,dx,dz=setup(full,ring,loc,actor);d,b,*_=setup(bp,0,loc,actor)
 for t in (c,d):
  for z in range(0x800D7878,0x800D7884,2):t.put(z,2,int.from_bytes(O[z-OBASE:z-OBASE+2],'little'))
 c.run(landing);d.run(0x800CFAB8)
 check((sx(c.get(a+6,2))-dx,sx(c.get(a+8,2))-dz)==(sx(d.get(b+6,2)),sx(d.get(b+8,2))))
# Native V8 baseline code / guards exact, rollback maps verify.
out=Path('out9')
check(read(out/'GS_100_Complete_WW3_V9.txt')==base|core)
check(read(out/'GS_Rollback_WW3_V9_to_V8.txt')==rest)
check(read(out/'GS_Restore_Stock_WW3_V9.txt')==stock|rest)
check((base|core|opt|rest)==base|rest)
print('PASS',N,'assertions; isolated MIPS; no gameplay')
