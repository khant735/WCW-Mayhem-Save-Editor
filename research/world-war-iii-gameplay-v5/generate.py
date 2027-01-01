from v4 import *
def build5(scale):
 p={};labels={};fix=[];groups={};group='Camera';pc=0x8004F3EC
 def emit(w):
  nonlocal pc
  assert pc not in p
  p[pc]=w;groups[pc]=group;pc+=4
 def i(op,rt,rs,n):emit(I(op,rt,rs,n))
 def rr(fn,rd,rs,rt=0):emit(R(fn,rd,rs,rt))
 def mov(rd,rs):rr(33,rd,rs)
 def b(op,rs,rt,t):fix.append((pc,op,rs,rt,t));emit(0)
 def lab(n):labels[n]=pc
 def j(t,link=False):fix.append((pc,3 if link else 2,0,0,t));emit(0)
 def nop():emit(0)
 def addr(reg,a):i(15,reg,0,a>>16);i(13,reg,reg,a&65535)
 def stub(name,target):
  lab(name);addr(T9,target);j(0x80058780);nop()
 def hook(a,name,native=None,op=3):
  if native is not None:assert word(a)==J(3,native),(hex(a),hex(word(a)))
  assert a not in p;p[a]=J(op,labels[name] if isinstance(name,str) else name);groups[a]=group
 lab('camera')
 i(9,SP,SP,-40)
 for r,o in [(RA,36),(S,32),(Q,28),(X,24),(Y,20)]:i(43,r,SP,o)
 mov(S,A);j(0x80016B8C,True);mov(Q,B)
 i(15,H,0,0x800a);i(36,K,H,-0x3b85);i(9,M,0,13);b(5,K,M,'done');i(36,K,H,-0x3b88)
 i(9,M,0,2);b(5,K,M,'done');nop()
 for preset in [2,3,14,15,36]:
  i(9,H,0,preset);b(4,S,H,'preset');nop()
 j('done');nop()
 lab('preset')
 addr(H,0x801099A8);i(33,T,H,6);i(33,U,H,8);j(0x800588C4,True);nop()
 mov(X,V);mov(Y,N);rr(37,H,X,Y);b(4,H,0,'done');nop()
 addr(H,0x80109B48);i(33,T,H,6);i(33,U,H,8);j(0x800588C4,True);nop()
 b(5,V,X,'done');nop();b(5,N,Y,'done');nop()
 # Only translate fixed position channels, not dynamic fields.
 i(35,T,Q,4);i(35,U,Q,52);nop();rr(37,H,T,U);b(5,H,0,'done');nop()
 i(35,T,Q,0);i(35,U,Q,48);emit(V<<16|V<<11|9<<6);emit(N<<16|N<<11|9<<6)
 rr(35,T,T,V);rr(35,U,U,N);i(43,T,Q,0);i(43,U,Q,48)
 lab('done')
 for r,o in [(RA,36),(S,32),(Q,28),(X,24),(Y,20)]:i(35,r,SP,o)
 rr(8,0,RA);i(9,SP,SP,40)
 assert pc<=0x8004F51C,hex(pc)
 hook(0x80018A18,'camera',0x80016B8C)
 group='Dive_Corners';pc=0x8006D6E8
 for name,target,sites in [('input',0x800B69C8,[0x800C83FC]),('inward',0x800B70DC,[0x800C9640]),('side',0x800B72D8,[0x800C2C60,0x800C399C,0x800C9BB4]),('distance',0x800B73CC,[0x800BC704,0x800C76E0])]:
  stub(name,target)
  for a in sites:hook(a,name,target)
 lab('cpu_face');i(35,T,A,0x17c);nop();b(4,T,0,'fallback');nop();i(36,T,T,0xa8);nop();b(5,T,0,'fallback');nop();j(0x800B6E58);nop()
 lab('fallback');j(0x8002102C);nop()
 hook(0x800C845C,'cpu_face',0x800B6E58)
 hook(0x800B7244,0x8002102C,0x800B6E58)
 # Separate landing module, since native apron table does not appear scaled.
 group='Landing'
 lab('inner_tail');emit(word(0x800CFF34));j(0x800CFF3C);emit(word(0x800CFF38))
 stub('inner',labels['inner_tail']);hook(0x800CFF34,'inner',op=2)
 stub('apron',0x800CFAB8);hook(0x800C63D4,'apron',0x800CFAB8)
 assert pc<=0x8006D818,hex(pc)
 for a,op,rs,rt,t in fix:
  dest=labels[t] if isinstance(t,str) else t
  p[a]=J(op,dest) if op in (2,3) else I(op,rt,rs,(dest-a-4)//4)
 return p,labels,groups

def generate5():
 out=Path('out5');out.mkdir(exist_ok=True)
 used={int(r['Address'],16) for f in ('ring.csv','ww3.csv','travel.csv','v2.csv','v3.csv','v4.csv') for r in csv.DictReader(open(f))}
 with (out/'Address_Audit.csv').open('w') as f:
  writer=csv.writer(f);writer.writerow(['Scale','Group','Address','Retail','V5','Guard','Original binary','File offset'])
  for scale in SCALES:
   p,l,g=build5(scale);h=halves(p);assert not used&h.keys(),[hex(k) for k in used&h.keys()]
   for a,v in sorted(h.items()):
    old=(word(a&~3)>>(8*(a&2)))&65535
    writer.writerow([scale,g[a&~3],f'{a:08X}',f'{old:04X}',f'{v:04X}','GAME.OVR' if a>=OBASE else 'resident','GAME.OVR' if a>=OBASE else 'SLUS_009.63',f'{a-OBASE if a>=OBASE else a-BASE+0x800:X}'])
   for group in ('Camera','Dive_Corners','Landing','Complete'):
    # landing optional; Complete = camera + dive only.
    q={a:w for a,w in p.items() if g[a]==group or (group=='Complete' and g[a]!='Landing')};h=halves(q);restore=halves({a:word(a) for a in q})
    (out/f'GS_{scale}_WW3_V5_{group}.txt').write_text(code(h))
    rp=out/f'GS_Restore_WW3_V5_{group}.txt'
    if rp.exists():assert rp.read_text()==code(restore)
    rp.write_text(code(restore));print(scale,group,len(h))
if __name__=='__main__':generate5()
