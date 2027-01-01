from asm import *
INIT=0x8004e6f4; AUX=0x80078fdc; MARK=0x5757
ALLOC=0x80071ed8; OBJALLOC=0x800440f8; MEMCPY=0x80057440
RENDERHOOK=0x80045c7c; FREEHOOK=0x800444c4
z=0;a0,a1,a2,a3=4,5,6,7;t0,t1,t2,t3,t4,t5=8,9,10,11,12,13;s0,s1,s2,s3,s4=16,17,18,19,20;sp=29;ra=31
# auxiliary routines are placed first to determine their exact addresses
a=A(AUX)
a.sw(a1,a0,16);a.sw(a2,a0,0x88);a.li(t0,MARK);a.sw(t0,a0,0xa4)
a.li(t0,1);a.emit(I(40,a0,t0,0x1e));a.li(t0,96)
for off in (0x31,0x32,0x33):a.emit(I(40,a0,t0,off))
a.emit(I(15,0,t0,0x8009));a.lw(t1,t0,-0x21a0);a.lw(t2,t0,-0x7c38);a.sw(t1,a0,0x14);a.sw(t2,a0,0x18);a.emit(I(40,a0,a3,0x1f))
a.li(t0,-1904);a.li(t1,2);a.branch(4,s2,t1,'pos');a.li(t2,-1904);a.li(t0,0);a.li(t2,-3808)
a.lab('pos');a.sh(t0,a0,0);a.sh(t2,a0,4)
a.lw(t0,a1,16);a.mov(a0,a2);a.emit(R(a1,t0,a1));a.emit(J(MEMCPY));a.mov(a2,s1)
render=AUX+4*len(a.w)
a.lw(t0,22,0xa4);a.li(t1,MARK);a.branch(5,t0,t1,'rendret');a.lw(t2,22,0x88)
a.lw(t1,20,16);a.nop();a.emit(R(2,t1,t1,35));a.emit(R(t2,t1,30))
a.lab('rendret');a.emit(J(RENDERHOOK+8));a.add(a0,sp,104)
free=AUX+4*len(a.w)
a.lw(t0,s0,0xa4);a.li(t1,MARK);a.branch(5,t0,t1,'freeret');a.lw(a0,s0,16);a.nop();a.mov(a0,0)
# Allow load delay to complete before clearing shared-model pointer.
a.lab('freeret');a.emit(J(FREEHOOK+8));a.nop()
epilogue=AUX+4*len(a.w)
for reg,off in [(ra,44),(s0,40),(s1,36),(s2,32),(s3,28),(s4,24)]:a.lw(reg,sp,off)
a.emit(R(ra,0,0,8));a.add(sp,sp,48)
p=a.finish();print('aux',hex(render),hex(free),hex(epilogue),hex(AUX+4*len(a.w)));assert AUX+4*len(a.w)<=0x800790cc
a=A(INIT);a.sw(a1,a0,16);a.emit(I(15,0,t0,0x800a));a.emit(I(36,t0,t0,0xc47b));a.li(t1,13);a.branch(5,t0,t1,'return');a.nop()
a.branch(4,a1,z,'return');a.nop()
a.emit(I(37,a1,t0,6));a.li(t1,57);a.branch(4,t0,t1,'valid');a.li(t3,0)
a.li(t1,153);a.branch(4,t0,t1,'valid');a.li(t3,3)
a.li(t1,51);a.branch(5,t0,t1,'return');a.nop()
a.lab('valid')
a.lw(t0,a1,16);a.lw(t1,a1,20);a.lw(t2,a1,24);a.emit(R(t1,t0,t4,35));a.emit(R(t2,t1,t5,35));a.branch(5,t4,t5,'return');a.nop()
a.branch(6,t4,z,'return');a.emit(R(t2,t0,t4,35));a.lw(t5,a1,-12)
a.nop();a.emit(R(t5,t2,t5,43));a.branch(5,t5,z,'return');a.nop()
a.add(sp,sp,-48)
for reg,off in [(ra,44),(s0,40),(s1,36),(s2,32),(s3,28),(s4,24)]:a.sw(reg,sp,off)
a.mov(s0,a1);a.mov(s1,t4);a.mov(s4,t3);a.li(s2,2)
a.lab('loop')
a.emit(I(15,0,a0,0x8001));a.add(a0,a0,0x2644);a.mov(a1,s1);a.call(ALLOC);a.li(a2,0)
a.branch(4,2,z,'done');a.mov(s3,2)
a.call(OBJALLOC);a.li(a0,176)
a.mov(a0,2);a.mov(a1,s0);a.mov(a2,s3);a.call(AUX);a.mov(a3,s4)
a.add(s2,s2,-1);a.branch(5,s2,z,'loop');a.nop()
a.lab('done');a.emit(J(epilogue));a.nop()
a.lab('return');a.emit(R(ra,0,0,8));a.nop()
p.update(a.finish());print('init end',hex(INIT+len(a.w)*4));assert INIT+len(a.w)*4<=0x8004e7fc
p[RENDERHOOK]=J(render);p[FREEHOOK]=J(free)
def make(name):
 base=parse(f'GS_100_Complete_WW3_V15_{name}_Capacity.txt');bm=m(base)
 old=[x for x in base if INIT<=x[0]<0x8004e7fc]
 print('old writes',len(old))
 base2=[x for x in base if not INIT<=x[0]<0x8004e7fc]
 p2=dict(p)
 for addr in range(INIT,0x8004e7fc,4):
  if addr not in p2 and (addr in bm or addr+2 in bm):p2[addr]=d.word(addr)
 new=row(p2)
 assert not set(m(base2))&set(m(new))
 out(f'GS_100_Complete_WW3_V16_{name}_Capacity.txt',base2+new)
 rollback=[(addr,bm.get(addr,(orig(addr),None))[0],bm.get(addr,(orig(addr),None))[1]) for addr,_,_ in new]
 out(f'GS_Rollback_WW3_V16_to_V15_{name}.txt',rollback)
 sm=m(parse('GS_Restore_Stock_WW3_V15.txt'));stock=parse('GS_Restore_Stock_WW3_V15.txt')
 out('GS_Restore_Stock_WW3_V16.txt',stock+[(addr,orig(addr),None) for addr,_,_ in new if addr not in sm])
 print(name,len(base2+new),len(new),sum(bool(g) for _,_,g in base2+new))
 return new
if __name__=='__main__':
 make('Full');make('Tight')
