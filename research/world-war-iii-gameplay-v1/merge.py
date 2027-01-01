from pathlib import Path
import struct
from collections import OrderedDict
p=Path('.');out=p/'out';E=(p/'SLUS_009.63').read_bytes();G=(p/'GAME.OVR').read_bytes()
def parse(file):
 d=OrderedDict();guard=None
 for line in Path(file).read_text().splitlines():
  if not line.strip():continue
  a,v=(int(x,16) for x in line.split())
  if a==0xD00B08E0:
   assert guard is None and v==6;guard=v;continue
  assert a>>24==0x80 and a not in d,hex(a)
  d[a]=(v,guard);guard=None
 assert guard is None
 return d
def stock(a):
 if a>=0x800B08E0:return struct.unpack_from('<H',G,a-0x800B08E0)[0]
 return struct.unpack_from('<H',E,a-0x80010000+2048)[0]
def emit(d):return ''.join(('D00B08E0 0006\n' if g else '')+f'{a:08X} {v:04X}\n' for a,(v,g) in d.items())
def apply(data,base,d):
 b=bytearray(data)
 for a,(v,g) in d.items():
  if base<=a<base+len(b) and (bool(g)==(base==0x800B08E0)):struct.pack_into('<H',b,a-base,v)
 return bytes(b)
for s in (100,125,150,200):
 t=parse(out/f'GS_{s}_WW3_Outer_Travel.txt');w=parse(f'ww3_{s}.txt')
 b=parse(f'single_{s}.txt') if s>100 else OrderedDict()
 assert not set(b)&set(w) and not set(t)&set(w)
 both=OrderedDict((a,x) for a,x in b.items() if a not in t);both.update(w);both.update(t)
 assert len(both)==len(b)+len(w)+len(t)-len(set(b)&set(t))
 name=f'GS_{s}_Complete_WW3_V3_Travel.txt';(out/name).write_text(emit(both))
 assert parse(out/name)==both
 # Preserve ordering of original restore groups, append new native instructions absent in prior restores.
 r=parse('restore_ww3.txt')
 if s>100:r.update(parse('restore_single.txt'))
 for a,(_,g) in t.items():
  if a not in r:r[a]=(stock(a),g)
 assert set(r)==set(both)
 assert all(v==stock(a) for a,(v,g) in r.items())
 for data,base in ((E[2048:],0x80010000),(G,0x800B08E0)):
  assert apply(apply(data,base,both),base,r)==data
 (out/f'GS_Restore_Stock_From_{s}_Complete.txt').write_text(emit(r))
 print(s,'combined',len(both),'writes',len(emit(both).splitlines()),'lines, byte-exact original restore')
