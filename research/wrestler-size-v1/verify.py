import struct,hashlib,csv,random,json
from pathlib import Path
# Usage: python verify.py /path/to/retail_files /path/to/single-ring/Address_Audit.csv
import sys
p=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).parent
ring_audit=Path(sys.argv[2]) if len(sys.argv)>2 else p/'audit.csv' 
b=(p/'SLUS_009.63').read_bytes()
assert hashlib.sha256(b).hexdigest()=='967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a'
C=0x80047ebc; H=0x800451a8; COPY=0x80057440
def r(rs,rt,rd,sh,fn):return rs<<21|rt<<16|rd<<11|sh<<6|fn
def i(op,rs,rt,imm):return op<<26|rs<<21|rt<<16|(imm&65535)
def j(op,target):return op<<26|((target>>2)&0x3ffffff)
def off(a):return a-0x80010000+2048
def native(a):return struct.unpack_from('<I',b,off(a))[0]
def words(f):
 return [i(9,5,8,0),i(9,0,9,f),i(9,5,10,6), # t0 source, t1 factor, t2 end
 i(33,8,11,0),i(33,8,12,12),r(11,9,0,0,24),
 i(9,8,8,2),r(0,0,11,0,18),r(0,11,11,12,3),i(41,8,11,-2),
 r(12,9,0,0,24),0,r(0,0,12,0,18),r(0,12,12,12,3),
 i(5,8,10,3-15),i(41,8,12,10),j(2,COPY),0]
assert native(H)==0x0c015d10 and native(H+4)==0x24060020
def halfs(pairs):
 return [(a+o,(w>>(o*8))&65535) for a,w in pairs for o in (0,2)]
def lines(pairs):return ''.join(f'{a:08X} {v:04X}\n' for a,v in halfs(pairs))
addresses=[C+4*n for n in range(len(words(0x1400)))]+[H]
orig={a:native(a) for a in addresses}
audit={int(row['Address'],16) for row in csv.DictReader(ring_audit.open())}
assert not ({a+o for a in addresses for o in (0,2)} & audit)
# Interpreter for emitted wrapper, including load delay and branch delay; native memcpy modeled separately.
def signed(x,bits):return x-(1<<bits) if x&(1<<(bits-1)) else x
def simulate(code,values):
 mem=bytearray(struct.pack('<9h',*values)+b'\x13\x37'+struct.pack('<3i',12345,-5678,123456))
 original=bytes(mem); dst=bytearray(32)
 regs=[0]*32; regs[4]=0x2000;regs[5]=0x1000;regs[6]=32;regs[31]=H+8
 lo=0; pc=C; pending=None; load=None; steps=0
 while pc!=COPY:
  steps+=1;assert steps<100
  w=code[(pc-C)//4];op=w>>26;rs=(w>>21)&31;rt=(w>>16)&31;rd=(w>>11)&31;sh=(w>>6)&31;fn=w&63;imm=signed(w&65535,16)
  x,y=regs[rs],regs[rt]
  old=pending;pending=None;oldload=load;load=None
  def put(k,v):
   if k:regs[k]=v&0xffffffff
  if oldload:put(*oldload)
  if op==9:put(rt,x+imm)
  elif op==33:load=(rt,struct.unpack_from('<h',mem,x+imm-0x1000)[0])
  elif op==41:struct.pack_into('<H',mem,x+imm-0x1000,y&65535)
  elif op==5:
   if x!=y:pending=pc+4+imm*4
  elif op==2:pending=0x80000000|((w&0x3ffffff)<<2)
  elif op==0:
   if fn==24:lo=(signed(x,32)*signed(y,32))&0xffffffff
   elif fn==18:put(rd,lo)
   elif fn==3:put(rd,signed(y,32)>>sh)
   elif w!=0:raise ValueError(hex(w))
  else:raise ValueError(hex(w))
  pc=old if old is not None else pc+4
 assert regs[4:7]==[0x2000,0x1000,32] and regs[31]==H+8
 dst[:]=mem
 assert mem[18:]==original[18:]
 return struct.unpack_from('<9h',dst)
out=Path('wrestler-size-generated');out.mkdir(exist_ok=True)
random.seed(42)
mats=[[4096,0,0,0,4096,0,0,0,4096],[0,0,4096,0,4096,0,-4096,0,0]]
mats += [[random.randint(-4096,4096) for _ in range(9)] for _ in range(1000)]
for size,f in [(125,0x1400),(150,0x1800),(200,0x2000)]:
 code=words(f)
 for m in mats:
  assert simulate(code,m)==tuple(x*f//4096 if k<3 or k>=6 else x for k,x in enumerate(m))
 pairs=list(zip(addresses[:-1],code))+[(H,j(3,C))]
 assert len(pairs)==len(addresses)
 patched=bytearray(b)
 for a,w in pairs:struct.pack_into('<I',patched,off(a),w)
 for a,w in orig.items():struct.pack_into('<I',patched,off(a),w)
 assert patched==b
 (out/f'GS_{size}_Wrestler_XZ.txt').write_text(lines(pairs))
(out/'GS_Restore_100_Wrestler_XZ.txt').write_text(lines([(H,orig[H])]+[(a,orig[a]) for a in addresses[:-1]]))
with (out/'Address_Audit.csv').open('w') as file:
 wr=csv.writer(file);wr.writerow(['RAM','Original','125%','150%','200%','SLUS file offset'])
 for a in addresses:
  ix=addresses.index(a); ws=[words(f)[ix] if a!=H else j(3,C) for f in (0x1400,0x1800,0x2000)]
  for k in (0,2):wr.writerow([f'{a+k:08X}',f'{orig[a]>>(k*8)&65535:04X}',*[f'{w>>(k*8)&65535:04X}' for w in ws],f'{off(a+k):X}'])
print('3006 wrapper executions passed, original restored byte-for-byte all sizes, no overlap with',len(audit),'ring halfword addresses; writes',len(addresses)*2)
