from v4 import *
from cpu3 import CPU,s32
import itertools
n=0
def check(x,msg=''):
 global n
 assert x,msg
 n+=1
def read(c,a):return sx(c.get(a,2))
def base(scale):
 p=getbase(scale)
 for f,col in [('ww3.csv',f'WW3 V3 {scale}%'),('travel.csv','WW3 travel'),('v2.csv','V2'),('v3.csv','V3')]:
  for row in csv.DictReader(open(f)):
   if 'Scale' in row and int(row['Scale'])!=scale:continue
   a=int(row['Address'],16);v=int(row[col],16);k=a&~3
   p[k]=(p.get(k,word(k))&~(65535<<(8*(a-k))))|(v<<(8*(a-k)))
 return p
for sc in SCALES:
 p,l,g=build4(sc); prior=base(sc); v3p,v3l=v3.build(sc)
 check(all(prior[a]==w for a,w in v3p.items()),'V3 code provenance')
 pp=prior|p; w=1904*sc//100; r=760*sc//100; a=w//2
 cs=[(0,0),(-w,-w),(0,-2*w)]
 def new(x,z,tx=None,tz=None,event=13):
  c=CPU(pp);ac=c.actor(x,z,x if tx is None else tx,z if tz is None else tz)
  c.put(0x8009c47b,1,event);c.r[S]=ac
  return c,ac
 for cx,cz in cs:
  for dx,dz in [(1,1),(1,-1),(-1,1),(-1,-1)]:
   # corner directions and native 16-unit approach
   for mask in range(16):
    c,ac=new(cx+dx*500,cz+dz*500);c.r[A]=mask
    c.run(0x800BA170,stop=0x800BA1A8)
    check(c.r[V]==mask&{(1,1):10,(1,-1):6,(-1,1):9,(-1,-1):5}[dx,dz],'direction')
   m=696*sc//100
   c,ac=new(cx+dx*(m-50),cz+dz*(m-50));c.r[B]=m;c.r[C]=m
   rs=c.run(l['turn']);check(rs==0)
   check((read(c,ac+6),read(c,ac+8))==(cx+dx*(m-34),cz+dz*(m-34)),'corner step')
   c,ac=new(cx+dx*m,cz+dz*m);c.r[B]=m;c.r[C]=m
   check(c.run(l['turn'])==1,'corner arrival');check(read(c,ac+10)==400)
   # same-ring opponent determines corner, opposite quadrant
   c,ac=new(cx+dx*500,cz+dz*500);o=0x20000;c.put(o+6,2,cx-dx*500);c.put(o+8,2,cz-dz*500)
   c.run(l['destination']);m=712*sc//100
   check((read(c,ac+0x22),read(c,ac+0x24))==(cx-dx*m,cz-dz*m),'same-ring target')
   # opponent in different ring -> own quadrant
   c,ac=new(cx+dx*500,cz+dz*500);ox,oz=cs[(cs.index((cx,cz))+1)%3];c.put(o+6,2,ox);c.put(o+8,2,oz)
   c.run(l['destination']);check((read(c,ac+0x22),read(c,ac+0x24))==(cx+dx*m,cz+dz*m),'cross-ring target')
   for hook,mag,end in [(0x800BB54C,760,0x800BB57C),(0x800BB5A8,600,0x800BB5D8)]:
    c,ac=new(cx+dx*500,cz+dz*500);c.r[V]=1;c.r[N]=dx*500&0xffffffff
    c.run(hook,stop=end)
    m=mag if (cx,cz)==(0,0) else mag*sc//100
    check((read(c,ac+0x1e),read(c,ac+0x20))==(cx+dx*m,cz+dz*m),'saved root')
    check(c.get(ac+0x93,1)==1)
   # facing, no coordinate mutation
   c,ac=new(cx+dx*500,cz+dz*500);c.r[B]=8;c.r[C]=8;c.r[D]=128
   c.run(l['face'],{0x800B6E58:lambda cpu:check((s32(cpu.r[B]),s32(cpu.r[C]),cpu.r[A],cpu.r[D])==(cx+8,cz+8,ac,128),'face args')})
   check(read(c,ac+6)==cx+dx*500 and read(c,ac+8)==cz+dz*500)
  for dx,dz in [(a,0),(-a,0),(0,a),(0,-a),(a+1,0),(-a-1,0),(0,a+1),(0,-a-1),(0,0)]:
   c,ac=new(cx,cz);c.r[X]=(cx+dx)&0xffffffff;c.r[Q]=(cz+dz)&0xffffffff;c.r[Y]=123
   c.run(0x800CC434,stop=(0x800CC488,0x800CC464))
   inside=abs(dx)<=a and abs(dz)<=a
   check(c.last_pc==(0x800CC488 if inside else 0x800CC464),'landing')
   check((s32(c.r[X]),s32(c.r[Q]))==(cx+dx,cz+dz))
   if inside:check(c.r[Y]==0)
  for dx,dz in [(1,0),(-1,0),(0,1),(0,-1)]:
   # rebound gate runs original native B7A70 and B7570; native animation dispatcher stub
   c,ac=new(cx+dx*r,cz+dz*r,cx+dx*(r+400),cz+dz*(r+400));c.put(ac+0x60,4,6)
   c.run(l['rope'],{0x800B8A14:lambda cpu:check(cpu.r[B]==73,'rebound state')})
   check(0x800B8A14 in c.calls,'rebound invoked')
   check(read(c,ac+6)==cx+dx*r and read(c,ac+8)==cz+dz*r)
   check(read(c,ac+0x22)==cx-dx*1600 and read(c,ac+0x24)==cz-dz*1600,'rebound target')
   check(read(c,ac+10)==400)
   c,ac=new(cx+dx*r,cz+dz*r,cx-dx*1600,cz-dz*1600);c.r[B]=-64&0xffffffff
   c.run(l['nudge']);check((read(c,ac+6),read(c,ac+8))==(cx+dx*(r+64),cz+dz*(r+64)),'nudge')
 # camera original branch and preserved delay slot, then native two-target midpoint
 for evt,region in itertools.product([13,2],[1,2,3]):
  c,ac=new(0,0,event=evt);c.r[V]=2;c.r[N]=region;c.r[A]=0;c.r[S]=1
  c.r[20]=0x40000;c.r[21]=0x40004
  def renderpos(cpu):
   vals=[(0,400,0),(-w,0,-w)][cpu.r[A]]
   for reg,val in zip([B,C,D],vals):cpu.put(cpu.r[reg],4,val<<9)
  c.run(0x800178F0,{0x80016DCC:renderpos},stop=(0x80017C24,0x80017B44))
  keep=evt==13 or region!=2
  check(c.last_pc==(0x80017C24 if keep else 0x80017B44),'camera branch')
  if keep:
   check(c.calls==[0x80016DCC,0x80016DCC]);check(s32(c.get(0x40000,4))==-w*256);check(c.get(0x40004,4)==200*512);check(s32(c.r[V])==-w*256)
  else:check(c.r[B]==c.r[SP]+32)
 for off in [(0,0),(w,w),(0,2*w)]:
  c,ac=new(0,0);c.put(c.r[SP]+0x18,4,off[0]);c.put(c.r[SP]+0x1c,4,off[1]);c.run(l['pairgate'],{0x800B881C:lambda cpu: setattr(cpu,'pair',True)})
  check(bool(getattr(c,'pair',False))==(off==(0,0)))
 # non-WW3 world coordinates must not translate, even when far from origin
 c,ac=new(-w,-w,event=2);c.put(0x20000+6,2,400);c.put(0x20000+8,2,-400);c.run(l['destination'])
 check((read(c,ac+0x22),read(c,ac+0x24))==(712*sc//100,-712*sc//100))
 print(sc,'cumulative checks',n)
print('PASS',n)
