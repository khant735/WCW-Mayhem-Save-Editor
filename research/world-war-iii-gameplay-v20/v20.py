from pathlib import Path
import struct,re
from d import word,dis
BASE=0x80048DD8; DATA=0x8006365C
R={'zero':0,'v0':2,'v1':3,'a0':4,'t0':8,'t1':9,'t2':10,'t3':11,'t4':12,'t5':13,'t6':14,'t7':15,'s0':16,'s3':19,'s6':22,'t8':24,'t9':25,'ra':31}
def I(op,rt,rs,imm):return op<<26|R[rs]<<21|R[rt]<<16|(imm&65535)
def S(fn,rd,rs,rt,sh=0):return R[rs]<<21|R[rt]<<16|R[rd]<<11|sh<<6|fn
def J(op,pc):return op<<26|((pc>>2)&0x3ffffff)
p={}; labels={}; pending=[]; pc=BASE
def emit(w):
 global pc
 p[pc]=w;pc+=4
def label(n):labels[n]=pc
def branch(op,rs,rt,l):
 pending.append((pc,op,rs,rt,l));emit(0)
def jump(l):pending.append((pc,2,None,None,l));emit(0)
def li(r,v):emit(I(9,r,'zero',v))
def addr(r,v):emit(I(15,r,'zero',(v+0x8000)>>16));emit(I(9,r,r,v&65535))
def lw(r,o,b):emit(I(35,r,b,o))
def sw(r,o,b):emit(I(43,r,b,o))
def nop():emit(0)
def jr(r):emit(S(8,'zero',r,'zero'));nop()
label('start');sw('v0',16,'s6');addr('t9',0x800144BC);addr('t8',DATA);jump('common');nop()
label('exit');addr('t9',0x8002CCCC);addr('t8',DATA+32);jump('common');nop()
label('fail');lw('a0',0x38,'s3');addr('t9',0x800720E8);branch(5,'s0','zero','return');nop();addr('t8',DATA+64)
# First failure only. Marker is a unique magic, not initialized by continuous cheat writes.
lw('t0',0,'t8');addr('t1',0x56323044);branch(4,'t0','t1','return');nop()
label('common');emit(I(15,'t0','zero',0x800A));emit(I(36,'t1','t0',0xC47B));li('t2',13);branch(5,'t1','t2','return');nop()
# Main heap descriptor. Read the same heap as the previous measured failure.
emit(I(15,'t1','zero',0x800B));lw('t1',0xE1A0,'t1');li('t3',0);li('t4',0);li('t5',0)
sw('t1',16,'t8');emit(I(37,'t6','t0',0xC3E0));emit(I(36,'t7','t0',0xCC88));sw('t6',20,'t8');sw('t7',24,'t8');emit(I(36,'t6','t0',0xC478));nop();sw('t6',28,'t8')
# Pointer checks: KSEG0 2MiB, descriptor 4-byte aligned, and room for +0x24.
emit(S(2,'t6','zero','t1',21));li('t7',0x400);branch(5,'t6','t7','bad');emit(I(9,'t6','t1',0x24));emit(S(2,'t6','zero','t6',21));branch(5,'t6','t7','bad');emit(I(12,'t6','t1',3));branch(5,'t6','zero','bad');nop()
emit(I(9,'t1','t1',16));lw('t2',16,'t1');nop()
label('loop');branch(4,'t2','t1','done');emit(S(2,'t6','zero','t2',21));branch(5,'t6','t7','bad');emit(I(9,'t6','t2',20));emit(S(2,'t6','zero','t6',21));branch(5,'t6','t7','bad');emit(I(12,'t6','t2',3));branch(5,'t6','zero','bad');nop()
emit(I(37,'t6','t2',0));li('t0',0x4246);branch(5,'t6','t0','bad');lw('t6',4,'t2');nop()
emit(S(2,'t0','zero','t6',21));branch(5,'t0','zero','bad');nop();emit(S(33,'t3','t3','t6'));emit(S(2,'t0','zero','t3',21));branch(5,'t0','zero','bad');nop();emit(S(43,'t0','t4','t6'));branch(4,'t0','zero','next');nop();emit(S(33,'t4','t6','zero'))
label('next');emit(I(9,'t5','t5',1));emit(I(11,'t0','t5',2048));branch(4,'t0','zero','bad');lw('t2',16,'t2');jump('loop');nop()
label('bad');emit(I(15,'t0','zero',0x8000));emit(S(37,'t5','t5','t0'))
label('done');sw('t3',4,'t8');sw('t4',8,'t8');sw('t5',12,'t8');addr('t0',0x56323044);sw('t0',0,'t8')
label('return');jr('t9')
print('code end',hex(pc),'data start',hex(DATA))
assert pc<=0x80048F78
for at,op,rs,rt,l in pending:
 p[at]=J(op,labels[l]) if op==2 else I(op,rt,rs,(labels[l]-at-4)//4)
for at,w in {0x800144B4:J(2,labels['start']),0x800144B8:0x240204B0,0x800145A8:J(3,labels['exit']),0x800720E0:J(2,labels['fail'])}.items():p[at]=w
# 800720E4 stays NOP; 800145AC executes existing delay slot.
assert [word(x) for x in (0x800144B4,0x800144B8,0x800145A8,0x800720E0)]==[0x240204B0,0xAEC20010,0x0C00B333,0x8E640038]
def lines(dic):return ''.join(f'{a:08X} {v:04X}\n' for a,w in dic.items() for a,v in ((a,w&65535),(a+2,w>>16)))
def addresses(txt):return {int(m[1],16) for m in re.finditer(r'^(80[0-9A-Fa-f]{6}) [0-9A-Fa-f]{4}',txt,re.M)}
v19=Path('v19.txt').read_text().strip()+'\n'; stock=Path('stock.txt').read_text().strip()+'\n'; add=lines(p)
assert not addresses(add)&addresses(v19)
# Scratch writes are only executed by native code, never frozen by cheat.
assert not addresses(v19)&set(range(DATA,DATA+96,2))
rollback=lines({a:word(a) for a in sorted(set(p)|set(range(DATA,DATA+96,4)))})
# stock already contains known scratch range, add only missing values; verify existing values for intersections.
sd={int(m[1],16):int(m[2],16) for m in re.finditer(r'^(80[0-9A-Fa-f]{6}) ([0-9A-Fa-f]{4})',stock,re.M)}
new=[]
for l in rollback.splitlines():
 a,v=(int(x,16) for x in l.split())
 if a in sd:assert sd[a]==v,(hex(a),sd[a],v)
 else:new.append(l)
for n,c in [('GS_V20_Memory_Diagnostic.txt',add),('GS_100_Complete_WW3_V20_Memory_Diagnostic.txt',v19+add),('GS_Rollback_WW3_V20_to_V19.txt',rollback),('GS_Restore_Stock_WW3_V20.txt',stock+'\n'.join(new)+'\n')]:Path(n).write_text(c)
print('new writes',len(addresses(add)), 'complete writes',len(addresses(v19+add)), 'guards',sum(x.startswith('D') for x in v19.splitlines()))
for a,w in sorted(p.items()):print(f'{a:08X} {w:08X} {dis(w,a)}')
