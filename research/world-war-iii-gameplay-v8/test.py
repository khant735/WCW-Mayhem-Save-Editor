from generate import *
from cpu5 import CPU,s32
p=words(old)|HUD|CAM
checks=0
def setup(x,z,x2,z2,mode=192,preset=2,event=13,count=2,fe=0,active=True):
 c=CPU(p);c.r[22]=0x80099E0C
 for a,n,v in [(0x8009c47b,1,event),(0x8009c478,1,count),(0x8009c460,1,fe),(0x80099df0,2,mode),(0x80099df2,1,preset),(0x8009c3d0,4,0x20000),(0x8009c3d4,4,0x21000)]:c.put(a,n,v)
 for j,(xx,zz) in enumerate([(x,z),(x2,z2)]):
  a=ACTOR+j*416;c.put(a+6,2,xx);c.put(a+8,2,zz);c.put(a+0xa7,1,0 if active else 1)
  # Poison erroneous V6/V7 addresses deliberately.
  c.put(a+0x10000+6,2,17000);c.put(a+0x10000+8,2,18000);c.put(a+0x10000+0xa7,1,255)
  r=0x20000+j*0x1000
  for off,val in [(0,xx),(2,400),(4,zz),(0x74,12),(0x76,124),(0x78,-24)]:c.put(r+off,2,val)
 return c
centres=[(0,0),(-1904,-1904),(0,-3808)]
for a,(x,z) in enumerate(centres):
 for b,(x2,z2) in enumerate(centres):
  for preset in range(76):
   for mode in [0,192,449,2,3]:
    c=setup(x,z,x2,z2,mode=mode,preset=preset)
    expected=0 if preset not in (2,42) or mode&3 else 2 if a!=b else int(a!=0)
    # actual existing ring selector executed.
    c.r[4:8]=[11,22,33,44]
    assert c.run(0x8006CD3C)==expected,(a,b,preset,mode)
    assert c.r[4:8]==[11,22,33,44]
    checks+=2
for kw in [dict(event=12),dict(count=1),dict(fe=1),dict(active=False)]:
 c=setup(0,-3808,0,-3808,**kw);assert c.run(0x8006CD3C)==0;checks+=1
c=setup(0,-3808,0,-3808);c.r[22]=0;assert c.run(0x8006CD3C)==0;checks+=1
for ptr in [0x8009C3D0,0x8009C3D4]:
 c=setup(0,-3808,0,-3808);c.put(ptr,4,0);assert c.run(0x8006CD3C)==0;checks+=1
# Decoder wrapper uses native destination + flags: stub decompression to supply representative fixed/dynamic channels.
for a,(x,z) in enumerate(centres):
 for b,(x2,z2) in enumerate(centres):
  for mode in [192,449]:
   for preset in [2,42,7,56,73]:
    for flags in [0,0x301]:
     c=setup(x,z,x2,z2,mode=mode,preset=preset);c.r[4:6]=[preset,0x10000]
     def decode(c):
      c.put(0x10000,4,0x123456);c.put(0x10030,4,0xfff00000);c.put(0x10004,4,flags);c.put(0x10034,4,flags)
     c.run(0x80079D40,{0x80016B8C:decode})
     expected=0x201 if preset in (2,42) and mode&3==0 and (a or b) and not flags else flags
     assert c.get(0x10004,4)==c.get(0x10034,4)==expected
     assert c.get(0x10000,4)==0x123456 and c.get(0x10030,4)==0xfff00000
     checks+=2
# Native focus getter runs for split ring; unchanged native source dispatch for same ring and cinematic.
for a,(x,z) in enumerate(centres):
 for b,(x2,z2) in enumerate(centres):
  for mode in [192,449]:
   for source in [2,7]:
    c=setup(x,z,x2,z2,mode=mode);c.r[4:8]=[source,0x10000,0x10004,0x10008]
    def stock(c):c.r[2]=0x1234
    ret=c.run(0x80079D94,{0x80017148:stock})
    if mode==192 and source==2 and a!=b:
     assert ret==0x40000 and [s32(c.get(0x10000+4*k,4)) for k in range(3)]==[(x+12)*512,524*512,(z-24)*512]
    else:assert ret==0x1234
    checks+=1
# V7 row4 and new row5: inspect arguments to renderer, execute native focus getter itself.
for a,(x,z) in enumerate(centres):
 for b,(x2,z2) in enumerate(centres):
  c=setup(x,z,x2,z2);c.r[17]=54;c.put(c.r[29]+0x70,4,c.end);seen=[]
  def draw(c):
   seen.append(tuple(s32(v) for v in [c.r[6],c.r[7],c.get(c.r[29]+0x10,4),c.get(c.r[29]+0x14,4)]))
  c.run(0x8005C084,{DRAW:draw})
  assert seen==[(x,z,x2,z2),(x+12,z-24,x2+12,z2-24)],seen
  checks+=1
# all retail originals match published baseline, as well as camera restore.
for f,col in [('complete.csv','Retail'),('v6.csv','Retail'),('v7.csv','Retail')]:
 for addr,v in auditmap(f,col).items():
  assert (word(addr&~3)>>(8*(addr&2))&65535)==v
  checks+=1
print(checks,'offline checks passed')
