from d import *
from cpu3 import CPU
import csv
from pathlib import Path
def I(op,rt,rs,n):return op<<26|rs<<21|rt<<16|(n&65535)
def R(fn,rd,rs,rt):return rs<<21|rt<<16|rd<<11|fn
def J(op,addr):return op<<26|((addr>>2)&0x3ffffff)
# registers
Z,V,N,A,B,C,D,T,U,H,K,M,F,G,E1,E2,S,Q,X,Y,L1,L2,L3,L4,T8,T9,SP,RA=0,2,3,4,5,6,7,8,9,10,11,12,13,14,15,24,16,17,18,19,20,21,22,23,24,25,29,31
# wrapper sites and native targets
groups={
 0x800BA1D8:[0x800BA550],0x800B7A18:[0x800BA560],
 0x800CF7D8:[0x800C23C4,0x800C8AC0],0x800CF444:[0x800C23F4,0x800C66BC],
 0x800CD79C:[0x800C62A8],0x800B7B9C:[0x800B846C,0x800C23DC],
 0x800B71B8:[0x800C85B4,0x800C86FC,0x800C8864,0x800C8A38],
 0x800B7134:[0x800C88B0,0x800C8A5C],
 0x800B7D28:[0x800C8598,0x800C86E8,0x800C8880,0x800C88A4,0x800C8A44],
 0x800D00B0:[0x800C63AC],
 0x800D04B0:[0x800B8400],
}
def build(scale):
 w=1904*scale//100;a=w//2;r=760*scale//100
 p={};labels={};fix=[];pc=0x80058780
 def emit(x):
  nonlocal pc
  assert pc not in p
  p[pc]=x;pc+=4
 def i(op,rt,rs,n):emit(I(op,rt,rs,n))
 def rr(fn,rd,rs,rt=0):emit(R(fn,rd,rs,rt))
 def mov(rd,rs):rr(33,rd,rs)
 def b(op,rs,rt,t):fix.append((pc,op,rs,rt,t));emit(0)
 def lab(n):labels[n]=pc
 def j(t,link=False):fix.append((pc,3 if link else 2,0,0,t));emit(0)
 def nop():emit(0)
 def loadaddr(reg,addr):i(15,reg,0,addr>>16);i(13,reg,reg,addr&65535)
 lab('wrapper')
 i(9,SP,SP,-0x50)
 for reg,o in [(RA,0x4c),(S,0x48),(Q,0x44),(X,0x40),(Y,0x3c),(L1,0x38),(L2,0x34),(L3,0x30),(L4,0x2c)]:i(43,reg,SP,o)
 mov(S,A);mov(L1,T9);mov(L2,B);mov(L3,C);mov(L4,D)
 i(33,T,S,6);i(33,U,S,8);j('select',True);nop()
 mov(X,V);mov(Y,N)
 # if not translated, run original directly
 rr(37,T,X,Y);b(4,T,0,'invoke');nop()
 # running world outer boundary first, only region 2
 loadaddr(T,0x800D04B0);b(5,L1,T,'local');i(35,U,S,0x68)
 i(9,T,0,2);b(5,U,T,'local');nop()
 # skip extra pass for inactive actor or non-main floor
 i(36,T,S,0x82);i(35,U,S,0x6c);b(4,T,0,'invoke');nop()
 b(4,U,0,'runworld');i(9,T,0,2);b(5,U,T,'invoke');nop()
 lab('runworld')
 mov(A,S);mov(B,L2);mov(C,L3);mov(D,L4);rr(9,RA,L1);nop()
 b(5,V,0,'finish');nop()
 loadaddr(L1,0x8001825C) # running native tail trampoline
 lab('local')
 mov(A,S);mov(B,X);j('shift',True);mov(C,Y)
 mov(A,S);mov(B,L2);mov(C,L3);rr(9,RA,L1);mov(D,L4)
 mov(Q,V)
 # translate back, retain result
 mov(A,S);rr(35,B,0,X);j('shift',True);rr(35,C,0,Y)
 j('finish');mov(V,Q)
 lab('invoke')
 mov(A,S);mov(B,L2);mov(C,L3);rr(9,RA,L1);mov(D,L4)
 lab('finish')
 for reg,o in [(RA,0x4c),(S,0x48),(Q,0x44),(X,0x40),(Y,0x3c),(L1,0x38),(L2,0x34),(L3,0x30),(L4,0x2c)]:i(35,reg,SP,o)
 rr(8,0,RA);i(9,SP,SP,0x50)
 # nearest center, t0/t1 world input -> v0/v1 positive offset
 lab('select')
 i(15,H,0,0x800a);i(36,H,H,-0x3b85);i(9,K,0,13);b(5,H,K,'zero');nop()
 i(9,H,0,-w);rr(42,K,U,H);b(5,K,0,'lower');rr(33,M,T,U)
 rr(42,K,M,H);b(4,K,0,'zero');nop();j('middle');nop()
 lab('lower');rr(35,M,T,U);i(10,K,M,w);b(5,K,0,'middle');nop()
 i(9,V,0,0);rr(8,0,RA);i(9,N,0,2*w)
 lab('middle');i(9,V,0,w);rr(8,0,RA);i(9,N,0,w)
 lab('zero');i(9,V,0,0);rr(8,0,RA);i(9,N,0,0)
 for native,sites in groups.items():
  lab(f'stub{native:X}');loadaddr(T9,native);j('wrapper');nop()
 assert pc<=0x80058A38,hex(pc)
 # second cave: native tail trampoline, transformation, projected classifier, side orientation
 pc=0x8001825C
 i(9,SP,SP,-24);i(43,S,SP,16);i(43,RA,SP,20);j(0x800D0800);mov(S,A)
 lab('shift')
 for f,g,x,y in [(6,8,B,C),(12,14,B,C),(0x1e,0x20,B,C),(0x22,0x24,B,C),(0x10c,0x10e,B,B),(0x110,0x112,C,C)]:
  i(33,T,A,f);i(33,U,A,g);rr(33,T,T,x);rr(33,U,U,y);i(41,T,A,f);i(41,U,A,g)
 rr(8,0,RA);nop()
 # preserve s2/s1 world coords; select on projected position instead
 lab('classify')
 # s2,s1 computed by original add operations supplied at hook+delay
 # use a leaf selector via temporary ra saved in t8; selector only t0..t4
 mov(T8,RA);mov(T,X);j('select',True);mov(U,Q)
 mov(RA,T8);rr(33,T,X,V);rr(33,U,Q,N)
 # classification square [-R,R] or [-A,A]
 i(9,H,T,r);i(11,H,H,2*r+1);b(4,H,0,'apron');i(9,H,U,r)
 i(11,H,H,2*r+1);b(4,H,0,'apron');i(9,V,0,1)
 j(0x800CC418);nop()
 lab('apron');i(9,H,T,a);i(11,H,H,2*a+1);b(4,H,0,'floor');i(9,H,U,a)
 i(11,H,H,2*a+1);b(4,H,0,'floor');i(9,V,0,3)
 j(0x800CC418);nop()
 lab('floor');j(0x800CC418);i(9,V,0,2)
 # orientation helper called with actor a0, returns original expected local a1=x a0=z
 lab('orient')
 mov(T8,RA);i(33,T,A,6);i(33,U,A,8);j('select',True);nop()
 # select does not preserve T/U? reads only; yes.
 rr(33,B,T,V);rr(8,0,T8);rr(33,A,U,N)
 assert pc<=0x8001848C,hex(pc)
 # hook classifier using j; must calculate s2 AND s1 before jumping: insert one in delay, compute other at entry using a0,v0
 # original s2=a1+v1, s1=a0+v0; calculate s1 first in delay then s2 in extra trampoline
 lab('class_entry');rr(33,X,B,N);j('classify');nop()
 assert pc<=0x8001848C
 for addr,op,rs,rt,t in fix:
  dest=labels[t] if isinstance(t,str) else t
  p[addr]=J(op,dest) if op in (2,3) else I(op,rt,rs,(dest-addr-4)//4)
 for native,sites in groups.items():
  for addr in sites:
   assert word(addr)==J(3,native),(hex(addr),hex(word(addr)))
   p[addr]=J(3,labels[f'stub{native:X}'])
 p[0x800CC3C4]=J(2,labels['class_entry']);p[0x800CC3C8]=R(33,Q,A,V)
 for addr in (0x800C8660,0x800C87D4):
  assert word(addr)==I(33,B,S,6) and word(addr+4)==I(33,A,S,8)
  p[addr]=J(3,labels['orient']);p[addr+4]=R(33,A,S,0)
 return p,labels

def halves(p):return {a+i:(v>>(8*i))&65535 for a,v in p.items() for i in (0,2)}
def code(h):
 lines=[]
 for a,v in sorted(h.items()):
  if a>=OBASE:lines.append('D00B08E0 0006')
  lines.append(f'80{a&0xffffff:06X} {v:04X}')
 return '\n'.join(lines)+'\n'
def getbase(scale):
 p={}
 for row in csv.DictReader(open('ring.csv')):
  if scale==100:continue
  a=int(row['Address'],16);v=int(row[f'{scale}%'],16);k=a&~3
  p[k]=(p.get(k,word(k))&~(65535<<(8*(a-k))))|(v<<(8*(a-k)))
 return p
if __name__=='__main__':
 used={int(r['Address'],16) for f in ('ring.csv','ww3.csv','travel.csv','v2.csv') for r in csv.DictReader(open(f))}
 for s in (100,125,150,200):
  p,l=build(s);print(s,len(p),len(halves(p)),hex(max(k for k in p if k<0x80058780)),hex(max(k for k in p if 0x80058780<=k<OBASE)))
  assert not used&halves(p).keys(),[hex(k) for k in used&halves(p).keys()]
