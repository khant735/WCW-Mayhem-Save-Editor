from pathlib import Path
import d,struct
from cpu5 import CPU
def orig(a): return (d.word(a&~3)>>(16 if a&2 else 0))&65535
def parse(f):
 r=[];g=None
 for l in Path(f).read_text().splitlines():
  if not l.strip():continue
  a,b=l.split()
  if a.startswith('D'):
   assert g is None;g=l;continue
  assert a.startswith('80');r.append((int(a,16),int(b,16),g));g=None
 assert g is None and len({x[0] for x in r})==len(r)
 return r
def out(f,r):Path(f).write_text(''.join((g+'\n' if g else '')+f'{a:08X} {v:04X}\n' for a,v,g in r))
def maprows(r):return {a:(v,g) for a,v,g in r}
def b(target,pc):return 0x10000000|((target-pc-4)//4&65535)
# Native no-weapon path sets every type to -1 and count zero. Native absent-backstage
# constructor branch sets model ID FF; both callers of transition gate receive false.
W={0x800D3E88:0x00008821,0x800D3E8C:b(0x800D3EC4,0x800D3E8C)}
B={0x8001D360:b(0x8001D53C,0x8001D360),0x800CE888:0x03E00008,0x800CE88C:0x00001021}
assert d.word(0x800D3E88)==0x28420003 and d.word(0x800D3E8C)==0x14400008 and d.word(0x800D3E90)==0xA4608A08
assert d.word(0x8001D360)==0x10400076 and d.word(0x8001D364)==0x240200FF and d.word(0x8001D53C)==0xA202000E
assert d.word(0x800CE888)==0x00803021 and d.word(0x800CE88C)==0x90C200A9
def rows(p):
 return [(a+k,(w>>(k*8))&65535,'D00B08E0 0006' if a>=d.OBASE else None) for a,w in p.items() for k in (0,2) if orig(a+k)!=(w>>(k*8))&65535]
def undo(r):return [(a,orig(a),g) for a,v,g in r]
w=rows(W);bk=rows(B);allr=w+bk
assert not set(maprows(w))&set(maprows(bk))
for name,r in [('A_No_Weapons',w),('B_No_Backstage',bk),('C_No_Weapons_or_Backstage',allr)]:
 out(f'GS_V17_{name}.txt',r)
 out(f'GS_Restore_V17_{name}.txt',undo(r))
for variant in ('Full','Tight'):
 base=parse(f'GS_100_Complete_WW3_V16_{variant}_Capacity.txt')
 assert not set(maprows(base))&set(maprows(allr))
 out(f'GS_100_Complete_WW3_V17_{variant}_Capacity.txt',base+allr)
 assert maprows(parse(f'GS_100_Complete_WW3_V17_{variant}_Capacity.txt'))==maprows(base+allr)
 print(variant,'writes',len(base+allr),'guards',sum(bool(g) for _,_,g in base+allr))
stock=parse('GS_Restore_Stock_WW3_V16.txt')
assert not set(maprows(stock))&set(maprows(allr))
out('GS_Restore_Stock_WW3_V17.txt',stock+undo(allr))
out('GS_Rollback_WW3_V17_to_V16.txt',undo(allr))
print('A/B/C/stock writes',len(w),len(bk),len(allr),len(stock+allr))
# Exercise native initialization, including preserved prologue and epilogue, with every match type.
N=0
for n in range(9):
 for matchrule in range(8):
  c=CPU(W);c.put(0x800D8192,2,n);c.put(0x8009D164,2,matchrule)
  c.put(0x800D8A08,2,4)
  for k in range(4):c.put(0x800FA040+52*k+4,1,k+1)
  saved=[0x12340000+i for i in range(8)]
  c.r[16:24]=saved
  c.run(0x800D3E64)
  assert c.get(0x800D8A08,2)==0
  assert [c.get(0x800FA040+52*k+4,1) for k in range(4)]==[255]*4
  assert c.r[16:24]==saved and c.r[29]==0x30000
  # Native loop conditional at 2118 skips model/entity allocation if type is -1.
  c.r[16]=0x800FA040;c.r[20]=0;c.run(0x800B2118,stop=0x800B21E4)
  assert c.r[16]==0x800FA040+208 and c.r[20]==4
  c.run(0x800B21E4,stop=0x800B2468)
  # zero weapon count: weapon query, nearest, proximity update, per-frame update
  c.r[4]=c.actor(0,0,0,0);c.r[31]=c.end
  assert c.run(0x800D41CC)==0
  c.r[31]=c.end;assert c.run(0x800D43F8)==0
  c.r[31]=c.end;c.run(0x800D42CC)
  c.r[31]=c.end;c.run(0x800D458C)
  N+=1
print('weapon initialize/loader/zero active count paths',N)
# No-backstage branch follows exact native absent-model flow. Test for all 256 rule bytes.
for t in range(256):
 c=CPU(B);c.r[16]=0x8009C460;c.put(0x8009C478,1,t);c.put(c.r[29]+0x38,4,0);c.run(0x8001D354,stop=0x8001D540)
 assert c.get(0x8009C46E,1)==255 and c.get(c.r[29]+0x38,4)==0
# Entrant gate: return false without modifying actor or opponent array for every requested region.
for region in range(256):
 c=CPU(B);actor=c.actor(200,4100,0,0);c.r[5]=region;c.r[31]=c.end
 before=c.m.copy();assert c.run(0x800CE888)==0 and c.m==before
# Native projected collision fallback for region 8 uses the existing region 7 platform.
c=CPU(B);actor=c.actor(0,4100,0,0);c.put(actor+0x68,4,2)
c.r[16]=actor;c.r[17]=0x800D78DA;c.put(0x800D78DA,1,8)
# call gate itself (not stubbed), then native fallback; stop at collision-correction helper.
c.run(0x800CDB18,stop=0x800CDB40)
assert c.r[17]==0x800D78CC and c.r[4]==actor
# Both direct transition calls and both native loading branches remain unchanged in V16.
for variant in ('Full','Tight'):
 base=maprows(parse(f'GS_100_Complete_WW3_V16_{variant}_Capacity.txt'))
 for addr in [0x800CDB28,0x800CE2CC,0x800B2120,0x800D3E90,0x8001D364,0x8001D53C]:
  assert all(addr+k not in base for k in (0,2))
# Current-coordinate route denies region 8 and restores the last accepted X/Z on platform.
c=CPU(B);actor=c.actor(0,4100,0,0);c.r[17]=actor;c.r[16]=8;c.r[18]=7;c.r[19]=6;c.r[20]=0x20000;c.r[4]=actor
c.put(actor+0x6c,4,7);c.put(actor+0x1e,2,123);c.put(actor+0x20,2,3980)
c.run(0x800CE2CC,stop=0x800CE32C)
assert c.get(actor+6,2)==123 and c.get(actor+8,2)==3980 and c.get(0x20000,4)==1
print('256 backstage constructor paths; 256 gate paths; projected/current region 7 fallbacks passed')
# Native model data and texture ownership entries from the earlier dump.
import sys
if len(sys.argv)>1:
 D=Path(sys.argv[1]).read_bytes()
 def u(a):return struct.unpack_from('<I',D,a&0x1fffff)[0]
 def req(a):return u(a-12) if a else 0
 table=u(0x800A2584);a=u(table+14*4)
 assert D[(a+0x1d)&0x1fffff]==0
 assert u(0x8009ADB8)==0
 idx=struct.unpack_from('<H',D,0x9a010)[0]
 mid=struct.unpack_from('<H',D,0x89b38+2*idx)[0]
 assert mid==D[0x9c46e]==162
 bs=req(a)+req(u(a+16))+req(u(a+0x90))
 ws=0
 for i in range(4):
  record=0x800FA040+i*52;obj=u(record);assert obj==u(table+(30+i)*4)
  vals=[req(obj),req(u(obj+16)),req(u(obj+0x90))];ws+=sum(vals)
  print('weapon',i,'type',D[(record+4)&0x1fffff],vals)
 print('backstage model slot',mid,'bytes',bs,'weapons',ws,'total',bs+ws)
 assert (bs,ws)==(22229,7204)
# verify restore halfwords and overlay guards
for a,v,g in allr:
 assert v!=orig(a)
 assert g==('D00B08E0 0006' if a>=d.OBASE else None)
 assert maprows(parse('GS_Restore_Stock_WW3_V17.txt'))[a]==(orig(a),g)
assert d.O[:2]==b'\x06\x00' and Path('FLUFF.OVR').read_bytes()[:2]==b'\x05\x00'
print('restore/guard audit passed')
