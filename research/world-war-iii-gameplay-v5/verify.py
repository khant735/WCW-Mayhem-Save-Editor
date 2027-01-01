from v5 import *
import re
def decode(path):
 out={};guard=False
 for line in path.read_text().splitlines():
  if line=='D00B08E0 0006':assert not guard;guard=True;continue
  assert re.fullmatch(r'80[0-9A-F]{6} [0-9A-F]{4}',line)
  a,v=map(lambda z:int(z,16),line.split())
  assert a not in out and guard==(a>=OBASE);guard=False;out[a]=v
 assert not guard
 return out
n=0
for scale in SCALES:
 p,l,g=build5(scale);out=Path('out5')
 for group in ('Camera','Dive_Corners','Landing','Complete'):
  exp=halves({a:w for a,w in p.items() if g[a]==group or (group=='Complete' and g[a]!='Landing')})
  a=decode(out/f'GS_{scale}_WW3_V5_{group}.txt');b=decode(out/f'GS_Restore_WW3_V5_{group}.txt')
  assert a==exp and a.keys()==b.keys()
  for k in b:assert b[k]==(word(k&~3)>>(8*(k&2)))&65535;n+=1
print(n,'guarded halfword/restoration checks passed')
