"""V19: bypass failed bulk speech and wrestler-name loads, with V18 C.
Run with original retail SLUS/GAME, prior V18 C/stock files, V7 d.py/cpu5.py.
"""
from cpu5 import CPU
from d import word
from pathlib import Path
from hashlib import sha256
import re
assert sha256(Path('SLUS_009.63').read_bytes()).hexdigest()=='967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a'
original={0x80034F58:0x00002821,0x80035070:0x10400049,0x80035264:0x10400042,0x80035438:0x10400042,0x80030F74:0x27BDFFC0,0x80030F78:0xAFB10034}
p={0x80034F58:0x10000028,0x80035070:0x10000049,0x80035264:0x10000042,0x80035438:0x10000042,0x80030F74:0x03E00008,0x80030F78:0x00001021}
assert all(word(a)==w for a,w in original.items())
base=Path('GS_100_Complete_WW3_V18_Tight_C_Both.txt').read_text()
stock=Path('GS_Restore_Stock_WW3_V18.txt').read_text()
def lines(d):return ''.join(f'{a+i:08X} {(w>>(8*i))&65535:04X}\n' for a,w in d.items() for i in (0,2))
def addresses(s):return {int(a,16) for a in re.findall(r'^(80[0-9A-Fa-f]{6}) [0-9A-Fa-f]{4}$',s,re.M)}
assert not addresses(lines(p)) & (addresses(base)|addresses(stock))
Path('GS_V19_No_Preloaded_Speech.txt').write_text(lines(p))
Path('GS_Rollback_WW3_V19_to_V18.txt').write_text(lines(original))
Path('GS_100_Complete_WW3_V19_Tight_No_Preloaded_Speech.txt').write_text(base.rstrip()+'\n'+lines(p))
Path('GS_Restore_Stock_WW3_V19.txt').write_text(stock.rstrip()+'\n'+lines(original))
# Native entry init, including old buffer release and all 12 wrestler-name slots.
# Native speech table init remains intact in 800311A0 -> 80030B60.
count=0
for n in range(5):
 for mask in range(16):
  for old in (0,0x80100000):
   c=CPU(p);c.put(0x8008BC58,4,old);c.put(0x8009C478,1,n)
   for i in range(4):
    c.put(0x8009CC7C+2*i,2,0 if mask&(1<<i) else 0xffff)
   c.run(0x80030B60)
   for i in range(268):
    a=0x8009D6A8+12*i
    assert (c.get(a,4),c.get(a+4,4),c.get(a+8,4))==(0xffffffff,0xffffffff,0)
   freed=[]
   def free(c):freed.append(c.r[4])
   c.r[31]=c.end
   c.run(0x80034F0C,{0x80072148:free})
   assert c.get(0x8008BC58,4)==0 and freed==([old] if old else [])
   for i in range(12):assert c.get(0x8009E410+i*4,4)==0xffffffff
   assert c.calls==([0x80072148] if old else [])
   # Native post-entrance and winner initializers keep existing cleanup but skip loads.
   for start in (0x800351C8,0x8003539C):
    c.r[31]=c.end
    c.calls.clear();c.run(start)
    assert not c.calls
   # Entry speech callback gives native no-match result and does not queue.
   for a in (-1,0,1,0x1234):
    c.r[31]=c.end;c.r[4]=a&0xffffffff;c.r[5]=0x1234;c.calls.clear()
    assert c.run(0x80030F74)==0 and not c.calls
   count+=1
print('Verified native initialization, four-slot cleanup/no-load and no-speech callback fixtures:',count)
# Explicit positive existing name IDs still go through original cleanup before skip.
for start,table in ((0x800351C8,0x8009E420),(0x8003539C,0x8009E410)):
 c=CPU(p);c.put(0x8009C478,1,4)
 for i in range(4):c.put(table+4*i,4,2+i)
 calls=[]
 def cleanup(c):calls.append(c.r[4])
 c.run(start,{0x80030CD0:cleanup})
 assert calls==[2,3,4,5]
 assert all(c.get(table+4*i,4)==0xffffffff for i in range(4))
print('Positive stale-name cleanup cases: 2')
print('New halfword writes:',len(p)*2,'; no overlap; original words verified; V18 guards unchanged.')
