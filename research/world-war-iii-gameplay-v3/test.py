from generate import *
from cpu3 import s32
from collections import Counter
cnt=Counter()
out=Path('out');out.mkdir(exist_ok=True)
audit=[]
used={int(row["Address"],16) for f in ("ring.csv","ww3.csv","travel.csv","v2.csv") for row in csv.DictReader(open(f))}
for scale in (100,125,150,200):
 p,labels=build(scale); q=getbase(scale)|p; w=1904*scale//100;a=w//2;r=760*scale//100
 assert not used&halves(p).keys()
 def actor(cx,cz,x,z,region=2,tx=None,tz=None,event=13):
  c=CPU(q);addr=c.actor(cx+x,cz+z,cx+(x if tx is None else tx),cz+(z if tz is None else tz))
  c.put(addr+0x68,4,region);c.put(0x8009c47b,1,event)
  for off,val in [(12,cx+x),(14,cz+z),(0x1e,cx+x),(0x20,cz+z),(0x10c,cx+x-20),(0x10e,cx+x+20),(0x110,cz+z-20),(0x112,cz+z+20)]:c.put(addr+off,2,val)
  return c,addr
 def stub_call(c,native,stubs={}):
  return c.run(labels[f'stub{native:X}'],stubs)
 def root(c,addr):return sx(c.get(addr+6,2)),sx(c.get(addr+8,2))
 for cx,cz in [(0,0),(-w,-w),(0,-2*w)]:
  for dx,dz,bit,side in [(1,0,1,1),(-1,0,2,3),(0,1,4,2),(0,-1,8,4)]:
   for region,distance in [(2,a+32),(3,a-20)]:
    for allow in (False,True):
     c,addr=actor(cx,cz,dx*distance,dz*distance,region)
     saved=c.m.copy()
     def input_stub(c):c.r[2]=0x10|(bit if allow else 0)
     result=stub_call(c,0x800BA1D8,{0x800B6B40:input_stub})
     assert result==int(allow),(scale,cx,cz,dx,dz,region,allow,result)
     if allow:assert c.get(addr+0x74,4)==side
     assert all(c.m.get(k,0)==v for k,v in saved.items() if k not in range(addr+0x74,addr+0x78))
     assert c.r[29]==0x30000 and c.r[31]==c.end
     cnt['entry native']+=1
   # B7A18 rejects diagonal corners but accepts middle of side
   c,addr=actor(cx,cz,dx*(a+32),dz*(a+32))
   assert stub_call(c,0x800B7A18)==0
   cnt['entry corner gate']+=1
   # actual native apron/canvas class+height function, with region 2 initially
   for radius,region,height in [(0,1,400),(r+20,3,400),(a+30,2,0)]:
    c,addr=actor(cx,cz,dx*radius,dz*radius);c.r[5]=1
    stub_call(c,0x800CF7D8)
    assert c.get(addr+0x68,4)==region,(scale,cx,cz,dx,dz,radius,c.get(addr+0x68,4))
    assert c.get(addr+10,2)==height
    assert root(c,addr)==(cx+dx*radius,cz+dz*radius)
    cnt['native region and height']+=1
    # projected classifier: original operands a1,v1,a0,v0
    c,addr=actor(cx,cz,dx*radius,dz*radius)
    c.r[5]=0;c.r[3]=(cx+dx*radius)&0xffffffff;c.r[4]=0;c.r[2]=(cz+dz*radius)&0xffffffff;c.r[16]=addr
    c.run(0x800CC3C4,stop=0x800CC418)
    assert c.r[2]==region,(scale,cx,cz,dx,dz,radius,c.r[2])
    assert s32(c.r[18])==cx+dx*radius and s32(c.r[17])==cz+dz*radius
    cnt['projected classifier']+=1
   # Native CF444 height jump table (loaded from original overlay).
   for rrgn,ht in [(1,400),(2,0),(3,400)]:
    c,addr=actor(cx,cz,dx*r,dz*r,rrgn); c.r[5]=1
    for k in range(0x800B0D38,0x800B0D58,4):c.put(k,4,word(k))
    stub_call(c,0x800CF444);assert c.get(addr+10,2)==ht,(scale,rrgn,c.get(addr+10,2))
    cnt["native height dispatch"]+=1
   # compare native clamp on ring 1 versus wrapped translated coordinates
   for native,rrgn,pos in [(0x800B7B9C,3,a+45),(0x800CD79C,1,r+40),(0x800D00B0,1,r+40)]:
    ref,ar=actor(0,0,dx*pos,dz*pos,rrgn);result=ref.run(native)
    cc,ar2=actor(cx,cz,dx*pos,dz*pos,rrgn);result2=stub_call(cc,native)
    got=root(cc,ar2);expected=root(ref,ar);assert got==(expected[0]+cx,expected[1]+cz),(scale,native,got,expected)
    if native!=0x800D00B0:assert result==result2
    cnt["native clamp equivalence"]+=1
   # facing helper native output x/z
   c,addr=actor(cx,cz,dx*a,dz*a);c.run(labels['orient'])
   assert s32(c.r[5])==dx*a and s32(c.r[4])==dz*a
   cnt['orientation']+=1
   # actual native B7D28 moves one unit toward local centre in both axes (avoid zero on transverse)
   x=dx*a if dx else 30;z=dz*a if dz else 30
   c,addr=actor(cx,cz,x,z);c.r[5]=1;stub_call(c,0x800B7D28)
   assert root(c,addr)==(cx+x-(1 if x>0 else -1),cz+z-(1 if z>0 else -1))
   cnt['native root nudge']+=1
   # actual native B71B8 calculates facing point in local coords; angle implementation stubbed
   c,addr=actor(cx,cz,x,z);c.r[5]=128
   def face(c):
    assert s32(c.r[5])==(8 if abs(x)>abs(z) else x)
    assert s32(c.r[6])==(z if abs(x)>abs(z) else 8)
   stub_call(c,0x800B71B8,{0x800B6E58:face})
   assert root(c,addr)==(cx+x,cz+z)
   cnt['native facing destination']+=1
   # running gate: world limit stub returns 0; native local tail must detect crossing only for extra rings
   if cx or cz:
    for crossing in (False,True):
     c,addr=actor(cx,cz,dx*(a+20),dz*(a+20),tx=dx*(a+(-20 if crossing else 40)),tz=dz*(a+(-20 if crossing else 40)))
     assert stub_call(c,0x800D04B0,{0x800D04B0:lambda c:c.r.__setitem__(2,0)})==int(crossing)
     assert root(c,addr)==(cx+dx*(a+20),cz+dz*(a+20))
     cnt['running native extra contact']+=1
 # Two different wrestler pointers in same CPU memory: select each ring from its root, no global ring-ID state.
 c,ar=actor(-w,-w,a+24,0); other=0x22000
 for k in range(0x200):c.put(other+k,1,c.get(ar+k,1))
 for off,val in [(6,0),(8,-2*w+a+24),(12,0),(14,-2*w+a+24),(0x1e,0),(0x20,-2*w+a+24),(0x22,0),(0x24,-2*w+a+24)]:c.put(other+off,2,val)
 for ptr,bit,side in [(ar,1,1),(other,4,2)]:
  c.r[4]=ptr;c.r[31]=c.end
  assert stub_call(c,0x800BA1D8,{0x800B6B40:lambda c:c.r.__setitem__(2,0x10|bit)})==1
  assert c.get(ptr+0x74,4)==side
 assert root(c,ar)==(-w+a+24,-w) and root(c,other)==(0,-2*w+a+24)
 cnt["independent actors"]+=2
 # non-WW3 gate unaffected, root stays world, no classification on extra ring
 c,addr=actor(-w,-w,0,0,event=1);c.r[5]=1;stub_call(c,0x800CF7D8);assert c.get(addr+0x68,4)==2;cnt['non-WW3']+=1
 # ensure ordinary native running outer rejection is preserved
 c,addr=actor(-w,-w,a+20,0);assert stub_call(c,0x800D04B0,{0x800D04B0:lambda c:c.r.__setitem__(2,1)})==1;cnt['outer veto']+=1
 h=halves(p);undo=halves({k:word(k) for k in p}); (out/f'GS_{scale}_WW3_Ring_Entry.txt').write_text(code(h));(out/'GS_Restore_WW3_Ring_Entry.txt').write_text(code(undo))
 for k,v in h.items():audit.append([scale,f'{k:08X}',f'{undo[k]:04X}',f'{v:04X}','GAME guard' if k>=OBASE else 'resident'])
with(open(out/'Address_Audit.csv','w')) as f:
 wr=csv.writer(f);wr.writerow(['Scale','Address','Retail','V3','Guard']);wr.writerows(audit)
print(cnt,sum(cnt.values()))
