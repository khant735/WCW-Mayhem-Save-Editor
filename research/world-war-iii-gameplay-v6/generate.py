from v5 import *
PRESETS=(2,3,12,14,15,36,42,50)
def build6():
 p={};labels={};fix=[];pc=0x8006CD3C
 def emit(w):
  nonlocal pc
  assert pc not in p;p[pc]=w;pc+=4
 def i(op,rt,rs,n):emit(I(op,rt,rs,n))
 def rr(fn,rd,rs,rt=0):emit(R(fn,rd,rs,rt))
 def mov(rd,rs):rr(33,rd,rs)
 def b(op,rs,rt,t):fix.append((pc,op,rs,rt,t));emit(0)
 def lab(n):labels[n]=pc
 def j(t,link=False):fix.append((pc,3 if link else 2,0,0,t));emit(0)
 def nop():emit(0)
 def addr(reg,a):i(15,reg,0,a>>16);i(13,reg,reg,a&65535)
 # eligibility: a0-a3 untouched; v0 0=stock,1=same extra ring,2=split.
 # s6 is native camera evaluator destination (ordinary buffer only).
 lab('eligibility')
 addr(H,0x80099E0C);b(5,L3,H,'no');nop() # s6=22=L3
 i(15,H,0,0x800a);i(36,K,H,-0x3b85);i(9,M,0,13);b(5,K,M,'no');i(36,K,H,-0x3b88)
 i(9,M,0,2);b(5,K,M,'no');i(36,K,H,-0x620e)
 for preset in PRESETS:
  i(9,M,0,preset);b(4,K,M,'preset');nop()
 j('no');nop()
 lab('preset')
 # both rendered objects must be present, and actor slots active.
 i(35,K,H,-0x3c30);i(35,M,H,-0x3c2c);nop()
 b(4,K,0,'no');nop();b(4,M,0,'no');nop()
 addr(H,0x801099A8)
 i(36,K,H,0xa7);i(36,M,H,0xa8);nop();rr(37,K,K,M);b(5,K,0,'no');nop()
 i(36,K,H,0x247);i(36,M,H,0x248);nop();rr(37,K,K,M);b(5,K,0,'no');nop()
 # selector leaves t5,t6,t7,t8 and args untouched
 mov(T8,RA);i(33,T,H,6);i(33,U,H,8);j(0x800588C4,True);nop();mov(F,V);mov(G,N)
 addr(H,0x80109B48);i(33,T,H,6);i(33,U,H,8);j(0x800588C4,True);nop();mov(RA,T8)
 b(5,V,F,'split');nop();b(5,N,G,'split');nop();rr(37,H,V,N);b(4,H,0,'no');nop()
 rr(8,0,RA);i(9,V,0,1)
 lab('split');rr(8,0,RA);i(9,V,0,2)
 lab('no');rr(8,0,RA);mov(V,0)
 assert pc<=0x8006CEE0,hex(pc)
 pc=0x80079D40
 # Decoder: original record, then convert fixed X/Z to native target-relative type1/source2.
 lab('decode');i(9,SP,SP,-32);i(43,RA,SP,28);i(43,S,SP,24);j(0x80016B8C,True);mov(S,B)
 j('eligibility',True);nop();b(4,V,0,'decoded');nop()
 i(35,T,S,4);i(35,U,S,52);nop();rr(37,H,T,U);b(5,H,0,'decoded');i(9,H,0,0x201)
 i(43,H,S,4);i(43,H,S,52)
 lab('decoded');i(35,RA,SP,28);i(35,S,SP,24);rr(8,0,RA);i(9,SP,SP,32)
 # Focus mode2 only: normal same-ring native focus; split follows player1 with representative span.
 lab('focus');i(9,H,0,2);b(5,A,H,'stock');nop()
 i(9,SP,SP,-24);i(43,RA,SP,20);j('eligibility',True);nop();i(9,H,0,2)
 b(5,V,H,'focusstock');nop()
 j(0x80016DCC,True);mov(A,0);i(15,V,0,4);i(35,RA,SP,20);nop();rr(8,0,RA);i(9,SP,SP,24)
 lab('focusstock');i(35,RA,SP,20);nop();i(9,SP,SP,24)
 lab('stock');j(0x80017148);nop()
 assert pc<=0x80079E34,hex(pc)
 for a,op,rs,rt,t in fix:
  dest=labels[t] if isinstance(t,str) else t
  p[a]=J(op,dest) if op in (2,3) else I(op,rt,rs,(dest-a-4)//4)
 for a,t,old in [(0x80018A18,'decode',0x80016B8C),(0x80017E54,'focus',0x80017148),(0x80017EF4,'focus',0x80017148),(0x80018C5C,'focus',0x80017148)]:
  assert word(a)==J(3,old)
  p[a]=J(3,labels[t])
 return p,labels
def generate():
 p,l=build6();out=Path('out6');out.mkdir(exist_ok=True)
 used={int(r['Address'],16) for f in ('ring.csv','ww3.csv','travel.csv','v2.csv','v3.csv','v4.csv','v5.csv') for r in csv.DictReader(open(f))}
 assert used&halves(p).keys()=={0x80018A18,0x80018A1A}
 h=halves(p);restore=halves({a:word(a) for a in p})
 (out/'GS_100_WW3_V6_Camera.txt').write_text(code(h))
 (out/'GS_Restore_WW3_V6_Camera.txt').write_text(code(restore))
 with (out/'Address_Audit.csv').open('w') as f:
  w=csv.writer(f);w.writerow(['Address','Retail','V6','Original binary','File offset'])
  for a,v in sorted(h.items()):w.writerow([f'{a:08X}',f'{restore[a]:04X}',f'{v:04X}','SLUS_009.63',f'{a-BASE+0x800:X}'])
 print(len(h),'writes',l)
if __name__=='__main__':generate()
