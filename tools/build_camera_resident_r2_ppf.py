"""R2: reserve the last 2048 bytes of the retail native heap at cold boot.

This test uses a built-in trusted, RAM-only override table (P2 Y=2200).
No memory card reads/writes, no per-match allocation, and no use of
unowned slack. The PPF includes R1's identical bytes as a dependency.
The R2 undo restores the original boot+heap setup and leaves R1 installed.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from prepare_recomp import EXPECTED
from build_camera_hud_ppf import ppf
from build_camera_resident_decoder_ppf import EXE_BASE, LBA, START, END, POINTER, program as r1

BOOT_START, BOOT_END = 0x80057508, 0x80057558
HEAP_START, HEAP_END = 0x800152FC, 0x80015320
RAM_START, RAM_END = 0x801FF000, 0x801FF800
NATIVE_BASE = 0x800FDB08
RAW_Y = 2200 << 9
MASK_OFFSET, Y_OFFSET = 12+2, 88+2*24+4
R = dict(z=0,v0=2,v1=3,a0=4,a1=5,t0=8,t1=9,t2=10,sp=29)

def i(op,rt,rs,imm):
    return (op<<26)|(R[rs]<<21)|(R[rt]<<16)|(imm&0xffff)

def r(fn,rd,rs,rt):
    return (R[rs]<<21)|(R[rt]<<16)|(R[rd]<<11)|fn

def words(seq): return struct.pack('<'+'I'*len(seq),*seq)

def boot_program():
    # Equivalent aligned stock BSS clear: same first/last word, no extra writes.
    # Then initialise the 2 KiB region previously owned by the native heap;
    # keep BIOS heap setup, GP/RA/FP and boot continuation unchanged.
    code=[
      i(15,'v0','z',0x800A), i(9,'v0','v0',0x8740),
      i(15,'v1','z',0x800B), i(9,'v1','v1',0x08E0),
      i(9,'v0','v0',4),
      i(5,'v0','v1',-2), i(43,'z','v0',-4),
      # The original fixed table selects 0x00200000. Initialise SP once.
      i(15,'sp','z',0x8020),
      i(9,'t1','sp',-4096), i(9,'t2','sp',-2048),
      i(9,'t1','t1',4),
      i(5,'t1','t2',-2), i(43,'z','t1',-4),
      i(9,'t1','z',2),
      i(40,'t1','sp',RAM_START+MASK_OFFSET-0x80200000),
      i(15,'t1','z',RAW_Y>>16), i(13,'t1','t1',RAW_Y&65535),
      i(43,'t1','sp',RAM_START+Y_OFFSET-0x80200000),
      i(15,'v0','z',0x0020), i(15,'t0','z',0x8000),
    ]
    assert len(code)*4==BOOT_END-BOOT_START
    return words(code)

def heap_program():
    # Original base is ((0x800FD70B & ~3) + 0x400) = 0x800FDB08.
    # End = 0x801FF000 (was 0x801FF800). Both arenas alias this single heap.
    # Publish the verified internal table ONLY after boot initialised it.
    code=[
      i(15,'a1','z',RAM_START>>16), i(13,'a1','a1',RAM_START&65535),
      i(15,'a0','z',0x8010), i(9,'a0','a0',NATIVE_BASE&65535),
      i(15,'v0','z',0x8001), i(43,'a1','v0',POINTER&65535),
      0,
      0x0c000000|((0x80071628>>2)&0x03ffffff),
      r(35,'a1','a1','a0'), # subu a1,a1,a0 in stock delay slot
    ]
    assert len(code)*4==HEAP_END-HEAP_START
    return words(code)

def expected_payload():
    buf=bytearray(RAM_END-RAM_START)
    buf[MASK_OFFSET]=2
    struct.pack_into('<i',buf,Y_OFFSET,RAW_Y)
    return bytes(buf)

def original(exe,a,b): return exe[a-EXE_BASE:b-EXE_BASE]

def records(address,data):
    pos=address-EXE_BASE
    while data:
        n=min(len(data),2048-pos%2048)
        yield (LBA+pos//2048)*2352+24+pos%2048,data[:n]
        pos+=n
        data=data[n:]

def named_ppf(data,undo):
    raw=ppf(data)
    name='Mayhem USA Resident Camera R2'+(' Undo' if undo else ' P2 Test')
    return raw[:6]+name.encode().ljust(50,b' ')+raw[56:]

def build(exe):
    if hashlib.sha256(exe).hexdigest()!=EXPECTED['SLUS_009.63']:
        raise ValueError('requires the verified USA retail executable')
    # Ensure the bootstrap constant we replace with a direct load is genuine.
    assert original(exe,0x800575B8,0x800575BC)==struct.pack('<I',0x200000)
    changes=[(BOOT_START,boot_program()),(HEAP_START,heap_program()),(START,r1())]
    # Including the unmodified R1 bytes prevents accidentally overwriting
    # the stock wrapper's instruction at POINTER if R2 is used alone.
    before=[(BOOT_START,original(exe,BOOT_START,BOOT_END)),
            (HEAP_START,original(exe,HEAP_START,HEAP_END)),(START,r1())]
    return tuple(named_ppf([record for addr,data in group for record in records(addr,data)], undo)
                 for group,undo in ((changes,False),(before,True)))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe',type=Path); p.add_argument('out',type=Path); args=p.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    for name,data in zip(('Mayhem-USA-Camera-Resident-R2-P2-Test.ppf','Mayhem-USA-Camera-Resident-R2-P2-Test-Undo.ppf'),build(args.exe.read_bytes())):
        (args.out/name).write_bytes(data)
