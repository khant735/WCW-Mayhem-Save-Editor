import struct,sys
from pathlib import Path
BASE=0x80010000; OBASE=0x800B08E0
E=Path('SLUS_009.63').read_bytes()[0x800:]; O=Path('GAME.OVR').read_bytes()
regs='zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra'.split()
def sx(x):return x-65536 if x&32768 else x
def word(pc):
 d,b=(O,OBASE) if OBASE<=pc<OBASE+len(O) else (E,BASE)
 return struct.unpack_from('<I',d,pc-b)[0]
def dis(w,pc):
 op=w>>26; rs=(w>>21)&31; rt=(w>>16)&31; rd=(w>>11)&31; sh=(w>>6)&31; fn=w&63; imm=w&65535; a,b,c=regs[rs],regs[rt],regs[rd]; s=sx(imm); target=pc+4+s*4
 if w==0:return 'nop'
 if not op:
  n={0:'sll',2:'srl',3:'sra',4:'sllv',6:'srlv',7:'srav',8:'jr',9:'jalr',12:'syscall',13:'break',16:'mfhi',17:'mthi',18:'mflo',19:'mtlo',24:'mult',25:'multu',26:'div',27:'divu',32:'add',33:'addu',34:'sub',35:'subu',36:'and',37:'or',38:'xor',39:'nor',42:'slt',43:'sltu'}.get(fn,'special_'+hex(fn))
  if fn in (0,2,3):return f'{n} {c},{b},{sh}'
  if fn in (4,6,7):return f'{n} {c},{b},{a}'
  if fn in (8,17,19):return f'{n} {a}'
  if fn in (16,18):return f'{n} {c}'
  if fn==9:return f'{n} {c},{a}'
  if fn in (24,25,26,27):return f'{n} {a},{b}'
  return f'{n} {c},{a},{b}'
 if op in (2,3):return f'{"jal" if op==3 else "j"} {((pc+4)&0xf0000000)|((w&0x3ffffff)<<2):08X}'
 if op==1:return f'{ {0:"bltz",1:"bgez",16:"bltzal",17:"bgezal"}.get(rt,"regimm")} {a},{target:08X}'
 if op in (4,5):return f'{"beq" if op==4 else "bne"} {a},{b},{target:08X}'
 if op in (6,7):return f'{"blez" if op==6 else "bgtz"} {a},{target:08X}'
 if op==15:return f'lui {b},0x{imm:04X}'
 if op in (8,9,10,11,12,13,14):
  n={8:'addi',9:'addiu',10:'slti',11:'sltiu',12:'andi',13:'ori',14:'xori'}[op]
  return f'{n} {b},{a},{s if op<12 else hex(imm)}'
 names={32:'lb',33:'lh',34:'lwl',35:'lw',36:'lbu',37:'lhu',38:'lwr',40:'sb',41:'sh',42:'swl',43:'sw',46:'swr',50:'lwc2',58:'swc2'}
 return f'{names[op]} {b},{s:#x}({a})' if op in names else f'op{op:02x} 0x{w:08x}'
def dump(lo,hi):
 for p in range(lo,hi,4):print(f'{p:08X} {word(p):08X} {dis(word(p),p)}')
if __name__=='__main__':
 for a,b in zip(sys.argv[1::2],sys.argv[2::2]):dump(int(a,16),int(b,16))

