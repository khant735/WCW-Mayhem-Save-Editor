"""Read-only V14/V18 allocator log inspection for raw DuckStation PS1 RAM.
Accept 2 MiB main RAM or an 8 MiB mirrored export, not a save-state container.
"""
import sys,struct
from pathlib import Path
m=Path(sys.argv[1]).read_bytes()
assert len(m) in (0x200000,0x800000), 'Expected raw 2 or 8 MiB RAM'
m=m[:0x200000]
def valid(a,n=4):return (0x80000000<=a<=0x80200000-n)
def w(a):
 if not valid(a):raise ValueError(hex(a))
 return struct.unpack_from('<I',m,a-0x80000000)[0]
def string(a):
 if valid(a,1):return m[a-0x80000000:a-0x80000000+80].split(b'\0')[0].decode('ascii','replace')
 return '(invalid pointer)'
def heap(desc):
 sentinel=desc+0x10
 assert w(sentinel)&0xffff==0x4253, 'bad sentinel'
 p=w(sentinel+0x10); prev=sentinel;sizes=[];seen=set()
 while p!=sentinel:
  assert p not in seen and valid(p,24), 'invalid/cyclic free-list pointer'
  seen.add(p)
  assert w(p)&0xffff==0x4246 and w(p+0x14)==prev,'invalid free block'
  size=w(p+4)
  assert 0<size<0x200000,'invalid size'
  sizes.append(size);prev=p;p=w(p+0x10)
 assert w(sentinel+0x14)==prev,'invalid tail'
 return sizes
log=[w(a) for a in range(0x80059C60,0x80059C88,4)]
print('Log:',*[f'{v:08X}' for v in log])
if log[0]==0x5741:
 _,req,aligned,flags,desc,name,ret,sp,first,last=log
 print(f'First failure: requested={req} aligned={aligned} flags={flags:08X} heap={desc:08X} name={string(name)!r} callsite={ret-8:08X} sp={sp:08X}')
 print(f'Captured first/last free pointers: {first:08X} {last:08X}')
else:
 print('No captured allocator failure; does not exclude other failures.')
 desc=w(0x800AE1A0)
try:
 sizes=heap(desc)
 print(f'Current free-list: {len(sizes)} blocks, total={sum(sizes)}, largest={max(sizes,default=0)}')
 if log[0]==0x5741:
  if max(sizes,default=0)<aligned<=sum(sizes): print('Snapshot consistent with fragmentation; may differ from failure instant.')
  elif sum(sizes)<aligned: print('Snapshot total below logged request; may differ from failure instant.')
  else: print('Snapshot has sufficient nominal largest block; inspect flags/alignment and changes after logged failure.')
except (AssertionError,ValueError,struct.error) as e: print('Invalid/unavailable heap:',e)
p=w(0x8009D574)
print(f'Audio context ID={w(0x8009D570):08X}; shared buffer={p:08X}; active stream={w(0x8008E6F8):08X}; state={w(0x8008E6FC):08X}')
if valid(p-12) and w(p-16)&0xffff==0x424D:
 print(f'Shared audio allocation requested bytes={w(p-12)}')
