from v20 import *
from cpu5_v20 import CPU
import random,sys
def init(sizes,event=13,reason=8,flag=1,n=4):
 c=CPU(p);c.put(0x8009C47B,1,event);c.put(0x8009C3E0,2,reason);c.put(0x8009CC88,1,flag);c.put(0x8009C478,1,n)
 desc=0x800FDB18;sent=desc+16;c.put(0x800AE1A0,4,desc);nodes=[0x80110000+i*0x100 for i in range(len(sizes))]
 c.put(sent+16,4,nodes[0] if nodes else sent)
 for i,(a,z) in enumerate(zip(nodes,sizes)):
  c.put(a,2,0x4246);c.put(a+4,4,z);c.put(a+16,4,nodes[i+1] if i+1<len(nodes) else sent)
 c.r[R['s6']]=0x8009C460;c.r[R['s3']]=desc;c.put(desc+0x38,4,0x12345678);c.r[R['v0']]=0xdeadbeef
 return c,desc
def record(c,idx):return tuple(c.get(DATA+32*idx+i*4,4) for i in range(8))
def expected(sizes,desc,reason=8,flag=1,n=4):return (0x56323044,sum(sizes),max(sizes,default=0),len(sizes),desc,reason,flag,n)
checks=0
for sizes in [[],[16],[16,224,32,4168,4216,4216,3592,968],[42112,12000,4000]]+[[random.Random(i).randrange(8,8192)*4 for k in range(i%19)] for i in range(64)]:
 for event in (0,13,14):
  for hook,stop,idx in [(0x800144B4,0x800144BC,0),(0x800145A8,0x8002CCCC,1),(0x800720E0,0x800720E8,2)]:
   c,d=init(sizes,event);c.r[R['s0']]=0
   if idx==1: c.r[2]=0x800D0000;c.r[16]=0xffffffff
   original=c.r[:];c.run(hook,stop=stop)
   assert record(c,idx)==(expected(sizes,d) if event==13 else (0,)*8),(sizes,event,idx,record(c,idx))
   if idx==0: assert c.get(0x8009C470,4)==1200 and c.r[2]==1200
   if idx==1: assert c.r[31]==0x800145B0 and c.get(0x800D71C4,4)==0xffffffff
   if idx==2: assert c.r[4]==0x12345678
   assert c.r[16:24]==original[16:24]
   checks+=1
# successful allocator bypass, failure latch, malformed pointers and bad signatures
c,d=init([256]);c.r[16]=0x80110000;c.run(0x800720E0,stop=0x800720E8);assert record(c,2)==(0,)*8 and c.r[4]==0x12345678
c,d=init([256]);c.run(0x800720E0,stop=0x800720E8);c.put(0x80110004,4,1024);c.run(0x800720E0,stop=0x800720E8);assert record(c,2)==expected([256],d)
for bad in (0,0x801FFFFC,0x80110001,0x80200000):
 c,d=init([256]);c.put(d+32,4,bad);c.run(0x800144B4,stop=0x800144BC);assert record(c,0)[3]==0x80000000
 c,d=init([256]);c.put(0x800AE1A0,4,bad);c.run(0x800144B4,stop=0x800144BC);assert record(c,0)[3]==0x80000000
c,d=init([256]);c.put(0x80110000,2,0);c.run(0x800144B4,stop=0x800144BC);assert record(c,0)[3]==0x80000000
c,d=init([256]);c.put(0x80110010,4,0x80110000);c.put(0x80110004,4,16);c.run(0x800144B4,stop=0x800144BC);assert record(c,0)[3]&0x80000000
print('PASS',checks,'hook/event/heap fixtures plus 12 success/latch/corrupt-list fixtures')
# Replay the actual private main-heap descriptor and free-list headers (no dump redistribution).
for f,z in zip(sys.argv[1:],[(65800,42112,7),(17432,4216,8)]):
 b=Path(f).read_bytes()
 def get(a):return struct.unpack_from('<I',b,a-0x80000000)[0]
 desc=get(0x800AE1A0);c,_=init([])
 c.put(0x800AE1A0,4,desc)
 for n in range(0,0x40,4):c.put(desc+n,4,get(desc+n))
 node=get(desc+32)
 while node!=desc+16:
  for n in range(0,24,4):c.put(node+n,4,get(node+n))
  node=get(node+16)
 c.run(0x800144B4,stop=0x800144BC);assert record(c,0)[1:4]==z
 print('PASS private heap replay:',z)
