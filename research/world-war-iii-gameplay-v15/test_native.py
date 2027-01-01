import d,sys
from pathlib import Path
from v15 import *
src=Path('cpu5.py').read_text().replace('elif fn==24:', 'elif fn==25:\n     prod=a*b;self.lo=prod&0xffffffff;self.hi=(prod>>32)&0xffffffff\n    elif fn==24:')
exec(src)
D=Path(sys.argv[1]).read_bytes()
class Native(CPU):
 def get(self,a,n):
  def byt(x):
   if x in self.m:return self.m[x]
   if 0x80000000<=x<0x80200000:return D[x-0x80000000]
   return 0
  return sum(byt(a+i)<<(8*i) for i in range(n))
OBJ=0x80110000;BUF=0x80130000
N=0
def run(p,cap,event,index):
 c=Native(p);c.r[4]=OBJ;c.r[5]=index;c.put(0x8009c47b,1,event);c.put(0x8009c460,1,0);
 # colour at config +1b is 8009C47B, same event selector (!) native color index = event (at gameplay).
 # To test special color path, set event=8. For WW3 event13 remains native 13.
 c.put(0x8009c47b,1,event)
 sizes=[]
 def alloc(c):sizes.append(c.r[5]);c.r[2]=BUF
 def memset(c):assert c.r[4]==BUF;assert c.r[6]<=sizes[-1];c.put(BUF,1,0);[c.put(BUF+i,1,0) for i in range(c.r[6])]
 c.run(0x8004f9e0,{0x80071ed8:alloc,0x8005d600:memset,0x80044750:lambda c:None})
 assert c.get(OBJ+0x1ec,4)==BUF
 return c,sizes
for cap in (10,8):
 new,undo,total,size=generate(cap);mm=m(new);p={a: mm.get(a,(orig(a),None))[0]|mm.get(a+2,(orig(a+2),None))[0]<<16 for a in set(x[0]&~3 for x in new)}
 for event in (0,1,8,13,14):
  for index in range(12):
   old,sz=run({},10,event,index);newc,sz2=run(p,cap,event,index)
   assert sz==[1072];assert sz2==[total if event==13 else size]
   for frame in (0,1):
    for offset in range(cap*36):
     assert newc.get(BUF+frame*cap*36+offset,1)==old.get(BUF+352+frame*360+offset,1),(cap,event,index,frame,offset)
     N+=1
 for frame in (0,1):
  c=CPU(p);c.r[5]=frame;c.run(0x80046340,stop=0x80046358);assert c.r[2]==frame*cap*36;N+=1
print(N,'native packet byte/offset checks passed')
