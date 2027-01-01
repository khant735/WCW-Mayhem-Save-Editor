from v6 import *
import re
p,l=build6();expected=halves(p);orig=halves({a:word(a) for a in p})
def decode(path):
 d={}
 for line in Path(path).read_text().splitlines():
  assert re.fullmatch(r'80[0-9A-F]{6} [0-9A-F]{4}',line)
  a,v=map(lambda s:int(s,16),line.split());assert a not in d;d[a]=v
 return d
assert decode('out6/GS_100_WW3_V6_Camera.txt')==expected
assert decode('out6/GS_Restore_WW3_V6_Camera.txt')==orig
print(len(expected),'writes and',len(orig),'restoration halfwords verified; only V5 camera hook overlaps intentionally')
