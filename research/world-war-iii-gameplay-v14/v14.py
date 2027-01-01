from pathlib import Path
import d,struct,hashlib
BASE=0x80059BC0; DATA=0x80059C60; HOOK=0x80071FCC; RETURN=0x800720E0
def i(op,rs,rt,imm):return op<<26|rs<<21|rt<<16|imm&65535
def j(a):return 0x08000000|((a>>2)&0x3ffffff)
def b(op,rs,rt,pc,target):
 assert (target-pc-4)%4==0 and -32768<=(target-pc-4)//4<32768
 return i(op,rs,rt,(target-pc-4)//4)
def parse(f):
 result=[];guard=None
 for line in Path(f).read_text().splitlines():
  if not line:continue
  a,v=line.split()
  if a.startswith('D'):
   assert guard is None;guard=line;continue
  assert a.startswith('80');result.append((int(a,16),int(v,16),guard));guard=None
 assert guard is None and len({a for a,_,_ in result})==len(result)
 return result
def out(f,rows):
 Path(f).write_text(''.join((g+'\n' if g else '')+f'{a:08X} {v:04X}\n' for a,v,g in rows))
def mapping(rows):return {a:(v,g) for a,v,g in rows}
def wordmap(rows):
 m=mapping(rows)
 return {a:v|(m[a+2][0]<<16) for a,(v,g) in m.items() if a%4==0 and a+2 in m}
def rows(words):
 return [(a+k,(w>>(8*k))&65535,None) for a,w in words.items() for k in (0,2)]
def orig(a):
 return (d.word(a&~3)>>(16 if a&2 else 0))&65535
base=parse('v13.txt');stock=parse('v13stock.txt');rope=parse('ropes.txt');m=mapping(base);sm=mapping(stock)
assert len(base)==3315 and len(rope)==144
assert all(m[a]==(v,g) for a,v,g in rope)
# log first failed WW3 allocation without changing success or failure return.
w=[]
def emit(x):w.append(x)
def lui(r,v):emit(i(15,0,r,v))
def addiu(rt,rs,v):emit(i(9,rs,rt,v))
def lw(rt,rs,v):emit(i(35,rs,rt,v))
def sw(rt,rs,v):emit(i(43,rs,rt,v))
def nop():emit(0)
lui(24,0x800a);emit(i(36,24,25,0xc47b));nop();addiu(24,0,13)
event_branch=len(w);nop();nop()
lui(24,0x8006);addiu(24,24,0x9c60)
lw(25,24,0);addiu(15,0,0x5741)
latch_branch=len(w);nop();nop()
for reg,off in [(22,4),(17,8),(18,12),(19,16),(23,20)]:sw(reg,24,off)
lw(25,29,0x40);nop();sw(25,24,24);sw(29,24,28)
lw(25,19,0x20);nop();sw(25,24,32)
lw(25,19,0x24);nop();sw(25,24,36)
sw(15,24,0)
end=BASE+len(w)*4
w[event_branch]=b(5,25,24,BASE+event_branch*4,end)
w[latch_branch]=b(4,25,15,BASE+latch_branch*4,end)
emit(j(RETURN));nop()
assert BASE+len(w)*4<=DATA
assert d.word(HOOK)==0x12000044 and d.word(HOOK+4)==0x02602021
patch={BASE+4*n:v for n,v in enumerate(w)}
hook=b(4,16,0,HOOK,BASE);patch[HOOK]=hook
new=rows(patch)
assert not (set(m)&{a for a,_,_ in new})
assert not (set(m)&set(range(DATA,DATA+40,2)))
# check no direct patched branches into repurposed range
for a,v in wordmap(base).items():
 op=v>>26
 if op in (2,3):t=((a+4)&0xf0000000)|((v&0x3ffffff)<<2)
 elif op in (1,4,5,6,7):t=a+4+d.sx(v&65535)*4
 else:continue
 assert not BASE<=t<DATA+40,(hex(a),hex(t))
# retain stock behavior and unmodified clone allocations in full diagnostic.
# Test variant omits all static clone rope writes, preserving native primary ropes.
nr={a for a,_,_ in rope}
reduced=[x for x in base if x[0] not in nr]
assert len(reduced)==3171
out('GS_100_Complete_WW3_V14_Allocator_Diagnostic.txt',base+new)
out('GS_100_Complete_WW3_V14_No_Extra_Ropes_Diagnostic.txt',reduced+new)
out('GS_100_WW3_V14_Allocator_Diagnostic_Additional.txt',new)
undo=[(a,orig(a),None) for a,_,_ in new]+[(a,orig(a),None) for a in range(DATA,DATA+40,2)]
out('GS_Rollback_WW3_V14_Allocator_Diagnostic.txt',undo)
# Superset restoration includes all known V13 writes and new allocator hook/body/data.
for a,v,g in undo:
 if a in sm:assert sm[a]==(v,g)
fullstock=stock+[x for x in undo if x[0] not in sm]
out('GS_Restore_Stock_WW3_V14.txt',fullstock)
# restoration and disjointness checks
for a,v,g in base:assert sm[a][0]==orig(a) and sm[a][1]==g
for f in Path('.').glob('GS_*txt'):
 r=parse(f);print(f.name,len(r),'writes',sum(g is not None for _,_,g in r),'guards')
print('hook',hex(hook),'log',hex(DATA),'end',hex(end),'stock',len(fullstock))
# bounded instruction replay for the hooked branch and diagnostic routine
def run(s0,event,existing=False):
 mem={0x8009C47B:event,0x80100040:0x80012340,0x80110020:0x80140000,0x80110024:0x80150000}
 mem[DATA]=0x5741 if existing else orig(DATA)|(orig(DATA+2)<<16)
 regs=[0]*32
 for reg,value in [(16,s0),(22,0x14321),(17,0x14328),(18,0),(19,0x80110000),(23,0x80012300),(29,0x80100000)]:regs[reg]=value
 pc=HOOK; delayed=None;ld=None
 def get(a):return regs[a]
 for count in range(60):
  if pc in (HOOK+8,RETURN):return pc,mem,regs
  v=patch.get(pc,d.word(pc));op=v>>26;rs=v>>21&31;rt=v>>16&31;imm=d.sx(v&65535);rd=v>>11&31
  old,delayed=delayed,None;prevld,ld=ld,None;wr=None
  aa,bb=regs[rs],regs[rt]
  if op==0:
   if v:assert v&63==33;wr=(rd,aa+bb)
  elif op==15:wr=(rt,(v&65535)<<16)
  elif op==9:wr=(rt,aa+imm)
  elif op in (35,36):ld=(rt,mem.get((aa+imm)&0xffffffff,0))
  elif op==43:mem[(aa+imm)&0xffffffff]=bb
  elif op in (4,5):
   if (aa==bb)==(op==4):delayed=pc+4+imm*4
  elif op==2:delayed=((pc+4)&0xf0000000)|((v&0x3ffffff)<<2)
  else:raise Exception(hex(v))
  if prevld and prevld[0]:regs[prevld[0]]=prevld[1]
  if wr and wr[0]:regs[wr[0]]=wr[1]&0xffffffff
  pc=old if old is not None else pc+4
 raise Exception('timeout')
for s in (0,0x80123450):
 for event in range(256):
  for old in (False,True):
   pc,mem,r=run(s,event,old)
   assert pc==(HOOK+8 if s else RETURN)
   assert r[4]==0x80110000
   if not s and event==13 and not old:
    assert [mem[DATA+i] for i in range(0,40,4)]==[0x5741,0x14321,0x14328,0,0x80110000,0x80012300,0x80012340,0x80100000,0x80140000,0x80150000]
   else:assert DATA+4 not in mem
print('1024 delayed-load/branch cases passed')
