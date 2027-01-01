"""Audit packet page / CLUT references in the owner's earlier V13 two-wrestler RAM capture."""
import struct,sys,collections
from pathlib import Path
D=Path(sys.argv[1]).read_bytes()
def u(a):return struct.unpack_from('<I',D,a&0x1fffff)[0]
def packets(addr,bank):
 p=addr&0x1fffff;off=u(addr+0x10+bank*4);end=u(addr+0x14+bank*4);r=[]
 while off<end:
  tag=u(addr+off);n=tag>>24;cmd=D[p+off+7];assert 0<n<20
  if cmd&0xfc in (0x24,0x2c,0x34,0x3c):
   ct=struct.unpack_from('<H',D,p+off+14)[0]
   tp=struct.unpack_from('<H',D,p+off+(26 if cmd&0x10 else 22))[0]
   r.append((off,cmd&0xfc,ct,tp))
  else:r.append((off,cmd&0xfc,None,None))
  off+=(n+1)*4
 assert off==end
 return r
obj=u(0x800a2584)
for i in (10,18,21,24,27):
 models=[u(u(obj+4*j)+16) for j in range(i,i+3)]
 for bank in (0,1):
  a,b,c=map(lambda o:packets(o,bank),models)
  assert a==b==c
  print(i,bank,len(a),collections.Counter((x[2],x[3]) for x in a))
