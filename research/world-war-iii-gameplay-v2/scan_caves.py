from d import *
# Conservative static scan, not proof of absence of computed callers.
for lo, hi in [(0x80042414,0x80042530),(0x8003B99C,0x8003BAB4)]:
 for f,b in [('SLUS_009.63',BASE),('GAME.OVR',OBASE),('FLUFF.OVR',OBASE)]:
  data=Path(f).read_bytes()[0x800 if f.startswith('SLUS') else 0:]
  words=[v[0] for v in struct.iter_unpack('<I',data[:len(data)//4*4])]
  hits=[]
  for j,w in enumerate(words):
   p=b+j*4;op=w>>26
   if lo<=p<hi:continue
   t=None
   if op in (2,3):t=((p+4)&0xf0000000)|((w&0x3ffffff)<<2)
   elif op in (1,4,5,6,7):t=p+4+sx(w&65535)*4
   if t is not None and lo<=t<hi:hits.append((hex(p),hex(t),'branch'))
   if lo<=w<hi:hits.append((hex(p),hex(w),'literal'))
   if op!=15:continue
   r=(w>>16)&31; high=(w&65535)<<16
   for k in range(j+1,min(j+9,len(words))):
    y=words[k];o=y>>26;rs=y>>21&31;rt=y>>16&31
    if rs==r and o in (9,13):
     ptr=(high+sx(y&65535))&0xffffffff if o==9 else high|(y&65535)
     if lo<=ptr<hi:hits.append((hex(p),hex(ptr),'LUI pair'))
    if rt==r and o in (9,13,15,32,33,35,36,37):break
  print(f'{lo:08X}-{hi-1:08X}',f,'incoming matches:',len(hits))
  assert not hits,hits
