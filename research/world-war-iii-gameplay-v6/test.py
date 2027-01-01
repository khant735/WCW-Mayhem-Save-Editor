from v6 import *
from cpu5 import CPU,s32
import itertools,re
n=0
def ck(x,m):
 global n
 assert x,m
 n+=1
def baseline(scale):
 p=getbase(scale)
 for f,col in [('ww3.csv',f'WW3 V3 {scale}%'),('travel.csv','WW3 travel'),('v2.csv','V2'),('v3.csv','V3'),('v4.csv','V4'),('v5.csv','V5')]:
  for row in csv.DictReader(open(f)):
   if 'Scale' in row and int(row['Scale'])!=scale:continue
   if f=='v5.csv' and row.get('Group')=='Camera':continue
   a=int(row['Address'],16);v=int(row[col],16);k=a&~3
   p[k]=(p.get(k,word(k))&~(65535<<(8*(a-k))))|(v<<(8*(a-k)))
 return p
p,l=build6()
def new(prior,scale,which,i,j,event=13,count=2,main=True,active=True):
 c=CPU(prior);w=1904*scale//100
 centers=[(0,0),(-w,-w),(0,-2*w)]
 c.put(0x8009c47b,1,event);c.put(0x8009c478,1,count);c.put(0x80099df2,1,which);c.r[22]=0x80099e0c if main else 0x80099e9c
 for k,ii in enumerate((i,j)):
  x,z=centers[ii];x+=120 if k==0 else -120;z+=90 if k==0 else -90
  act=0x801099a8+k*0x1a0;obj=0x50000+k*0x100
  for off,val in [(6,x),(8,z),(10,400),(12,x),(14,z),(0x22,x),(0x24,z)]:c.put(act+off,2,val)
  c.put(act+0x60,4,64);c.put(act+0x68,4,1)
  c.put(0x8009c3d0+4*k,4,obj if active else 0)
  c.put(0x80099fac+k,1,k)
  for off,val in [(0,x),(2,400),(4,z),(0x74,0),(0x76,20),(0x78,0)]:c.put(obj+off,2,val)
 for lo,hi in [(0x800885c0,0x80089500),(0x80010180,0x800101c0),(0x80086d00,0x80087000)]:
  for a in range(lo,hi):c.m[a]=E[a-BASE]
 return c
def record(c,which,native):
 buf=0x40000;c.r[A]=which;c.r[B]=buf;c.run(native)
 return bytes(c.get(buf+i,1) for i in range(156))
def focus(c,mode,native):
 c.r[A]=mode
 for r,a in [(B,0x41000),(C,0x41004),(D,0x41008)]:c.r[r]=a
 ret=c.run(native)
 return tuple(s32(c.get(a,4)) for a in (0x41000,0x41004,0x41008)),ret
for scale in (100,125,150,200):
 prior=baseline(scale);pp=prior|p
 w=1904*scale//100
 for which in range(76):
  for i,j in itertools.product(range(3),repeat=2):
   for event,count,main,active in [(13,2,True,True),(12,2,True,True),(13,3,True,True),(13,2,False,True),(13,2,True,False)]:
    c=new(pp,scale,which,i,j,event,count,main,active);b=new(prior,scale,which,i,j,event,count,main,active)
    exp=bytearray(record(b,which,0x80016B8C))
    eligible=event==13 and count==2 and main and active and which in PRESETS and (i or j)
    if eligible:
     ck(struct.unpack_from('<I',exp,4)[0]==struct.unpack_from('<I',exp,52)[0]==0,'stock fixed channels')
     for off in (4,52):struct.pack_into('<I',exp,off,0x201)
    ck(record(c,which,l['decode'])==exp,(scale,which,i,j,event,count,main,active))
    if which in PRESETS:
     c=new(pp,scale,which,i,j,event,count,main,active)
     c.r[A]=0x55;c.r[B]=0x66;c.r[C]=0x77;c.r[D]=0x88
     ck(c.run(l['eligibility'])==((2 if i!=j else 1) if eligible else 0),'scope')
     ck(c.r[A:D+1]==[0x55,0x66,0x77,0x88],'arg preservation')
 for which in PRESETS:
  for i,j in itertools.product(range(3),repeat=2):
   for main in (True,False):
    a=new(pp,scale,which,i,j,main=main);b=new(prior,scale,which,i,j,main=main)
    if main and i!=j:
     coord,span=focus(a,2,l['focus'])
     x,z=[(0,0),(-w,-w),(0,-2*w)][i]
     ck(coord==((x+120)*512,420*512,(z+90)*512),'human focus');ck(span==0x40000,'single span')
    else:
     ck(focus(a,2,l['focus'])==focus(b,2,0x80017148),'native two-target equivalence')
    # native per-axis getter after V6 call hook; checks exact returned coordinate.
    a=new(pp,scale,which,i,j,main=main)
    a.r[A]=2;a.r[B]=2
    if main and i!=j:ck(s32(a.run(0x80017E38))==([(0,0),(-w,-w),(0,-2*w)][i][1]+90)*512,'native Z channel')
    else:
     b=new(prior,scale,which,i,j,main=main);b.r[A]=2;b.r[B]=2;ck(a.run(0x80017E38)==b.run(0x80017E38),'native getter equivalence')
print(n,'isolated assertions passed')
