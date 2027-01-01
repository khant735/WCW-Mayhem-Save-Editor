from build import *
def s32(v):return v-2**32 if v&2**31 else v
class CPU:
 def __init__(self,p):
  self.p=p;self.m={};self.r=[0]*32;self.end=0xFFFFFFFC;self.r[29]=0x30000;self.r[31]=self.end;self.calls=[]
 def put(self,a,n,v):
  for i in range(n):self.m[a+i]=(v>>(8*i))&255
 def get(self,a,n):return sum(self.m.get(a+i,0)<<(8*i) for i in range(n))
 def actor(self,x,z,tx,tz):
  a=0x10000; other=0x20000;self.r[4]=a
  for off,n,v in [(6,2,x),(8,2,z),(10,2,400),(0x22,2,tx),(0x24,2,tz),(0x60,4,64),(0x68,4,1),(0x82,1,1),(0x40,2,5),(0x17c,4,other)]:self.put(a+off,n,v)
  self.put(other+0x68,4,1)
  return a
 def run(self,pc,stubs={},stop=None):
  branch=None;ld=None;r=self.r
  for step in range(2000):
   if pc==self.end or pc==stop or (isinstance(stop,tuple) and pc in stop):
    self.last_pc=pc;return r[2]
   if pc in stubs:
    assert branch is None and ld is None
    self.calls.append(pc);stubs[pc](self);pc=r[31];continue
   w=word(pc)
   if pc in self.p:w=(w&0xffff0000)|self.p[pc]
   op=w>>26;rs=(w>>21)&31;rt=(w>>16)&31;rd=(w>>11)&31;sh=(w>>6)&31;fn=w&63;im=w&65535;i=sx(im);a,b=r[rs],r[rt];addr=(a+i)&0xffffffff
   prev,branch=branch,None;prevld,ld=ld,None;wr=None
   if op==0:
    if fn==8:branch=a
    elif fn==0:wr=(rd,b<<sh)
    elif fn==2:wr=(rd,b>>sh)
    elif fn==3:wr=(rd,s32(b)>>sh)
    elif fn==33:wr=(rd,a+b)
    elif fn==35:wr=(rd,a-b)
    elif fn==36:wr=(rd,a&b)
    elif fn==37:wr=(rd,a|b)
    elif fn==38:wr=(rd,a^b)
    elif fn==42:wr=(rd,int(s32(a)<s32(b)))
    elif fn==43:wr=(rd,int(a<b))
    else:raise AssertionError((hex(pc),dis(w,pc)))
   elif op in (2,3):
    branch=((pc+4)&0xf0000000)|((w&0x3ffffff)<<2)
    if op==3:wr=(31,pc+8)
   elif op in (1,4,5,6,7):
    cond=(s32(a)>=0 if rt==1 else s32(a)<0) if op==1 else {4:a==b,5:a!=b,6:s32(a)<=0,7:s32(a)>0}[op]
    if cond:branch=pc+4+i*4
   elif op==9:wr=(rt,a+i)
   elif op==10:wr=(rt,int(s32(a)<i))
   elif op==11:wr=(rt,int(a<(i&0xffffffff)))
   elif op==12:wr=(rt,a&im)
   elif op==13:wr=(rt,a|im)
   elif op==14:wr=(rt,a^im)
   elif op==15:wr=(rt,im<<16)
   elif op in (32,33,35,36,37):
    n={32:1,33:2,35:4,36:1,37:2}[op];v=self.get(addr,n)
    if op==32 and v&128:v-=256
    ld=(rt,sx(v) if op==33 else v)
   elif op in (40,41,43):self.put(addr,{40:1,41:2,43:4}[op],b)
   else:raise AssertionError((hex(pc),dis(w,pc)))
   if prevld and prevld[0]:r[prevld[0]]=prevld[1]&0xffffffff
   if wr and wr[0]:r[wr[0]]=wr[1]&0xffffffff
   pc=prev if prev is not None else pc+4
  raise AssertionError('timeout')
def patch_for(R,A,P,groups):
 return {a:f(R,A,P)&65535 for name in groups for a,(ref,f) in G[name].items()}
def state_stub(c):c.put(c.r[4]+0x60,4,c.r[5])
n=0
for pct,R,A,P in scales:
 p=patch_for(R,A,P,[RUN]);p.update({0x800B7538:R+1,0x800B7558:R+1}) # V1 dependency
 low=R-280; high=R-160
 for axis in [0,1]:
  for sign in [-1,1]:
   for k in [low-1,low,low+1,high-1,high,high+1,R-20]:
    pos=[0,0];pos[axis]=sign*k; target=[0,0]; target[axis]=sign*1600
    c=CPU(p);a=c.actor(*pos,*target)
    c.run(0x800B7A70,{0x800B7570:lambda c:None})
    expected=k>=low+1
    assert bool(c.calls)==expected,(pct,axis,sign,k,c.calls,expected)
    assert c.get(a+10,2)==400
    n+=1
print('Running trigger (actual B7A70 + V1 B7524, transition callee stub):',n,'cases passed')
n=0
for pct,R,A,P in scales:
 p=patch_for(R,A,P,[RUN]);p.update({0x800B7538:R+1,0x800B7558:R+1})
 low=R-280;high=R-160
 for axis in [0,1]:
  for sign in [-1,1]:
   for k in [low-1,low,low+1,high-1,high,high+1,R-20]:
    pos=[0,0];pos[axis]=sign*k;target=[0,0];target[axis]=sign*1600
    c=CPU(p);a=c.actor(*pos,*target)
    c.run(0x800B7570,{0x800B8A14:state_stub})
    # lower branch begins actual motion at >low; above high doubles the unchanged velocity
    vel=0 if k<=low else -sign*(16 if k>high else 8)
    assert c.get(a+0x60,4)==73,(pct,axis,sign,k)
    assert sx(c.get(a+0x34+2*axis,2))==vel,(pct,axis,sign,k,vel,sx(c.get(a+0x34+2*axis,2)))
    assert sx(c.get(a+0x22+2*axis,2))==-sign*1600
    assert c.get(a+10,2)==400
    n+=1
print('Rope transition setup (actual B7570, state setter stub; actor count 0):',n,'cases passed')
n=0
for pct,R,A,P in scales:
 p=patch_for(R,A,P,[CLIMB,CORNER])
 for addr in [0x800C828C,0x800C8B80,0x800C754C,0x800C7588,0x800C9560]:
  target=p[addr]
  for xs in [-1,1]:
   for zs in [-1,1]:
    for dx,dz in [(-40,-80),(40,80),(-7,9),(0,0)]:
     c=CPU(p);a=c.actor(xs*(target+dx),zs*(target+dz),0,0)
     # callsite loads first argument and delay slot copies second; stop on return
     c.run(addr,stop=addr+12)
     x,z=(sx(c.get(a+off,2)) for off in [6,8])
     def step(old,goal):return old+max(-16,min(16,goal-old))
     assert (x,z)==(step(xs*(target+dx),xs*target),step(zs*(target+dz),zs*target)),(pct,hex(addr),x,z)
     assert c.get(a+10,2)==400
     # run same call repeatedly until settles; no change to step size
     for j in range(7):c.r[4]=a;c.run(addr,stop=addr+12)
     assert (sx(c.get(a+6,2)),sx(c.get(a+8,2)))==(xs*target,zs*target)
     n+=1
print('Turnbuckle/interaction anchors (actual callsites and BD994; all 4 quadrants, fixed 16-unit motion):',n,'cases passed')
n=0
for pct,R,A,P in scales:
 p=patch_for(R,A,P,[CORNER])
 target=p[0x800C8B58]
 for xs in [-1,1]:
  for zs in [-1,1]:
   c=CPU(p);a=c.actor(xs*(target-40),zs*(target-40),0,0)
   # start at original jump; its delay slot loads alternative 568 target
   c.run(0x800C8B54,stop=0x800C8B8C)
   assert (sx(c.get(a+6,2)),sx(c.get(a+8,2)))==(xs*(target-24),zs*(target-24))
   assert c.get(a+10,2)==400;n+=1
print('Alternate state 50 anchor (actual jump delay slot):',n,'cases passed')
for pct,R,A,P in scales[1:]:
 data=bytearray(O);fluff=bytearray(Path('FLUFF.OVR').read_bytes());orig_fluff=fluff[:]
 def apply(data,file):
  active=True
  for line in file.read_text().splitlines():
   raw,v=map(lambda x:int(x,16),line.split());a=0x80000000|(raw&0xffffff)
   if raw>>24==0xd0:active=struct.unpack_from('<H',data,a-OBASE)[0]==v
   elif raw>>24==0x80 and active:struct.pack_into('<H',data,a-OBASE,v)
 for g in G:
  apply(data,out/f'GS_{pct}_{g}.txt');apply(fluff,out/f'GS_{pct}_{g}.txt')
 for g in G:
  for a,(ref,f) in G[g].items():
   assert struct.unpack_from('<I',data,a-OBASE)[0]==(word(a)&0xffff0000)|(f(R,A,P)&65535)
  apply(data,out/f'GS_100_{g}.txt')
 assert data==O and fluff==orig_fluff
 print(f'{pct}: {sum(map(len,G.values()))} halfwords, exact GAME round-trip, FLUFF guard rejection, no overlap with V1/V2')

n=0
for pct,R,A,P in scales:
 p=patch_for(R,A,P,[WHIP])
 for ax in [0,1]:
  for sign in [-1,1]:
   for k in [2*R-1,2*R,2*R+1,2*R+2]:
    c=CPU(p);a=c.actor(0,0,0,0);c.r[16]=a;c.put(a+0x18c,4,0x20000);c.put(0x20000+0x38+2*ax,2,sign*k)
    c.run(0x800C7270,stop=(0x800C72D0,0x800C72FC))
    assert c.last_pc==(0x800C72D0 if k>=2*R+1 else 0x800C72FC)
    assert c.get(a+10,2)==400;n+=1
 c=CPU(p);a=c.actor(0,0,0,0);c.r[16]=a;c.run(0x800C7270,stop=(0x800C72D0,0x800C72FC));assert c.last_pc==0x800C72FC;n+=1
print('Linked running travel (actual action 32 distance branches, both axes/signs and null linked actor):',n,'cases passed')
