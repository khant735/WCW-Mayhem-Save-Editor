import csv,struct,hashlib,random
from pathlib import Path
from cpu import CPU
from d import O,OBASE,word,dis,sx
P=Path('.'); out=P/'out';out.mkdir(exist_ok=True)
assert hashlib.sha256(O).hexdigest()=='9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7'
assert hashlib.sha256((P/'SLUS_009.63').read_bytes()).hexdigest()=='967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a'
assert hashlib.sha256((P/'FLUFF.OVR').read_bytes()).hexdigest()=='d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426'
def half(a):return struct.unpack_from('<H',O,a-OBASE)[0]
def inst(op,rs,rt,imm):return op<<26|rs<<21|rt<<16|(imm&65535)
def branch(op,rs,rt,a,t):return inst(op,rs,rt,(t-a-4)//4)
def j(a):return 0x08000000|((a>>2)&0x3ffffff)
def hwords(d):return {a+k:(w>>(k*8))&65535 for a,w in d.items() for k in (0,2)}
def gs(d):return ''.join(f'D00B08E0 0006\n{a:08X} {v&65535:04X}\n' for a,v in d.items())
def bytespatch(data,d):
 b=bytearray(data)
 for a,v in d.items():struct.pack_into('<H',b,a-OBASE,v&65535)
 return b
ring={int(r['Address'],16):r for r in csv.DictReader((P/'ring.csv').open())}
ww3={int(r['Address'],16) for r in csv.DictReader((P/'ww3.csv').open())}
v5={int(r['Address'],16):r for r in csv.DictReader((P/'Address_Audit.csv').open()) if r['Group']=='Ringside_Collision'}
audit=[]
def rules(s):
 B=1704*s//100; W=1904*s//100
 xmin=-B-W; zmin=-B-2*W
 # Signed hard-clamp replacing the original abs checks in place. Load-delay slot at x+0x04
 # initializes s3 using already-zero s2, just as native +0x1c did.
 code={}
 for p,lo,hi in [(0x800CC994,xmin,B),(0x800CC9C4,zmin,B)]:
  # v1 coordinate, v0 scratch; two signed comparisons, original delta instruction unchanged
  code.update({p:inst(10,3,2,lo),p+4:branch(5,2,0,p+4,p+36),p+8:inst(9,0,2,lo+150),
    p+12:inst(10,3,2,hi+1),p+16:branch(5,2,0,p+16,p+40),p+20:0,
    p+24:inst(9,0,2,hi-150),p+28:j(p+36),p+32:0})
 code[0x800CC990]=0x02409821 # addu s3,s2,zero
 data={0x800D78B2:xmin,0x800D78B6:zmin,
       0x800D78EA:xmin,0x800D78EE:zmin,0x800D78F2:zmin+288,
       0x800D78FC:zmin,0x800D7900:zmin+288}
 # Existing positive bounds and ramp remain at matching baseline scale.
 return code,data,(xmin,B,zmin,B)
def cpu(code,data,baseline):
 # Reconstruct base overlay and apply code/data; CPU instruction words read from original plus full-word overrides.
 c=dict(code)
 for a,v in baseline.items():
  if OBASE<=a<OBASE+len(O) and a<0x800D7000 and (a&~3) not in code:
   x=a&~3; w=c.get(x,word(x));shift=(a&2)*8;c[x]=(w&~(65535<<shift))|(v<<shift)
 m=CPU(c)
 for a in range(0x800D78B0,0x800D79D6,2):m.put(a,2,data.get(a,baseline.get(a,half(a))))
 return m
n=0
for s in (100,125,150,200):
 code,data,(xl,xh,zl,zh)=rules(s)
 patch=hwords(code)|{a:v&65535 for a,v in data.items()}
 assert len(patch)==45 and not set(patch)&ww3
 baseline={a:int(r[f'{s}%'],16) for a,r in ring.items() if r['Original binary']=='GAME.OVR'} if s>100 else {}
 # Every overlap belongs to prior V5 outer clamp/table. Restore matching existing base, not always retail.
 overlap=set(patch)&set(ring)
 assert overlap <= set(v5),overlap-set(v5)
 restore={a:baseline.get(a,half(a)) for a in patch}
 original=bytespatch(O,baseline)
 assert bytespatch(bytespatch(original,patch),restore)==original
 # native clamp (signed X/Z on both ranges); preserve stock 150-unit inset on actual overshoot
 for x in (xl-200,xl-1,xl,xl+1,-1,0,xh-1,xh,xh+1,xh+200):
  for z in (zl-200,zl-1,zl,zl+1,-1,0,zh-1,zh,zh+1,zh+200):
   m=cpu(code,data,baseline);m.r[2]=0x10000;m.r[18]=m.r[17]=0;m.r[19]=0xcafe
   m.put(0x10000,2,x);m.put(0x10004,2,z);m.run(0x800CC988,stop=0x800CC9EC)
   exc=lambda q,l,h: l+150-q if q<l else h-150-q if q>h else 0
   assert m.r[18]==exc(x,xl,xh)&0xffffffff,(s,x,z,m.r)
   assert m.r[17]==exc(z,zl,zh)&0xffffffff
   assert m.r[19]==0
   n+=1
 # Native projected and current selector, exact floor limits including secondary centres and cross-floor travel
 W=1904*s//100; B=1704*s//100
 pts={(x,z) for x in (xl-1,xl,xl+1,-W,0,xh-1,xh,xh+1) for z in (zl-1,zl,zl+1,-2*W,-W,0,zh-1,zh)}
 pts|={(0,zh+1),(0,2850*s//100),(0,2850*s//100+1),(0,4000*s//100+1)}
 for x,z in pts:
  for fn,off in [(0x800CE34C,12),(0x800CE3D0,6)]:
   m=cpu(code,data,baseline);m.r[4]=0x10000;m.put(0x10000+off,2,x);m.put(0x10000+off+2,2,z)
   exp=0
   for a in range(0x800D78B0,0x800D78E8,14):
    aa=[sx(m.get(a+i,2)) for i in (2,4,6,8)]
    if aa[0]<=x<=aa[1] and aa[2]<=z<=aa[3]:exp=a;break
   assert m.run(fn)==exp
   if xl<=x<=xh and zl<=z<=zh:assert exp==0x800D78B0
   n+=1
 # native region 2 running outward: follow new table, not original square.
 for x,z,tx,tz,expected in [(xl+5,-W,xl-5,-W,1),(xh-5,-W,xh+5,-W,1),
    (0,zl+5,0,zl-5,1),(0,-2*W,40,-2*W,0),(-W,-W,-W+50,-W,0),
    (0,-2*W-300,0,-2*W-350,0),(xl+300,-W,xl+250,-W,0),
    (0,zh-10,0,zh+10,0),(xh-10,zh-10,xh-10,zh+10,1)]:
   m=cpu(code,data,baseline); a=m.actor(x,z,tx,tz);m.put(a+0x68,4,2);m.put(a+0x6c,4,2)
   assert m.run(0x800D04B0)==expected,(s,x,z,tx,tz,expected,m.r[2])
   n+=1
 # Actual native four-corner occupancy at expanded bounds (all four inside vs outside).
 for x,z in [(0,-2*W),(-W,-W),(xl+100,zl+100),(xh-100,zl+100),(xl-200,zl-200),(xh+200,zl-200)]:
   m=cpu(code,data,baseline);m.r[4]=0x10000
   for off,value in [(0x10c,x-30),(0x10e,x+30),(0x110,z-30),(0x112,z+30)]:m.put(0x10000+off,2,value)
   m.run(0x800CE500)
   inside=xl<=x-30 and x+30<=xh and zl<=z-30 and z+30<=zh
   assert [m.get(0x10000+o,4) for o in (0x118,0x11c,0x120,0x124)]==[int(inside)]*4
   n+=1
 # Second-table native selector for extended left/right corridor: do not extend rear row's stock X corridor.
 for x,z,exp in [(xl+1,zl+1,0x800D78E8),(xh-1,zl+1,0x800D78F6),(0,zl+1,0),
                 (-W,-W,0x800D78E8),(0,-2*W,0)]:
   m=cpu(code,data,baseline);m.r[4]=0x10000;m.r[5]=0;m.r[6]=13;m.put(0x1000c,2,x);m.put(0x1000e,2,z)
   assert m.run(0x800CE468)==exp,(s,x,z,hex(m.r[2]),hex(exp))
   n+=1
 (out/f'GS_{s}_WW3_Outer_Travel.txt').write_text(gs(patch))
 (out/f'GS_{s}_Restore_Single_Ring_Boundaries.txt').write_text(gs(restore))
 for a,v in patch.items():audit.append([s,f'{a:08X}',f'{half(a):04X}',f'{restore[a]:04X}',f'{v:04X}', 'instruction' if a in hwords(code) else 'table', 'yes' if a in overlap else 'no'])
 print(s,(xl,xh,zl,zh),'writes',len(patch),'overlap',len(overlap))
with (out/'Address_Audit.csv').open('w') as f:
 w=csv.writer(f);w.writerow(['Scale','Address','Retail','Matching single ring baseline','WW3 travel','Kind','Overlaps single-ring default']);w.writerows(audit)
print(n,'native isolated execution checks passed')
