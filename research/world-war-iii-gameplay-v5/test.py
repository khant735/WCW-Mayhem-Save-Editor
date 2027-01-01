from v5 import *
from cpu5 import CPU,s32
import itertools
n=0
def ck(x,msg):
 global n
 assert x,msg
 n+=1
def baseline(scale):
 p=getbase(scale)
 for f,col in [('ww3.csv',f'WW3 V3 {scale}%'),('travel.csv','WW3 travel'),('v2.csv','V2'),('v3.csv','V3'),('v4.csv','V4')]:
  for row in csv.DictReader(open(f)):
   if 'Scale' in row and int(row['Scale'])!=scale:continue
   a=int(row['Address'],16);v=int(row[col],16);k=a&~3
   p[k]=(p.get(k,word(k))&~(65535<<(8*(a-k))))|(v<<(8*(a-k)))
 return p
def read(c,a):return sx(c.get(a,2))
def blob(c,a,b,data,base):
 for loc in range(a,b):c.m[loc]=data[loc-base]
def cam(c,which,buf):
 c.r[A]=which;c.r[B]=buf
 blob(c,0x800885C0,0x80089500,E,BASE)
def new(p,x,z,event=13):
 c=CPU(p);a=c.actor(x,z,x,z);c.put(0x8009c47b,1,event)
 return c,a
def output(c,buf):return bytes(c.get(buf+k,1) for k in range(156))
def setattr_dummy(q,angle,first):q.r[V]=((([1024,0,-1024,0] if first else [0,1024,0,-1024])[angle//1024])&0xffffffff)
for scale in SCALES:
 p,l,g=build5(scale);prior=baseline(scale);pp=prior|p;w=1904*scale//100;cs=[(0,0),(-w,-w),(0,-2*w)]
 for a,v in build4(scale)[0].items():ck(prior[a]==v,'V4 provenance')
 for which in range(76):
  b=CPU(prior);buf=0x40000;cam(b,which,buf);b.run(0x80016B8C);stock=output(b,buf)
  eligible=which in (2,3,14,15,36)
  if eligible:ck(struct.unpack_from('<I',stock,4)[0]==0 and struct.unpack_from('<I',stock,52)[0]==0,'static flags')
  for idx1,idx2,event,count in ([(i,j,13,2) for i,j in itertools.product(range(3),repeat=2)]+[(2,2,12,2),(2,2,13,3)]):
   c=CPU(pp);cam(c,which,buf);c.put(0x8009c47b,1,event);c.put(0x8009c478,1,count)
   for adr,idx in [(0x801099A8,idx1),(0x80109B48,idx2)]:
    c.put(adr+6,2,cs[idx][0]);c.put(adr+8,2,cs[idx][1])
   c.run(l['camera'])
   exp=bytearray(stock)
   if eligible and idx1==idx2 and event==13 and count==2:
    for off,val in [(0,cs[idx1][0]),(48,cs[idx1][1])]:struct.pack_into('<i',exp,off,struct.unpack_from('<i',stock,off)[0]+val*512)
   ck(output(c,buf)==exp,(scale,which,idx1,idx2,event,count))
   if eligible and idx1==idx2==2:
    c.r[RA]=c.end;c.r[A]=which;c.r[B]=buf;c.run(l['camera']);ck(output(c,buf)==exp,'no cumulative drift')
 for cx,cz in cs:
  for dx,dz in [(300,400),(-300,400),(300,-400),(-300,-400),(500,100),(-500,100)]:
   for heading in (0,1024,2048,3072,4095):
    for name,native in [('side',0x800B72D8),('distance',0x800B73CC)]:
     b,ba=new(prior,dx,dz);c,a=new(pp,cx+dx,cz+dz)
     for obj,actor in [(b,ba),(c,a)]:
      obj.put(actor+0x44,2,heading);obj.put(actor+0x46,2,heading)
     ck(c.run(l[name])==b.run(native),(name,cx,cz,dx,dz,heading))
     ck((read(c,a+6),read(c,a+8))==(cx+dx,cz+dz),'root preserved')
   for mask in (0,1,2,4,8,5,10):
    for angle in (0,1024,2048,3072):
     b,ba=new(prior,dx,dz);c,a=new(pp,cx+dx,cz+dz)
     for obj,actor in [(b,ba),(c,a)]:
      obj.put(actor+0x194,4,0x50000);obj.put(0x50040,4,mask)
      obj.put(0x800883c8,4,0x60000);obj.put(0x60064,2,angle)
     trig={0x8001C9C8:lambda q:setattr_dummy(q,angle,True),0x8001C99C:lambda q:setattr_dummy(q,angle,False)}
     b.run(0x800B69C8,trig);c.run(l['input'],trig)
     ck((read(c,a+0x22),read(c,a+0x24))==(cx+read(b,ba+0x22),cz+read(b,ba+0x24)),('input',mask,angle))
     ck((read(c,a+6),read(c,a+8))==(cx+dx,cz+dz),'input root preserved')
   for valid in (0,1,2):
    c,a=new(pp,cx+dx,cz+dz);c.r[B]=8 if valid!=1 else 123;c.r[C]=8 if valid!=1 else 456
    c.put(a+0x17c,4,0 if valid==0 else 0x20000);c.put(0x200a8,1,int(valid==2))
    def face(q):
     ck((s32(q.r[B]),s32(q.r[C]))==((123,456) if valid==1 else (cx+8,cz+8)),'cpu target')
    c.run(l['cpu_face'],{0x800B6E58:face})
   c,a=new(pp,cx+dx,cz+dz)
   def face(q):ck((s32(q.r[B]),s32(q.r[C]))==(cx+8,cz+8),'dive target');q.put(a+0x4a,2,1024)
   ck(c.run(0x800B722C,{0x800B6E58:face})==1024,'dive angle')
   c,a=new(pp,cx+dx,cz+dz)
   def inward(q):ck((s32(q.r[B]),s32(q.r[C]))==((1600 if dx>0 else -1600),(1600 if dz>0 else -1600)),('local inward target',scale,cx,cz,dx,dz,s32(q.r[B]),s32(q.r[C])))
   c.run(l['inward'],{0x800B6E58:inward})
   for name,native in [('inner',0x800CFF34),('apron',0x800CFAB8)]:
    b,ba=new(prior,dx,dz);c,a=new(pp,cx+dx,cz+dz)
    for obj,actor,ox,oz in [(b,ba,0,0),(c,a,cx,cz)]:
     blob(obj,0x800d7878,0x800d78c0,O,OBASE)
     for off,val in [(12,dx+ox),(14,dz+oz),(0x10c,dx+ox-20),(0x10e,dx+ox+20),(0x110,dz+oz-20),(0x112,dz+oz+20)]:obj.put(actor+off,2,val)
    b.run(native);c.run(l[name])
    ck((read(c,a+6),read(c,a+8))==(cx+read(b,ba+6),cz+read(b,ba+8)),('landing',name,cx,cz,dx,dz))
def unused():pass
print(n,'isolated assertions passed')
