from v3 import *
import v3, hashlib
SCALES=(100,125,150,200)
def build4(scale):
 p={};label={};fix=[];groups={};group='Exit_Corners';pc=0x80020F88
 def emit(w):
  nonlocal pc
  assert pc not in p
  p[pc]=w;groups[pc]=group;pc+=4
 def i(op,rt,rs,n):emit(I(op,rt,rs,n))
 def rr(fn,rd,rs,rt=0):emit(R(fn,rd,rs,rt))
 def mov(rd,rs):rr(33,rd,rs)
 def b(op,rs,rt,t):fix.append((pc,op,rs,rt,t));emit(0)
 def lab(n):label[n]=pc
 def j(t,link=False):fix.append((pc,3 if link else 2,0,0,t));emit(0)
 def nop():emit(0)
 def addr(reg,a):i(15,reg,0,a>>16);i(13,reg,reg,a&65535)
 def select(actor):
  mov(T8,RA);i(33,T,actor,6);i(33,U,actor,8);j(0x800588C4,True);nop();mov(RA,T8)
 def local():
  rr(33,T,T,V);rr(33,U,U,N)
 def anchor(mag,offset,reg,cont=None):
  # v0/v1 are centre offsets; t0,t1 local sign. Native >0 vs <=0.
  b(7,T,0,'xp'+str(pc));i(9,H,0,mag); t='xp'+str(pc-8);i(9,H,0,-mag);lab(t)
  rr(35,H,H,V);i(41,H,reg,offset)
  b(7,U,0,'zp'+str(pc));i(9,H,0,mag);t='zp'+str(pc-8);i(9,H,0,-mag);lab(t)
  rr(35,H,H,N);i(41,H,reg,offset+2)
  if cont:j(cont);nop()
  else:rr(8,0,RA);mov(V,H)
 def stub(name,target):
  lab(name);addr(T9,target);j(0x80058780);nop()
 def hook(a,target,op=3):
  assert a not in p
  p[a]=J(op,label[target]);groups[a]=group
 # projected animation-12 landing test
 lab('landing');mov(T8,RA);mov(T,X);j(0x800588C4,True);mov(U,Q);mov(RA,T8);local()
 a=952*scale//100
 i(9,H,T,a);i(11,H,H,2*a+1);b(4,H,0,'outside');i(9,H,U,a)
 i(11,H,H,2*a+1);b(4,H,0,'outside');nop();j(0x800CC488);mov(Y,0)
 lab('outside');j(0x800CC464);nop()
 # corner direction gate after native proximity/input
 lab('direction');select(S);local()
 b(6,T,0,'negx');nop();b(7,U,0,'dirend');i(12,V,A,10);j('dirend');i(12,V,A,6)
 lab('negx');b(7,U,0,'dirend');i(12,V,A,9);i(12,V,A,5)
 lab('dirend');j(0x800BA1A8);nop()
 # native signed turnbuckle root step
 stub('turn',0x800BD994)
 # constant facing point (8,8) -> world target, no actor mutation
 lab('face');select(A);rr(35,B,B,V);j(0x800B6E58);rr(35,C,C,N)
 # destination to corner: for extra rings use actor quadrant, native ring1 behavior unchanged
 assert pc<=0x8002111C
 pc=0x80029658
 lab('destination');i(15,H,0,0x800a);i(36,H,H,-0x3b85);i(9,K,0,13);b(5,H,K,'deststock');nop()
 select(A);local();mov(F,V);mov(G,N);mov(15,T);mov(T9,U)
 i(35,H,A,0x17c);nop();b(4,H,0,'owncorner');nop()
 mov(T8,RA);i(33,T,H,6);i(33,U,H,8);j(0x800588C4,True);nop();mov(RA,T8)
 b(5,V,F,'owncorner');nop();b(5,N,G,'owncorner');nop();local();j('cornerwrite');nop()
 lab('owncorner');mov(T,15);mov(U,T9);mov(V,F);mov(N,G)
 lab('cornerwrite')
 anchor(712*scale//100,0x22,A)
 lab('deststock');j(0x800BDED0);nop()
 assert pc<=0x80029790,hex(pc)
 # saved root for corner states: only extra ring changes, stock ring 1 remains native
 pc=0x80061494
 for name,mag,orig,cont in [('saved51',760,0x800BB554,0x800BB57C),('saved50',600,0x800BB5B0,0x800BB5D8)]:
  lab(name);select(S);rr(37,H,V,N);b(4,H,0,name+'stock');nop();local()
  anchor(mag*scale//100,0x1e,S,cont)
  lab(name+'stock');# overwritten branch originally uses signed v1, flag store already executed
  i(33,N,S,6);nop();b(6,N,0,name+'neg');i(9,V,0,mag)
  j(orig+12);nop();lab(name+'neg');j(orig+12);i(9,V,0,-mag)
 assert pc<=0x8006161C,hex(pc)
 for a in [0x800C7550,0x800C758C,0x800C8290,0x800C8B84,0x800C9564]:
  assert word(a)==J(3,0x800BD994);hook(a,'turn')
 for a in [0x800C82CC,0x800C89B4,0x800C8BBC]:
  assert word(a)==J(3,0x800B6E58);hook(a,'face')
 assert word(0x800C81BC)==J(3,0x800BDED0);hook(0x800C81BC,'destination')
 hook(0x800CC434,'landing',2);hook(0x800BA170,'direction',2)
 hook(0x800BB54C,'saved51',2);hook(0x800BB5A8,'saved50',2)
 # camera separately, keep original delay slot and all original target tracking
 group='Camera';pc=0x8005BE9C
 lab('camera');b(5,N,V,'camkeep');nop();i(15,T,0,0x800a);i(36,T,T,-0x3b85);i(9,U,0,13);b(4,T,U,'camkeep');nop()
 j(0x80017B44);nop();lab('camkeep');j(0x800178F8);nop()
 hook(0x800178F0,'camera',2)
 # rope optional. wrapper is per-actor; downstream paired collision has unlocalized second actor.
 group='Ropes';stub('rope',0x800B7A70);stub('nudge',0x800B7D6C)
 # B7570 saves wrapper s2/s3 offsets on its stack; B7A70 does not modify them.
 # Preserve ordinary rebound but suppress unsafe paired state transition in extra rings.
 lab('pairgate');i(35,T,SP,0x18);i(35,U,SP,0x1c);nop();rr(37,T,T,U);b(4,T,0,'pairstock');nop();rr(8,0,RA);mov(V,0)
 lab('pairstock');j(0x800B881C);nop()
 assert word(0x800B78D0)==J(3,0x800B881C);hook(0x800B78D0,'pairgate')
 assert pc<=0x8005BFE0
 for a,t,native in [(0x800B8454,'rope',0x800B7A70),(0x800CA12C,'nudge',0x800B7D6C)]:
  assert word(a)==J(3,native);hook(a,t)
 for a,op,rs,rt,t in fix:
  dest=label[t] if isinstance(t,str) else t
  if op not in (2,3):assert -32768<=(dest-a-4)//4<=32767,(hex(a),hex(dest))
  p[a]=J(op,dest) if op in (2,3) else I(op,rt,rs,(dest-a-4)//4)
 return p,label,groups

def active(p,groups,g):return {a:w for a,w in p.items() if groups[a]==g or g=='Complete'}
def generate():
 out=Path('out');out.mkdir(exist_ok=True)
 used={int(r['Address'],16) for f in ('ring.csv','ww3.csv','travel.csv','v2.csv','v3.csv') for r in csv.DictReader(open(f))}
 with (out/'Address_Audit.csv').open('w') as f:
  writer=csv.writer(f);writer.writerow(['Scale','Group','Address','Retail','V4','Guard','Original binary','File offset'])
  for scale in SCALES:
   p,l,g=build4(scale);h=halves(p);assert not used&h.keys(),[hex(k) for k in used&h.keys()]
   for a,v in sorted(h.items()):
    old=(word(a&~3)>>(8*(a&2)))&65535
    writer.writerow([scale,g[a&~3],f'{a:08X}',f'{old:04X}',f'{v:04X}','GAME.OVR' if a>=OBASE else 'resident','GAME.OVR' if a>=OBASE else 'SLUS_009.63',f'{a-OBASE if a>=OBASE else a-BASE+0x800:X}'])
   for group in ('Exit_Corners','Camera','Ropes','Complete'):
    q=active(p,g,group);h=halves(q);restore=halves({a:word(a) for a in q})
    (out/f'GS_{scale}_WW3_V4_{group}.txt').write_text(code(h))
    rp=out/f'GS_Restore_WW3_V4_{group}.txt'
    if rp.exists():assert rp.read_text()==code(restore)
    rp.write_text(code(restore))
    print(scale,group,len(h))
if __name__=='__main__':generate()
