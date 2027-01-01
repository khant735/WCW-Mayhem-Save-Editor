from d import *
def s32(v):return v-2**32 if v&2**31 else v
class CPU:
 def __init__(self,p):
  self.p=p;self.m={};self.r=[0]*32;self.end=0xFFFFFFFC;self.r[29]=0x30000;self.r[31]=self.end;self.calls=[];self.lo=0;self.hi=0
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
  for step in range(10000):
   if pc==self.end or pc==stop or (isinstance(stop,tuple) and pc in stop):
    self.last_pc=pc;return r[2]
   if pc in stubs:
    assert branch is None and ld is None
    self.calls.append(pc);stubs[pc](self);pc=r[31];continue
   w=word(pc)
   if pc in self.p:w=self.p[pc]
   op=w>>26;rs=(w>>21)&31;rt=(w>>16)&31;rd=(w>>11)&31;sh=(w>>6)&31;fn=w&63;im=w&65535;i=sx(im);a,b=r[rs],r[rt];addr=(a+i)&0xffffffff
   prev,branch=branch,None;prevld,ld=ld,None;wr=None
   if op==0:
    if fn==8:branch=a
    elif fn==9:branch=a;wr=(rd,pc+8)
    elif fn==0:wr=(rd,b<<sh)
    elif fn==2:wr=(rd,b>>sh)
    elif fn==3:wr=(rd,s32(b)>>sh)
    elif fn==24:
     prod=(s32(a)*s32(b))&0xffffffffffffffff;self.lo=prod&0xffffffff;self.hi=prod>>32
    elif fn==26:
     aa,bb=s32(a),s32(b);assert bb;v=abs(aa)//abs(bb)*(-1 if (aa<0)!=(bb<0) else 1);self.lo=v&0xffffffff;self.hi=(aa-v*bb)&0xffffffff
    elif fn==18:wr=(rd,self.lo)
    elif fn==16:wr=(rd,self.hi)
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

