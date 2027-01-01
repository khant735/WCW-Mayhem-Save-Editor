from generate import *
def read(n):return Path(n).read_text().strip()+'\n'
def blocks(s):
 h={};guard=None
 for l in s.strip().splitlines():
  a,v=(int(x,16) for x in l.split())
  if a==0xD00B08E0:assert guard is None and v==6;guard=l;continue
  assert a not in h and (guard is not None)==(a>=OBASE)
  h[a]=(v,guard);guard=None
 assert guard is None
 return h
base=read('GS_100_Complete_WW3_V7_Diagnostic.txt')
oldhud=read('GS_WW3_V7_HUD.txt')
undo=read('GS_Restore_Stock_From_100_Complete_WW3_V7_Diagnostic.txt')
oldhudundo=read('GS_Restore_WW3_V7_HUD.txt')
assert base.endswith(oldhud) and undo.startswith(oldhudundo)
base=base[:-len(oldhud)]+read('GS_WW3_V8_HUD.txt')
undo=read('GS_Restore_WW3_V8_HUD.txt')+undo[len(oldhudundo):]
full=base+read('GS_WW3_V8_Camera.txt')
fullundo=read('GS_Restore_WW3_V8_Camera.txt')+undo
for name,c,r in [('HUD_Only',base,undo),('Camera',full,fullundo)]:
 f=f'GS_100_Complete_WW3_V8_{name}.txt';u=f'GS_Restore_Stock_From_100_Complete_WW3_V8_{name}.txt'
 Path(f).write_text(c);Path(u).write_text(r)
 F=blocks(c);R=blocks(r)
 assert F.keys()==R.keys()
 assert all(F[a][1]==R[a][1] and R[a][0]==(word(a&~3)>>(8*(a&2))&65535) for a in F)
 assert F.keys()==(old.keys()|hud.keys()|(cam.keys() if name=='Camera' else set()))
 print(f,len(F),'writes',len(c.splitlines())-len(F),'guards',len(c.splitlines()),'lines; restoration verified against retail')
