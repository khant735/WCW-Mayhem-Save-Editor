from pathlib import Path
import base as d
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
