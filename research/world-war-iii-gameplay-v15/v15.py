from pathlib import Path
import d
from cpu5 import CPU
def I(op,rs,rt,n):return op<<26|rs<<21|rt<<16|n&65535
def R(rs,rt,rd,fn=33,sh=0):return rs<<21|rt<<16|rd<<11|sh<<6|fn
def J(a,link=False):return (3 if link else 2)<<26|(a>>2&0x3ffffff)
def orig(a):return d.word(a&~3)>>(16 if a&2 else 0)&65535
def parse(f):
 g=None;r=[]
 for l in Path(f).read_text().splitlines():
  if not l:continue
  a,b=l.split()
  if a.startswith('D'):assert g is None;g=l;continue
  assert a.startswith('80');r.append((int(a,16),int(b,16),g));g=None
 assert g is None and len(r)==len(set(x[0] for x in r))
 return r
def out(f,r):Path(f).write_text(''.join((g+'\n' if g else '')+f'{a:08X} {v:04X}\n' for a,v,g in r))
def row(p):return [(a+k,w>>(8*k)&65535,None) for a,w in p.items() for k in (0,2)]
def m(r):return {a:(v,g) for a,v,g in r}
class A:
 def __init__(self,start):self.start=start;self.w=[];self.labels={};self.fix=[]
 def emit(self,w):self.w.append(w)
 def lab(self,k):self.labels[k]=self.start+4*len(self.w)
 def branch(self,op,rs,rt,k):self.fix.append((len(self.w),op,rs,rt,k));self.emit(0)
 def li(self,r,v):self.emit(I(9,0,r,v))
 def add(self,rt,rs,v):self.emit(I(9,rs,rt,v))
 def mov(self,rd,rs):self.emit(R(rs,0,rd))
 def lw(self,rt,rs,v):self.emit(I(35,rs,rt,v))
 def lh(self,rt,rs,v):self.emit(I(33,rs,rt,v))
 def sw(self,rt,rs,v):self.emit(I(43,rs,rt,v))
 def sh(self,rt,rs,v):self.emit(I(41,rs,rt,v))
 def nop(self):self.emit(0)
 def call(self,a):self.emit(J(a,True))
 def finish(self):
  for ix,op,rs,rt,k in self.fix:self.w[ix]=I(op,rs,rt,(self.labels[k]-self.start-4*ix-4)//4)
  return {self.start+4*ix:v for ix,v in enumerate(self.w)}
# Registers
z=0;a0,a1,a2=4,5,6;t0,t1,t2,t3,t4,t5=8,9,10,11,12,13;s0,s1,s2,s3=16,17,18,19;sp=29;ra=31
MEMCPY=0x80057440;ALLOC=0x80071ed8;DRAW=0x80046228;RIBBON=0x8001ee14
# Former V7 HUD helper and old static-clone region, absent from V14 reduced code.
INIT=0x8005BFE0;ALLOCWRAP=0x8005C090;RENDER=0x80068BD4
base=parse('test14.txt');stock=parse('stock14.txt');assert len(base)==3233
assert len(parse('v13.txt'))==3315
def generate(cap):
 bank=cap*36;size=bank*2;total=3*size+152
 p={}
 # All native ropes compact their packet buffer prefix; allocate 3 pairs only in WW3.
 # The full-capacity variant retains 10 packets per bank; the dense variant retains 8.
 p[0x8004FA44]=I(9,0,a1,size);p[0x8004FA48]=J(ALLOCWRAP,True);p[0x8004FA60]=I(9,0,a2,size)
 # RGB stores use offsets from the packet allocation base independently of tag offsets.
 for lo,hi in [(0x8004FAC0,0x8004FBB0),(0x8004FC14,0x8004FCA4)]:
  color=[]
  for a in range(lo,hi,4):
   w=d.word(a);imm=w&65535
   if w>>26==40 and 0x164<=imm<=0x17e:
    p[a]=w&0xffff0000|(imm-352);color.append(a)
  assert len(color)==12
 # Native init packet offsets (two colour paths) and 360-byte bank stride.
 for a in (0x8004FBA8,0x8004FC9C):p[a]=d.word(a)&0xffff0000
 for a in (0x8004FB8C,0x8004FBC8,0x8004FC78,0x8004FCBC):p[a]=d.word(a)&0xffff0000|bank
 for a in (0x8004FBD0,0x8004FCC4):p[a]=d.word(a)&0xffff0000|cap
 # render uses bank offset (bank 0 or 1) and no prefix.
 p[0x80046354]=d.word(0x80046354)&0xffff0000
 if cap==8:
  # v1 = 9 * a1, then v0 = v1 * 32 = 288 * a1
  p[0x80046340]=R(0,a1,3,0,3);p[0x80046344]=R(3,a1,3);p[0x80046348]=R(0,3,2,0,5)
  p[0x8004634C]=0;p[0x80046350]=0
 # use native scene draw dispatcher, native original ribbon builder wrapper.
 p[0x8001F530]=J(INIT,True);p[0x80044000]=J(RENDER,True)
 # allocator wrapper selects contiguous extra bank pairs + static root/vertices.
 a=A(ALLOCWRAP);a.emit(I(15,0,t0,0x800a));a.emit(I(36,t0,t0,0xc47b));a.li(t1,13);a.branch(5,t0,t1,'go');a.nop();a.li(a1,total);a.lab('go');a.emit(J(ALLOC));a.nop();p.update(a.finish())
 # constructor: original geometry setup followed by copies of initialized packet pairs and static geometry.
 a=A(INIT);a.add(sp,sp,-32);a.sw(ra,sp,28);a.sw(s0,sp,24);a.sw(s1,sp,20);a.call(RIBBON);a.mov(s0,a0)
 a.lw(s1,s0,0x1ec);a.nop();a.branch(4,s1,z,'exit');a.nop();a.lw(t0,s1,-12);a.li(t1,total);a.branch(5,t0,t1,'exit');a.nop()
 for off,src,n in [(size,0,size),(2*size,0,size),(3*size,None,8),(3*size+8,308,144)]:
  a.add(a0,s1,off)
  if src is None:a.mov(a1,s0)
  elif src==308:a.add(a1,s0,src)
  else:a.mov(a1,s1)
  a.call(MEMCPY);a.li(a2,n)
 a.lab('exit');a.lw(ra,sp,28);a.lw(s0,sp,24);a.lw(s1,sp,20);a.emit(R(ra,0,0,8));a.add(sp,sp,32)
 assert INIT+4*len(a.w)<=ALLOCWRAP;p.update(a.finish())
 # frame draw: temporary entity on stack, persistent per-rope packet storage.
 # Original entity and immutable snapshot never modified by wrapper. GPU DMA links only the persistent packets.
 a=A(RENDER);a.add(sp,sp,-544)
 for reg,off in [(ra,540),(s0,536),(s1,532),(s2,528),(s3,524)]:a.sw(reg,sp,off)
 a.call(DRAW);a.mov(s0,a0)
 a.lw(s1,s0,0x1ec);a.nop();a.branch(4,s1,z,'exit');a.nop();a.lw(t0,s1,-12);a.li(t1,total);a.branch(5,t0,t1,'exit');a.nop()
 a.add(s2,sp,16);a.mov(a0,s2);a.mov(a1,s0);a.call(MEMCPY);a.li(a2,500)
 a.mov(a0,s2);a.add(a1,s1,3*size);a.call(MEMCPY);a.li(a2,8)
 a.add(a0,s2,308);a.add(a1,s1,3*size+8);a.call(MEMCPY);a.li(a2,144)
 a.li(s3,2)
 a.lab('ring');a.li(t1,-1904);a.li(t2,-1904);a.li(t3,2);a.branch(4,s3,t3,'translate');a.nop();a.li(t1,1904)
 a.lab('translate');a.lh(t4,s2,0);a.lh(t5,s2,4);a.emit(R(t4,t1,t4));a.emit(R(t5,t2,t5));a.sh(t4,s2,0);a.sh(t5,s2,4)
 a.add(t0,s2,308);a.li(t3,18);a.lab('vertex');a.lh(t4,t0,0);a.lh(t5,t0,4);a.emit(R(t4,t1,t4));a.emit(R(t5,t2,t5));a.sh(t4,t0,0);a.sh(t5,t0,4);a.add(t3,t3,-1);a.branch(5,t3,z,'vertex');a.add(t0,t0,8)
 a.add(s1,s1,size);a.sw(s1,s2,0x1ec);a.call(DRAW);a.mov(a0,s2);a.add(s3,s3,-1);a.branch(5,s3,z,'ring');a.nop()
 a.lab('exit')
 for reg,off in [(ra,540),(s0,536),(s1,532),(s2,528),(s3,524)]:a.lw(reg,sp,off)
 a.emit(R(ra,0,0,8));a.add(sp,sp,544)
 print('render end',hex(RENDER+4*len(a.w)), 'words',len(a.w))
 assert RENDER+4*len(a.w)<=0x80068CF0;p.update(a.finish())
 p={a:v for a,v in p.items() if d.word(a)!=v}
 assert not set(m(base))&{x for x,_,_ in row(p)}
 # snapshot allocation and packet ranges safely distinct.
 assert 2*bank==size and 3*size+8+144==total
 # Check that old buffer offsets and all four stride updates match audited native values.
 for a in (0x8004FBA8,0x8004FC9C,0x80046354):assert d.word(a)&65535==352
 for a in (0x8004FB8C,0x8004FBC8,0x8004FC78,0x8004FCBC):assert d.word(a)&65535==360
 for a in (0x8004FBD0,0x8004FCC4):assert d.word(a)&65535==10
 # native allocation helper and branch/delay replay; original routines intercepted.
 for event in range(256):
  c=CPU(p);c.r[a1]=size;c.put(0x8009c47b,1,event);c.run(ALLOCWRAP,{ALLOC:lambda c:None});assert c.r[a1]==(total if event==13 else size)
 # Test all twelve native rope orientations and a non-WW3 no-extra buffer.
 for index in range(12):
  for extra in (False,True):
   c=CPU(p);OBJ=0x80110000;BUF=0x80130000
   c.r[a0]=OBJ;c.r[a1]=index;c.put(OBJ+0x1ec,4,BUF);c.put(BUF-12,4,total if extra else size)
   c.put(OBJ,2,(-768,0,768)[index%3]);c.put(OBJ+4,2,(768,0,-768)[index%3]);c.put(OBJ+2,2,648)
   # primary packet colors/headers as arbitrary varied nonzero bytes
   for i in range(size):c.put(BUF+i,1,(i+37*index)%256)
   for i in range(18):
    c.put(OBJ+308+8*i,2,(-768+96*i));c.put(OBJ+310+8*i,2,648+index*40);c.put(OBJ+312+8*i,2,768-96*i)
   snap=[c.get(OBJ+308+i,1) for i in range(144)];root=[c.get(OBJ+i,1) for i in range(8)]
   def memcpy(c):
    x,y,n=(c.r[i] for i in (a0,a1,a2));data=[c.get(y+k,1) for k in range(n)]
    for k,v in enumerate(data):c.put(x+k,1,v)
   c.run(INIT,{RIBBON:lambda c:None,MEMCPY:memcpy})
   if extra:
    for off in (size,2*size):
     assert [c.get(BUF+off+i,1) for i in range(size)]==[c.get(BUF+i,1) for i in range(size)]
    assert [c.get(BUF+3*size+i,1) for i in range(8)]==root
    assert [c.get(BUF+3*size+8+i,1) for i in range(144)]==snap
   # mutate primary live ribbon, ensuring extra draws use original static snapshot
   c.put(OBJ+308,2,999);c.put(OBJ+312,2,111)
   before=[c.get(OBJ+i,1) for i in range(500)];draws=[]
   def draw(c):
    x=c.r[a0];draws.append((x,c.get(x+0x1ec,4),[c.get(x+i,1) for i in range(8)],[c.get(x+308+i,1) for i in range(144)]))
   c.r[a0]=OBJ;c.r[ra]=c.end;c.run(RENDER,{DRAW:draw,MEMCPY:memcpy})
   assert len(draws)==(3 if extra else 1) and draws[0][0]==OBJ
   assert [c.get(OBJ+i,1) for i in range(500)]==before
   if extra:
    for n,(dx,dz) in enumerate([(-1904,-1904),(0,-3808)],1):
     _,ptr,rr,vv=draws[n];assert ptr==BUF+n*size
     def u16(arr,k):return arr[k]|arr[k+1]<<8
     for off,delta in [(0,dx),(2,0),(4,dz),(6,0)]:assert u16(rr,off)==(u16(root,off)+delta)&65535
     for j in range(18):
      for off,delta in [(0,dx),(2,0),(4,dz),(6,0)]:assert u16(vv,j*8+off)==(u16(snap,j*8+off)+delta)&65535
   assert c.r[sp]==0x30000
 # verify packet writes from both native init branches: 36-byte quads, two banks; max write <= allocation.
 for frame in (0,1):
  for segment in range(cap):
   begin=frame*bank+segment*36;assert begin+36<=size
 # stock rollback includes all new code and compact-layout instructions.
 new=row(p);assert len(m(new))==len(new)
 for a,v,g in new:assert g is None
 undo=[(a,orig(a),None) for a,_,_ in new]
 return new,undo,total,size
if __name__=='__main__':
 allundo={}
 for cap,name in [(10,'Full_Capacity'),(8,'Tight_Capacity')]:
  new,undo,total,size=generate(cap)
  out(f'GS_100_Complete_WW3_V15_{name}.txt',base+new)
  for a,v,g in undo:allundo[a]=(a,v,g)
  print(name,'new writes',len(new),'complete',len(base)+len(new),'per rope packet',total,'saving vs old full',36*(500+1072)-12*(500+total))
 out('GS_Rollback_WW3_V15_to_V14_Reduced.txt',list(allundo.values()))
 sm=m(stock)
 for a,v,g in allundo.values():
  if a in sm:assert sm[a]==(v,g)
 out('GS_Restore_Stock_WW3_V15.txt',stock+[x for x in allundo.values() if x[0] not in sm])
