from d import *
import csv,zipfile,os
Z=zipfile.ZipFile(os.environ.get('V1_AUDIT_ZIP','Mayhem-USA-Ring-Scale-GameShark.zip'))
old={int(r['RAM address'],16) for r in csv.DictReader(Z.read('Address_Audit.csv').decode().splitlines())}
old|={int(r['Address'],16) for r in csv.DictReader(open('v2.csv'))}
G={}
def add(group,ref,fn,addresses):
 for addr in addresses.split():
  a=int('800'+addr,16)
  assert sx(word(a)&65535)==ref,(addr,dis(word(a),a),ref)
  assert a not in old,(addr,'overlap')
  assert word(a)>>26 in (9,10,11)
  assert not any(a in g for g in G.values()),addr
  G.setdefault(group,{})[a]=(ref,fn)
RUN='01_Running_Rope_Transition'
# Keep trigger/rebound insets fixed in world units; preserve movement/rotation and animation.
add(RUN,481,lambda R,A,P:R-279,'B7B18 B7B44 B76BC B77A0')
add(RUN,-480,lambda R,A,P:-(R-280),'B7B30 B7B6C')
add(RUN,601,lambda R,A,P:R-159,'B76EC B77D0')
CLIMB='02_Turnbuckle_Climb_Anchor'
add(CLIMB,696,lambda R,A,P:P-72,'C828C')
add(CLIMB,728,lambda R,A,P:P-40,'C8B80')
CORNER='03_Corner_Interactions_Experimental'
add(CORNER,568,lambda R,A,P:P-200,'C754C C8B58')
add(CORNER,504,lambda R,A,P:P-264,'C7588 C9560')
add(CORNER,760,lambda R,A,P:R,'BB558 BB570')
add(CORNER,-760,lambda R,A,P:-R,'BB55C BB574')
add(CORNER,600,lambda R,A,P:R-160,'BB5B4 BB5CC')
add(CORNER,-600,lambda R,A,P:-(R-160),'BB5B8 BB5D0')
add(CORNER,664,lambda R,A,P:R-96,'C0DA8 C0DC8')
add(CORNER,-664,lambda R,A,P:-(R-96),'C0DA4 C0DC4')
PAIR='04_Paired_Movement_Experimental'
add(PAIR,-679,lambda R,A,P:-(R-80)+1,'D0C18 D0C60 D0E04 D0E24 D0FF4 D1018 D17CC D17F0 D2388 D23A8 D2538 D2558')
add(PAIR,680,lambda R,A,P:R-80,'D0C20 D0C68 D0E0C D0E2C D0FFC D1020 D17D4 D17F8 D2390 D23B0 D2540 D2560')
WHIP='05_Linked_Running_Travel'
add(WHIP,1521,lambda R,A,P:2*R+1,'C729C C72C4')
out=Path('out');out.mkdir(exist_ok=True)
scales=[(100,760,952,768),(125,950,1190,960),(150,1140,1428,1152),(200,1520,1904,1536)]
for pct,R,A,P in scales:
 for name,g in G.items():
  lines=[]
  for a,(ref,f) in sorted(g.items()):
   val=f(R,A,P);assert -32768<=val<=32767
   if pct==100:assert val==ref
   lines.append(f'D00B08E0 0006\n{a:08X} {val&65535:04X}\n')
  (out/f'GS_{pct}_{name}.txt').write_text(''.join(lines))
with (out/'Address_Audit.csv').open('w') as f:
 w=csv.writer(f);w.writerow(['Group','Address','Original instruction','100%','125%','150%','200%','Disassembly'])
 for name,g in G.items():
  for a,(ref,fn) in sorted(g.items()):
   w.writerow([name,f'{a:08X}',f'{word(a):08X}',*[f'{fn(r,b,p)&65535:04X}' for _,r,b,p in scales],dis(word(a),a)])
print({k:len(g) for k,g in G.items()})
