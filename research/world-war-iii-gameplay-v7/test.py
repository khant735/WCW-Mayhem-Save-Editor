from generate import *
from cpu5 import CPU,s32
import re
def setup(p):
 c=CPU(p);c.r[19]=0x800a0000;c.put(0x8009C47B,1,13);c.put(0x8009C478,1,2);c.put(0x8009C460,1,0);return c
checks=0
for preset in [-1,*range(76),76,32767]:
 for ev,count,fe in [(13,2,0),(12,2,0),(13,1,0),(13,4,0),(13,2,1)]:
  p,_=lock(preset);c=setup(p);c.put(0x8009C47B,1,ev);c.put(0x8009C478,1,count);c.put(0x8009C460,1,fe);c.put(0x80099F90,2,0x1234);seen=[]
  def evaluator(c):seen.append(tuple(c.r[4:7]))
  c.run(HOOK,{0x800189E4:evaluator},stop=HOOK+8)
  assert seen==([(preset,0x80099E9C,1)] if ev==13 and count==2 and fe==0 and 0<=preset<76 else []),(preset,ev,seen)
  assert c.r[18]==0x80099DF0
  # Displaced lh is still pending at the exact continuation breakpoint in this interpreter.
  checks+=2
  # Execute one native continuation instruction + second instruction to verify the displaced load.
  c=setup(p);c.put(0x8009C47B,1,ev);c.put(0x8009C478,1,count);c.put(0x8009C460,1,fe);c.put(0x80099F90,2,0x1234)
  c.run(HOOK,{0x800189E4:lambda c:None},stop=HOOK+12)
  assert c.r[2]==0x1234
  checks+=1
for preset in [None,-1,*range(76)]:
 for ev,count,fe,s2,suppress in [(13,2,0,0,0),(12,2,0,0,0),(13,1,0,0,0),(13,2,1,0,0),(13,2,0,1,0),(13,2,0,0,1)]:
  p=HP|({} if preset is None else lock(preset)[0]);c=setup(p)
  for a,w in p.items():c.put(a,4,w)
  c.put(0x8009C47B,1,ev);c.put(0x8009C478,1,count);c.put(0x8009C460,1,fe)
  c.r[18]=s2;c.r[16]=0xdeadbeef;c.r[17]=0x123;c.r[31]=0xcafe;c.put(c.r[29]+0x308,1,suppress)
  for off,n,val in [(0,2,19),(2,1,2),(3,1,42),(0xac,4,-302*512),(0xc4,4,567*512),(0xdc,4,5678*512),(0xf6,2,-32),(0x10e,2,900),(0x126,2,120)]:c.put(0x80099DF0+off,n,val)
  for off,val in [(6,-123),(8,456),(0x1a6,789),(0x1a8,-1234)]:c.put(0x801099A8+off,2,val)
  seen=[];draw=[]
  def sprintf(c):
   ptr=c.r[5];s=b''
   while c.get(ptr,1):s+=bytes([c.get(ptr,1)]);ptr+=1
   vals=[s32(c.r[6]),s32(c.r[7]),s32(c.get(c.r[29]+16,4)),s32(c.get(c.r[29]+20,4))]
   st=s.decode()%tuple(vals[:s.count(b'%d')]);seen.append(st)
   for k,b in enumerate(st.encode()+b'\0'):c.put(c.r[4]+k,1,b)
  def text(c):draw.append(tuple(c.r[5:7]))
  c.run(0x800B561C,{0x8005d640:sprintf,0x80040d04:text},stop=END)
  if (ev,count,fe,s2,suppress)==(13,2,0,0,0):
   assert seen==[f'CAM P2 S42 L{preset if preset is not None else -1} M19','XYZ -302 567 5678','ROT -32 900 Z120','P1 -123 456 P2 789 -1234'],seen
   assert draw==[(12,12),(12,26),(12,40),(12,54)],draw
  else:assert seen==draw==[],seen
  assert (c.r[16],c.r[17],c.r[18],c.r[29],c.r[31])==(0xdeadbeef,0x123,s2,0x30000,0xcafe)
  checks+=3
for name,p in [('HUD',HP),('Lock_P02',LP)]:
 for restore in [False,True]:
  path=Path('GS_'+('Restore_' if restore else '')+'WW3_V7_'+name+'.txt')
  actual={}
  guard=False
  for l in path.read_text().splitlines():
   a,b=(int(x,16) for x in l.split())
   if a==0xD00B08E0:assert b==6;assert not guard;guard=True;continue
   assert guard==(a>=OBASE);guard=False
   assert a not in actual
   actual[a]=b
  expect=half(p)
  if restore:expect={a:(word(a&~3)>>(8*(a&2)))&65535 for a in expect}
  assert actual==expect
  checks+=len(actual)
print(checks,'offline assertions/halfword comparisons passed')
