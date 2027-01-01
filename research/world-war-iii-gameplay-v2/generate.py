from d import *
from cpu import CPU
import csv
from pathlib import Path
BASE1=0x80042414; BASE2=0x8003B99C; HOOK=0x800C630C
def I(op,rt,rs,n):return op<<26|rs<<21|rt<<16|(n&65535)
def R(fn,rd,rs,rt):return rs<<21|rt<<16|rd<<11|fn
def J(op,addr):return op<<26|((addr>>2)&0x3ffffff)
Z,V,A,T,U,S,Q,X,Y,P,L=0,2,4,8,9,16,17,18,19,29,31
def build(w):
 p={}; labels={}; fix=[]
 def emit(n):
  nonlocal pc
  p[pc]=n;pc+=4
 def imm(op,rt,rs,n):emit(I(op,rt,rs,n))
 def reg(fn,rd,rs,rt=0):emit(R(fn,rd,rs,rt))
 def b(op,rs,rt,target):
  fix.append((pc,op,rs,rt,target));emit(0)
 def label(n):labels[n]=pc
 def call(addr):emit(J(3,addr))
 pc=BASE1
 imm(9,P,P,-0x150)
 for r,o in [(L,0x14c),(S,0x148),(Q,0x144),(X,0x140),(Y,0x13c)]:imm(43,r,P,o)
 call(0x800CDA94);reg(33,S,A)
 reg(33,Q,V)
 imm(15,T,Z,0x800A);imm(36,T,T,-0x3b85);imm(9,U,Z,13)
 b(5,T,U,'exit');imm(35,T,S,0x68)
 imm(9,U,Z,2);b(5,T,U,'exit');imm(9,X,Z,w)
 imm(9,Y,Z,w);call(BASE2);emit(0)
 b(5,V,Z,'exit');imm(9,X,Z,0)
 call(BASE2);imm(9,Y,Z,2*w)
 label('exit');reg(33,V,Q)
 for r,o in [(L,0x14c),(S,0x148),(Q,0x144),(X,0x140),(Y,0x13c)]:imm(35,r,P,o)
 reg(8,0,L);imm(9,P,P,0x150)
 assert pc<=0x80042530
 pc=BASE2
 imm(43,L,P,0x138);imm(9,A,P,0x10)
 for f,g,x,y in [(6,8,X,Y),(12,14,X,Y),(0x10c,0x10e,X,X),(0x110,0x112,Y,Y)]:
  imm(33,T,S,f);imm(33,U,S,g);reg(33,T,T,x);reg(33,U,U,y);imm(41,T,A,f);imm(41,U,A,g)
 call(0x800CFF34);emit(0)
 imm(33,T,P,0x16);imm(33,U,P,0x18);reg(35,T,T,X);reg(35,U,U,Y)
 imm(33,10,S,6);imm(33,11,S,8)
 b(5,T,10,'changed');emit(0)
 b(4,U,11,'done');imm(9,V,Z,0)
 label('changed');imm(41,T,S,6);imm(41,U,S,8);imm(9,Q,Z,1);imm(9,V,Z,1)
 label('done');imm(35,L,P,0x138);emit(0);reg(8,0,L);emit(0)
 assert pc<=0x8003bab4
 for a,op,rs,rt,t in fix:p[a]=I(op,rt,rs,(labels[t]-a-4)//4)
 p[HOOK]=J(3,BASE1)
 return p
ring=list(csv.DictReader(open('ring.csv'))); ww=list(csv.DictReader(open('ww3.csv'))); travel=list(csv.DictReader(open('travel.csv')))
used={int(q['Address'],16) for q in ring+ww+travel}
out=Path('out');out.mkdir(exist_ok=True)
def halves(p):
 return {a+i:(v>>(8*i))&65535 for a,v in p.items() for i in (0,2)}
def code(h):
 lines=[]
 for a,v in sorted(h.items(),key=lambda q:(q[0]>=OBASE,q[0])):
  if a>=OBASE:lines.append('D00B08E0 0006')
  lines.append(f'80{a&0xffffff:06X} {v:04X}')
 return '\n'.join(lines)+'\n'
def baseline(scale):
 p={}
 for row in ring:
  if scale==100:continue
  a=int(row['Address'],16);v=int(row[f'{scale}%'],16);k=a&~3
  p[k]=(p.get(k,word(k))&~(65535<<(8*(a-k))))|(v<<(8*(a-k)))
 return p
audit=[]; total=0
for scale in (100,125,150,200):
 w=1904*scale//100; a=w//2; patch=build(w);h=halves(patch)
 assert not used&h.keys(),used&h.keys()
 undo=halves({k:word(k) for k in patch})
 (out/f'GS_{scale}_WW3_Apron_Collision.txt').write_text(code(h))
 (out/'GS_Restore_WW3_Apron_Collision.txt').write_text(code(undo))
 for k,v in h.items():audit.append([scale,f'{k:08X}',f'{undo[k]:04X}',f'{v:04X}', 'GAME guard' if k>=OBASE else 'resident'])
 p=baseline(scale)|patch
 for rad in (16,35,80):
  for idx,(cx,cz) in enumerate([(-w,-w),(0,-2*w)]):
   for dx,dz in [(1,0),(-1,0),(0,1),(0,-1)]:
    for overlap in (True,False):
     for region,event in [(2,13),(1,13),(3,13),(2,12)]:
      for old in (0,1):
       dist=a+rad+(-5 if overlap else 5); x=cx+dx*dist; z=cz+dz*dist
       c=CPU(p); actor=c.actor(x,z,x,z); c.put(actor+0x68,4,region); c.put(0x8009c47b,1,event)
       for off,v in [(12,x),(14,z),(0x10c,x-rad),(0x10e,x+rad),(0x110,z-rad),(0x112,z+rad)]:c.put(actor+off,2,v)
       before=c.m.copy()
       def stub(c):c.r[2]=old
       result=c.run(BASE1,{0x800CDA94:stub})
       hit=overlap and region==2 and event==13
       assert result==int(hit or old),(scale,idx,dx,dz,overlap,region,event,old,result)
       assert (sx(c.get(actor+6,2)),sx(c.get(actor+8,2)))==(x+(5*dx if hit else 0),z+(5*dz if hit else 0)),(scale,idx,dx,dz,overlap,region,event,old)
       assert all(c.m.get(k,0)==v for k,v in before.items() if k not in range(actor+6,actor+10))
       assert c.r[29]==0x30000 and c.r[31]==c.end
       total+=1
 print(scale,len(h),'writes, verified')
with (out/'Address_Audit.csv').open('w') as f:
 wr=csv.writer(f);wr.writerow(['Scale','Address','Retail','V2','Guard']);wr.writerows(audit)
print('Tests:',total)
