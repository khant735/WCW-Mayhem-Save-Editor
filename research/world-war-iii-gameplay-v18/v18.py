"""Generate and validate WW3 V18 independent diagnostics on USA retail.
Place V17 Tight Complete/Stock, retail SLUS/GAME and V7 d.py/cpu5.py here.
No ROM contents written out, only instruction halfword changes.
"""
from cpu5 import CPU
from d import word, E
from pathlib import Path
from hashlib import sha256
import re
assert sha256(Path('SLUS_009.63').read_bytes()).hexdigest()=='967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a'
base=Path('GS_100_Complete_WW3_V17_Tight_Capacity.txt').read_text()
stock=Path('GS_Restore_Stock_WW3_V17.txt').read_text()
sites=[0x800359B8,0x80035E44,0x80035EDC,0x80036388,0x80036410,0x80036498,0x800364F8,0x800369EC,0x80036DA0]
assert [a for a in range(0x8003574c,0x80037324,4) if word(a)==0x0c00a768]==sites
A={a-4:0x2404FFFF for a in sites}
B={0x800357F0:0x24040001,0x80037218:0x24040001}
for a in sites:
 assert word(a-4)==0x00022403 and word(a+4)==0x2405000b
assert word(0x800357F0)==0x90A4000F and word(0x80037218)==0x9044000F
assert word(0x80029DD8)==0x10820003
# Keep original order and all guards. Code includes whole altered 32-bit instructions.
def lines(p):
 return ''.join(f'{a+i:08X} {(w>>(i*8))&0xffff:04X}\n' for a,w in p.items() for i in (0,2))
def restore(p):return {a:word(a) for a in p}
def addresses(s):return {int(a,16) for a in re.findall(r'^([89A-Fa-f0-9]{8}) [0-9A-Fa-f]{4}$',s,re.M) if a[:2]=='80'}
assert not (addresses(base)|addresses(stock)) & addresses(lines(A|B))
assert not A.keys() & B.keys()
for name,p in [('A_No_Entrance_Music',A),('B_Skip_Entrances',B),('C_Both',A|B)]:
 Path(f'GS_V18_{name}.txt').write_text(lines(p))
 Path(f'GS_Restore_V18_{name}.txt').write_text(lines(restore(p)))
 Path(f'GS_100_Complete_WW3_V18_Tight_{name}.txt').write_text(base.rstrip()+'\n'+lines(p))
Path('GS_Rollback_WW3_V18_to_V17.txt').write_text(lines(restore(A|B)))
Path('GS_Restore_Stock_WW3_V18.txt').write_text(stock.rstrip()+'\n'+lines(restore(A|B)))
# Verify native playback wrapper receives -1 from every callsite.
checks=0
def nop(c): pass
for a in sites:
 for track in [-1,0,1,7,16,22,25,32767,-32768]:
  for patched in (False,True):
   c=CPU(A if patched else {})
   c.r[2]=(track<<16)&0xffffffff
   hit=[]
   def snd(c):
    hit.append(c.r[4]); assert c.r[5]==11
   c.run(a-4,{0x80029DA0:snd},stop=a+8)
   expected=-1 if patched else track
   assert hit==[expected&0xffffffff]
   c=CPU({});c.r[4]=expected&0xffffffff;c.r[5]=11
   loads=[];stops=[]
   def stop(c):stops.append(1)
   def load(c):loads.append((c.r[4],c.r[5]))
   c.run(0x80029DA0,{0x80015610:nop,0x800491D8:stop,0x8004900C:load})
   assert stops==[1]
   assert loads==([] if expected==-1 else [(expected&0xffffffff,11)])
   checks+=1
print('Entrance callsite and native stop/no-playback tests:',checks)
# Gate begins after native setup; preserve flags and branch delay slots.
n=0
for flag in range(256):
 for changed in (False,True):
  c=CPU(B if changed else {})
  c.r[5]=0x8009C460;c.r[3]=0x8009D138
  c.put(0x8009C46F,1,flag);c.put(0x8009D150,4,0x102)
  c.run(0x800357F0,stop=(0x80035818,0x80037214))
  skip=bool(flag or changed)
  assert c.last_pc==(0x80037214 if skip else 0x80035818)
  assert c.get(0x30000+0x7c,4)==int(skip)
  assert c.get(0x8009D150,4)==0x182
  assert c.get(0x8009C46F,1)==flag
  c=CPU(B if changed else {});c.r[2]=0x800A0000;c.put(0x8009C46F,1,flag)
  c.run(0x80037214,stop=(0x80037228,0x800372A4))
  assert c.last_pc==(0x80037228 if skip else 0x800372A4)
  assert c.get(0x8009C483,1)==1 and c.get(0x8009C46F,1)==flag
  n+=1
print('Native skip entry/cleanup branch pairs:',n)
# Native stream stop resets state and handle, but preserves shared work context and buffer.
for h in [0,1,9,0xffffffff]:
 c=CPU({});c.put(0x8009D570,4,h);c.put(0x8009D574,4,0x80105388);c.put(0x8008E6F8,4,13);c.put(0x8008E6FC,4,1)
 hit=[]
 def stop(c):hit.append(c.r[4])
 c.run(0x800491D8,{0x800780DC:stop})
 assert hit==[h] and c.get(0x8009D570,4)==h and c.get(0x8009D574,4)==0x80105388
 assert c.get(0x8008E6F8,4)==0xffffffff and c.get(0x8008E6FC,4)==0
print('Native stop state tests: 4 (low-level audio stop intercepted)')
print('New unique 16-bit writes: A',len(A)*2,'B',len(B)*2,'combined',len(A|B)*2)
print('No V17 overlap; all restorations from original executable; original guards unchanged.')
