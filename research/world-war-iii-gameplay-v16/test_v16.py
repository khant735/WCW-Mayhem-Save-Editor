from v16 import *
from cpu5 import CPU
import d,struct,sys
D=Path(sys.argv[1]).read_bytes()
def u(a):return struct.unpack_from('<I',D,a&0x1fffff)[0]
def data(a,n):return D[a&0x1fffff:(a&0x1fffff)+n]
table=u(0x800a2584)
assert d.word(RENDERHOOK)==0x27a40068 and d.word(RENDERHOOK+4)==0x27a5006c
assert d.word(FREEHOOK)==0x8e040010 and d.word(FREEHOOK+4)==0x3c028010
assert d.word(0x8001d20c)==d.word(0x8001da3c)==J(0x80044758,True)
groups=[]
for i in (10,18,21,24,27):
 objs=[u(table+4*j) for j in range(i,i+3)]
 m0=u(objs[0]+16); off=u(m0+16);end=u(m0+24)
 for x in objs[1:]:
  other=u(x+16);assert data(m0,off)==data(other,off)
  assert u(x+0x88)==u(x+0xa4)==0
  assert u(x+0x90)!=0 and u(u(x+0x90))==0
 groups.append((objs,m0,off,end))
def put(c,a,b):
 for i,x in enumerate(b):c.put(a+i,1,x)
def get(c,a,n):return bytes(c.get(a+i,1) for i in range(n))
total=0
for objs,model,off,end in groups:
 payload=end-off;total+=2*(u(model-12)-payload)
 for event in (0,13,14):
  for fail in (False,True):
   c=CPU(p);PRIMARY=0x80100000;MODEL=0x80110000;HEAP=0x80140000;OBJECT=0x80180000
   put(c,MODEL-12,data(model-12,12+end));put(c,PRIMARY,data(objs[0],176))
   c.put(0x8009c47b,1,event);c.put(0x8008de60,4,u(objs[0]+0x14));c.put(0x800883c8,4,u(objs[0]+0x18))
   c.r[a0]=PRIMARY;c.r[a1]=MODEL
   allocated=[];clones=[]
   def alloc(c):
    assert c.r[a1]==payload and c.r[a2]==0
    if fail:c.r[2]=0;return
    addr=HEAP+len(allocated)*0x10000;allocated.append(addr);c.r[2]=addr
   def obj(c):
    assert c.r[a0]==176;addr=OBJECT+len(clones)*0x100;clones.append(addr)
    c.put(addr+0x1d,1,1);c.put(addr+0x51,1,255);c.r[2]=addr
   def copy(c):
    dst,src,n=[c.r[x] for x in (a0,a1,a2)]
    assert src==MODEL+off and n==payload and dst==allocated[-1];put(c,dst,get(c,src,n))
   c.run(INIT,{ALLOC:alloc,OBJALLOC:obj,MEMCPY:copy})
   assert c.r[sp]==0x30000 and c.get(PRIMARY+16,4)==MODEL
   assert len(clones)==(2 if event==13 and not fail else 0)
   for k,cl in enumerate(clones):
    assert c.get(cl+0x10,4)==MODEL and c.get(cl+0x88,4)==allocated[k] and c.get(cl+0xa4,4)==MARK
    assert c.get(cl+0x90,4)==0 and c.get(cl+0x1e,1)==1
    assert c.get(cl+0x1f,1)==(3 if off==2180 else 0)
    assert c.get(cl,2)==((-1904 if not k else 0)&65535) and c.get(cl+4,2)==((-1904 if not k else -3808)&65535)
    assert get(c,allocated[k],payload)==data(model+off,payload)
   for k,x in enumerate([PRIMARY]+clones):
    for b in (0,1):
     bank=c.get(MODEL+16+4*b,4)
     c.r[22]=x;c.r[20]=MODEL;c.r[30]=MODEL+bank;c.r[2]=bank
     c.run(RENDERHOOK,stop=RENDERHOOK+8)
     assert c.r[30]==(MODEL+bank if k==0 else allocated[k-1]+bank-off)
     assert c.r[a0]==c.r[sp]+104 and c.r[a1]==c.r[sp]+108
    c.r[s0]=x;c.run(FREEHOOK,stop=FREEHOOK+8)
    assert c.r[a0]==(MODEL if k==0 else 0) and c.r[2]==0x80100000
   assert get(c,MODEL,end)==data(model,end)
print('model groups, event/failure paths, both GPU banks and cleanup tests passed; saved payload',total)
# address and rollback invariants: patched code cannot accidentally change unrelated guards.
for variant in ('Full','Tight'):
 b=m(parse(f'GS_100_Complete_WW3_V15_{variant}_Capacity.txt'));n=m(parse(f'GS_100_Complete_WW3_V16_{variant}_Capacity.txt'));r=m(parse(f'GS_Rollback_WW3_V16_to_V15_{variant}.txt'))
 stock=m(parse('GS_Restore_Stock_WW3_V16.txt'))
 assert all(n[k]==v for k,v in b.items() if k not in r)
 assert all(v==b.get(k,(orig(k),None)) for k,v in r.items())
 assert all(stock[k]==(orig(k),None) for k in r)
 assert sum(bool(g) for v,g in b.values())==sum(bool(g) for v,g in n.values())
print('both complete/rollback/stock comparisons passed')
# scan original binaries for incoming branches/literals to newly repurposed region
lo,hi=AUX,AUX+4*sum(AUX<=k<0x800790cc for k in p)
for base,blob in [(d.BASE,d.E),(d.OBASE,d.O),(d.OBASE,Path('FLUFF.OVR').read_bytes())]:
 for n in range(0,len(blob)-3,4):
  pc=base+n;w=struct.unpack_from('<I',blob,n)[0];op=w>>26
  if lo<=pc<hi:continue
  t=((pc+4)&0xf0000000)|((w&0x3ffffff)<<2) if op in (2,3) else pc+4+d.sx(w&65535)*4 if op in (1,4,5,6,7) else w
  assert not lo<=t<hi,(hex(pc),hex(t))
  if op==15:
   reg=w>>16&31
   for k in range(4,25,4):
    if n+k+4>len(blob):break
    v=struct.unpack_from('<I',blob,n+k)[0];o=v>>26
    if v>>21&31==reg and o in (9,13,32,33,35,36,37,40,41,43):
     addr=((w&65535)<<16)+(v&65535 if o==13 else d.sx(v&65535))
     assert not lo<=addr<hi,(hex(pc),hex(addr))
print('new cave direct/literal/LUI reference scan passed')

for variant in ("Full","Tight"):
 b=m(parse(f"GS_100_Complete_WW3_V15_{variant}_Capacity.txt"))
 for a in {x&~3 for x in b if x<0x80090000}:
  w=sum(b.get(a+k,(orig(a+k),None))[0]<<(8*k) for k in (0,2))
  op=w>>26
  t=((a+4)&0xf0000000)|((w&0x3ffffff)<<2) if op in (2,3) else a+4+d.sx(w&65535)*4 if op in (1,4,5,6,7) else w
  assert not AUX<=t<0x800790cc,(hex(a),hex(t))
print("V15 patched direct reference scan passed")
