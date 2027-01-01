from cpu import *
import csv,zipfile,os,hashlib
from pathlib import Path
z=zipfile.ZipFile(os.environ.get('V1_AUDIT_ZIP','Mayhem-USA-Ring-Scale-GameShark.zip'))
v1={int(r['RAM address'],16):r for r in csv.DictReader(z.read('Address_Audit.csv').decode().splitlines())}
v2={int(r['Address'],16):r for r in csv.DictReader(open('v2.csv'))}
v3={int(r['Address'],16):r for r in csv.DictReader(open('v3.csv'))}
# Re-entry only subset of earlier optional V2 group: no new addresses claimed.
addresses=[0x800BA364,0x800BA374,0x800BA384,0x800BA38C,0x800BA3F0,0x800BA3F8]
assert all(v2[a]['Group']=='03_Entry_Exit_Experimental' and a not in v1 and a not in v3 for a in addresses)
# Each is existing V2 optional, never collides with V2 body/apron or V3.
out=Path('out');out.mkdir(exist_ok=True)
scales=[(100,760,952),(125,950,1190),(150,1140,1428),(200,1520,1904)]
def patch(pct,R,A):
 vals=[A+24,A+240,R-1,2*R-1,R-1,2*R-1]
 p=dict(zip(addresses,vals))
 for a,v in p.items():
  r=v2[a];assert word(a)==int(r['Original instruction'],16) and v==int(r[str(pct)+'%'],16)
 return p
for pct,R,A in scales:
 p=patch(pct,R,A)
 (out/f'GS_{pct}_01_Reentry_Eligibility.txt').write_text(''.join(f'D00B08E0 0006\n{a:08X} {v:04X}\n' for a,v in p.items()))
with (out/'Address_Audit.csv').open('w') as f:
 w=csv.writer(f);w.writerow(['Address','Original instruction','100%','125%','150%','200%','Disassembly','Prior group'])
 for a in addresses:w.writerow([f'{a:08X}',f'{word(a):08X}',*[f'{patch(p,r,b)[a]:04X}' for p,r,b in scales],dis(word(a),a),'V2 optional group 03 (entry subset)'])
def setup(p,region,x,z,flags):
 c=CPU(p);a=c.actor(x,z,0,0);c.put(a+0x68,4,region);c.put(a+0xa,2,0 if region==2 else 400);c.put(a+0x194,4,0x50000);c.put(0x50040,4,flags)
 c.put(a+0x74,4,99);return c,a
n=0; old_rejects=0
for pct,R,A in scales:
 p=patch(pct,R,A)
 for region in [2,3]:
  for axis,sign,direction,side in [(0,1,1,1),(0,-1,2,3),(1,1,4,2),(1,-1,8,4)]:
   limit=A+(240 if region==2 else 24)
   for flag in ([0x10,0x200,0] if region==2 else [0x10,0x200,0]):
    for k in [limit-1,limit,limit+1,A]:
     for transverse in [0,R-1,R]:
      for inward in [True,False]:
       pos=[0,0];pos[axis]=sign*k;pos[1-axis]=transverse
       # Opposite direction bit: ^3 for X, ^12 for Z.
       d=direction if inward else direction^(3 if axis==0 else 12)
       c,a=setup(p,region,*pos,flag|d)
       v=c.run(0x800BA1D8)
       ok=bool(flag & (0x210 if region==2 else 0x10)) and k<=limit and transverse<=R-1 and inward
       # if transverse is outside strip it may classify a different side, but its dominant axis is outside the other strip.
       assert v==ok,(pct,region,axis,sign,flag,k,transverse,inward,v,ok)
       if ok:assert c.get(a+0x74,4)==side
       assert c.get(a+10,2)==(0 if region==2 else 400)
       n+=1
   if pct!=100:
    pos=[0,0];pos[axis]=sign*limit
    c,a=setup({},region,*pos,0x10|direction);assert c.run(0x800BA1D8)==0;old_rejects+=1
print('Actual BA1D8 and B6B40 eligibility: ',n,'cases; scaled edge rejected by unmodified gate:',old_rejects)
n=0
for pct,R,A in scales:
 p=patch(pct,R,A)
 for region in [2,3]:
  for axis,sign,d,side in [(0,1,1,1),(0,-1,2,3),(1,1,4,2),(1,-1,8,4)]:
   for flag in ([0x10,0x200] if region==2 else [0x10]):
    for distance in [A,A+(240 if region==2 else 24),A+(241 if region==2 else 25)]:
     pos=[0,0];pos[axis]=sign*distance
     c,a=setup(p,region,*pos,flag|d)
     # Actual BA52C, BA1D8, B6B40, B7A18 and B8A14; corner check is stubbed to isolate re-entry.
     v=c.run(0x800BA52C,{0x800BA0D8:lambda c: c.r.__setitem__(2,0)})
     ok=distance<=A+(240 if region==2 else 24)
     assert v==ok,(pct,region,axis,sign,flag,distance,v)
     if ok:
      assert c.get(a+0x60,4)==(46 if region==2 else 44)
      assert c.get(a+0x74,4)==side and c.get(a+0xbe,2)==0x800
     else:assert c.get(a+0x60,4)==64
     assert c.get(a+10,2)==(0 if region==2 else 400)
     n+=1
print('Actual dispatcher BA52C and state writes (corner check stub):',n,'cases')
# V1 region classifier branch, coordinates supplied as already projected X/Z.
n=0
for pct,R,A in scales:
 p={a:int(r[('100% stock / restoration' if pct==100 else str(pct)+'%')],16) for a,r in v1.items() if 0x800CC3CC<=a<=0x800CC408}
 for axis in [0,1]:
  for sign in [-1,1]:
   for k in [R-1,R,R+1,A-1,A,A+1]:
    xy=[0,0];xy[axis]=sign*k
    c,a=setup(p,2,*xy,0);c.r[16]=a;c.r[18]=xy[0]&0xffffffff;c.r[17]=xy[1]&0xffffffff
    c.run(0x800CC3CC,stop=0x800CC41C)
    assert c.get(a+0x16c,4)==(1 if k<=R else 3 if k<=A else 2);n+=1
print('V1 actual projected region classifier (unchanged):',n,'cases')
n=0
for reg,y in [(1,400),(2,0),(3,400),(5,0)]:
 for pct,R,A in scales:
  c,a=setup(patch(pct,R,A),2,A,0,0);c.r[5]=reg;c.r[6]=y
  c.run(0x800CF3F8)
  assert c.get(a+0x68,4)==reg and c.get(a+0x12,2)==y
  assert c.get(a+6,2)==A and c.get(a+8,2)==0;n+=1
print('Actual CF3F8 region/height setter (unchanged):',n,'cases')
for pct,R,A in scales[1:]:
 g=bytearray(O);f=bytearray(Path('FLUFF.OVR').read_bytes());orig=f[:]
 def apply(data,p):
  for a,v in p.items():
   if struct.unpack_from('<H',data,0)[0]==6:struct.pack_into('<H',data,a-OBASE,v)
 apply(g,patch(pct,R,A));apply(f,patch(pct,R,A))
 for a,v in patch(pct,R,A).items():assert struct.unpack_from('<I',g,a-OBASE)[0]==(word(a)&0xffff0000)|v
 apply(g,patch(100,760,952));assert g==O and f==orig
 print(pct,'six guarded writes exact GAME round trip and FLUFF exclusion')
n=0
for pct,R,A in scales:
 p={a:int(r[('100% stock / restoration' if pct==100 else str(pct)+'%')],16) for a,r in v1.items() if 0x800D0808<=a<=0x800D08CC}
 for axis in [0,1]:
  for sign in [-1,1]:
   for delta in [1,40,96,97]:
    for inward in [True,False]:
     xy=[0,0];xy[axis]=sign*(A+delta)
     c,a=setup(p,2,*xy,0);c.r[16]=a
     c.put(a+0x22+axis*2,2,0 if inward else sign*(A+200))
     # D0800 is a shared near-apron collision subsection; stack epilogue reached but not executed.
     c.run(0x800D0800,stop=0x800D09AC)
     assert c.r[2]==(delta<=96 and inward),(pct,axis,sign,delta,inward,c.r[2])
     assert c.get(a+10,2)==0;n+=1
print('V1 near-apron movement rollback subsection (unchanged):',n,'cases')
n=0
for pct,R,A in scales:
 for axis in [0,1]:
  for sign in [-1,1]:
   xy=[0,0];xy[axis]=sign*(A+32);xy[1-axis]=100
   for anim in [7,36]:
    c,a=setup(patch(pct,R,A),2,*xy,0);c.r[16]=a;c.put(a+0xd0,2,anim)
    c.run(0x800C85FC,stop=0x800C8624)
    assert c.get(a+0x68,4)==(3 if anim==7 else 1)
    assert c.get(a+6,2)==xy[0]&65535 and c.get(a+8,2)==xy[1]&65535
    assert c.get(a+0x12,2)==0;n+=1
   c,a=setup(patch(pct,R,A),5,*xy,0);c.r[16]=a
   c.run(0x800C8738,stop=0x800C8748)
   assert c.get(a+0x68,4)==1 and c.get(a+0x12,2)==400;n+=1
   c,a=setup(patch(pct,R,A),2,*xy,0);c.r[16]=a
   c.run(0x800C8588,stop=0x800C85B0)
   assert [sx(c.get(a+off,2)) for off in [6,8]]==[v-1 if v>0 else v+1 for v in xy]
   assert c.get(a+10,2)==1;n+=1
print('Actual state 46 completion, state 44 completion and animation 7 inward step:',n,'cases')
n=0
for pct,R,A in scales:
 for flag,anim in [(0x10,7),(0x200,36),(0x210,36)]:
  c,a=setup(patch(pct,R,A),2,A,0,flag);c.r[16]=a;c.r[22]=3
  c.run(0x800C8480,stop=0x800C8534)
  assert c.r[5]==anim;n+=1
print('Actual state 46 manual/run animation selection (unchanged):',n,'cases')
n=0
for pct,R,A in scales:
 p={a:int(r[str(pct)+'%'],16) for a,r in v2.items() if r['Group']=='02_Apron'}
 for axis in [0,1]:
  for sign in [-1,1]:
   for k in [A-97,A-95,A-72,A-71,A]:
    xy=[0,0];xy[axis]=sign*k
    c,a=setup(p,3,*xy,0);c.run(0x800B7B9C)
    assert sx(c.get(a+6+axis*2,2))==sign*max(A-95,min(A-72,k))
    assert c.get(a+10,2)==400;n+=1
   if pct!=100:
    xy=[0,0];xy[axis]=sign*(A-72)
    c,a=setup({},3,*xy,0);c.run(0x800B7B9C)
    assert abs(sx(c.get(a+6+axis*2,2)))==880 < R
print('V2 apron actual clamp (unchanged, required if absent):',n,'cases; stock clamps enlarged apron inside ring')
