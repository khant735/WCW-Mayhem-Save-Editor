from d import *
import csv,bisect
used={int(r['Address'],16) for f in ('ring.csv','ww3.csv','travel.csv','v2.csv','v3.csv','v4.csv','v5.csv','v6.csv') for r in csv.DictReader(open(f))}
ranges=[]
for data,base in [(E,BASE),(O,OBASE)]:
 ws=[x[0] for x in struct.iter_unpack('<I',data)]
 start=0
 for j,w in enumerate(ws[:-1]):
  if w!=0x03e00008:continue
  lo=base+start*4;hi=base+(j+2)*4;start=j+2
  if hi-lo>=120 and hi-lo<2000 and not used&set(range(lo,hi,2)):ranges.append((lo,hi))
refs=[]
for f,b in [('SLUS_009.63',BASE),('GAME.OVR',OBASE),('FLUFF.OVR',OBASE)]:
 data=Path(f).read_bytes()[0x800 if f.startswith('SLUS') else 0:];ws=[x[0] for x in struct.iter_unpack('<I',data)]
 for j,w in enumerate(ws):
  p=b+j*4;op=w>>26
  t=((p+4)&0xf0000000)|((w&0x3ffffff)<<2) if op in (2,3) else p+4+sx(w&65535)*4 if op in (1,4,5,6,7) else w
  if BASE<=t<0x80100000:refs.append((t,p,f))
  if op==15:
   reg=w>>16&31;high=(w&65535)<<16
   for k in range(j+1,min(j+9,len(ws))):
    y=ws[k];o=y>>26;rs=y>>21&31;rt=y>>16&31
    if rs==reg and o in (9,13):
     ptr=(high+sx(y&65535))&0xffffffff if o==9 else high|(y&65535)
     if BASE<=ptr<0x80100000:refs.append((ptr,p,f))
    if rt==reg and o in (9,13,15,32,33,35,36,37):break
refs.sort(); ts=[x[0] for x in refs]
for lo,hi in sorted(ranges,key=lambda x:x[1]-x[0],reverse=True):
 incoming=[r for r in refs[bisect.bisect_left(ts,lo):bisect.bisect_left(ts,hi)] if not lo<=r[1]<hi or (r[2]=='FLUFF.OVR' and lo>=OBASE)]
 if not incoming:print(f'{lo:08X} {hi:08X} {(hi-lo)//4:3} {dis(word(lo),lo)}')
