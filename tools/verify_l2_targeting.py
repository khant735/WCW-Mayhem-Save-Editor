"""Read-only synthetic L2 test for the two verified WCW Mayhem overlays.

Usage: python tools/verify_l2_targeting.py prototype/GAME.OVR retail/GAME.OVR
This is a minimal MIPS interpreter for the particular exercised paths, not
a PS1 emulator. Sparse synthetic memory does not establish in-game state
reachability. Never runs or modifies the original files.
"""
import argparse
import hashlib
import struct
from pathlib import Path

def read_verified(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unexpected overlay revision: {path}")
    return data

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("prototype", type=Path)
parser.add_argument("retail", type=Path)
args = parser.parse_args()
Q = read_verified(args.prototype, "997d30dbe5aa2184a1d9f625ced31339073111d5a1c29917206827f8f0c534c4")
G = read_verified(args.retail, "9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7")

p = struct.unpack("<101I", Q[0x800c12c8-0x800b4260:0x800c145c-0x800b4260])
r = struct.unpack("<101I", G[0x800be410-0x800b08e0:0x800be5a4-0x800b08e0])
print("Direct L2 handler words identical:", sum(x == y for x, y in zip(p, r)), "/101")
def sign(x,n):return x-(1<<n) if x & (1<<(n-1)) else x
def run(proto,c8,pressed=True,latch=0):
 a,b,entry,ct,ms,tab,cp=(Q,0x800b4260,0x800c12c8,0x800dba1e,0x800a0b6c,0x800fcf68,0x190) if proto else (G,0x800b08e0,0x800be410,0x800d8192,0x8009d164,0x800f9990,0x194)
 m={}
 def put(addr,v,n=4):
  for i in range(n):m[addr+i]=(v>>(8*i))&255
 def get(addr,n=4):return sum(m.get(addr+i,0)<<(8*i) for i in range(n))
 W=0x80110000; T=0x80111000; T2=0x80112000; C=0x80113000; M=0x80114000
 put(ct,3,2);put(ms,0,2)
 for i,w in enumerate((W,T,T2)):put(tab+4*i,w);put(w+4,i,2)
 put(W+0x82,1,1);put(W+0x60,0x49);put(W+0xc8,c8,2)
 put(W+0x17c,T);put(W+0x184,T);put(W+cp,C);put(C+0x40,0x400 if pressed else 0);put(C+0xe,latch,1);put(T+0x104,M)
 r=[0]*32;r[4]=W;r[29]=0x801f0000;r[31]=0xdead0000
 pc=entry; delay=None; load=None; trace=[]
 for step in range(2000):
  if pc==0xdead0000:break
  if not b<=pc<=b+len(a)-4:raise ValueError(hex(pc))
  w=struct.unpack_from('<I',a,pc-b)[0];op=w>>26;rs=w>>21&31;rt=w>>16&31;rd=w>>11&31;sa=w>>6&31;fn=w&63;im=w&65535;si=sign(im,16)
  x,y=r[rs],r[rt];nextload=None;dest=None;val=None;branch=None
  # Operand reads precede retirement of the previous delayed load.
  if load is not None and load[0]:r[load[0]]=load[1]
  if op==0:
   if fn==0: dest,val=rd,y<<sa
   elif fn==3:dest,val=rd,sign(y,32)>>sa
   elif fn==8:branch=x
   elif fn==33:dest,val=rd,x+y
   elif fn==35:dest,val=rd,x-y
   elif fn==42:dest,val=rd,int(sign(x,32)<sign(y,32))
   else:raise ValueError((hex(pc),hex(w)))
  elif op in (2,3):
   branch=((pc+4)&0xf0000000)|((w&0x3ffffff)<<2)
   if op==3:dest,val=31,pc+8
  elif op in (4,5):
   if (x==y)==(op==4):branch=pc+4+si*4
  elif op==9:dest,val=rt,x+si
  elif op==10:dest,val=rt,int(sign(x,32)<si)
  elif op==11:dest,val=rt,int(x<(si&0xffffffff))
  elif op==12:dest,val=rt,x&im
  elif op==14:dest,val=rt,x^im
  elif op==15:dest,val=rt,im<<16
  elif op in (32,33,35,36,37):
   n={32:1,33:2,35:4,36:1,37:2}[op];v=get((x+si)&0xffffffff,n)
   nextload=(rt,(sign(v,n*8) if op in (32,33) else v)&0xffffffff)
  elif op in (40,41,43):put((x+si)&0xffffffff,y,{40:1,41:2,43:4}[op])
  else:raise ValueError((hex(pc),hex(w)))
  if dest:r[dest]=val&0xffffffff
  r[0]=0;load=nextload
  # Execute the branch delay-slot instruction before transferring.
  trace.append(pc); pc=delay if delay is not None else pc+4;delay=branch
 else:raise ValueError('step limit')
 return (r[2], (get(W+0x17c)-W)//0x1000,get(C+0xe,1),len(trace))
for c in (22,23,24,120):
 for proto in (True,False):
  print('prototype' if proto else 'retail','state 0x49 counter',c,'result, target index, latch, instructions',run(proto,c))
for c in (22,23,24,120):
 expected_proto = (0,1,0) if c < 23 else (1,2,1)
 if run(True,c)[:3] != expected_proto or run(False,c)[:3] != (0,1,0):
  raise AssertionError(f'Unexpected synthetic result at counter {c}')
print('PASS: original instruction stepping shows conditional behavior difference on synthetic fixture')
