from v4 import *
import re
def parse(path):
 h={};guard=False
 for line in path.read_text().splitlines():
  if line=='D00B08E0 0006':assert not guard;guard=True;continue
  assert re.fullmatch(r'80[0-9A-F]{6} [0-9A-F]{4}',line)
  a,v=[int(i,16) for i in line.split()];assert a not in h;assert guard==(a>=OBASE);guard=False;h[a]=v
 assert not guard
 return h
o=Path('out')
for sc in SCALES:
 p,l,g=build4(sc)
 h=halves(p);merged={}
 for group in ('Exit_Corners','Camera','Ropes','Complete'):
  q=active(p,g,group)
  hp=parse(o/f'GS_{sc}_WW3_V4_{group}.txt')
  rp=parse(o/f'GS_Restore_WW3_V4_{group}.txt')
  assert hp==halves(q) and rp==halves({a:word(a) for a in q}) and hp.keys()==rp.keys()
  assert all(rp[a]==(word(a&~3)>>(8*(a&2)))&65535 for a in rp)
  if group!='Complete':assert not merged.keys()&hp.keys();merged.update(hp)
  else:assert merged==hp
 print(sc,'all groups, guard pairing, exact restoration and merged address set PASS')
print('No binary content distributed.')
