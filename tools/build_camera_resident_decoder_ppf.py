"""USA retail resident camera decoder experiment (no active payload at boot).

Reuses exactly the old decoder and its sole wrapper. A validated, resident
DBGC payload may later be published through POINTER; this patch never sets it.
For an extracted executable, raw data-only PPF uses the indexed USA LBA.
Raw sector EDC/ECC is not regenerated in this extracted-executable mode.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from prepare_recomp import EXPECTED

from build_camera_hud_ppf import ppf

START, ENTRY, END = 0x80016B00, 0x80016B8C, 0x80016BCC
POINTER = END-4
EXE_BASE = 0x8000F800 # 0x800-byte PS-X EXE header included
LBA = 112332
REG = dict(z=0,v0=2,a0=4,a1=5,a2=6,t0=8,t1=9,t2=10,t3=11,t4=12,t5=13,t6=14,t7=15,ra=31)


def program():
    words, labels, fixups = [], {}, []
    def i(op, rt, rs, imm):
        words.append((op<<26)|(REG[rs]<<21)|(REG[rt]<<16)|(imm&65535))
    def r(fn, rd, rs, rt, sh=0):
        words.append((REG[rs]<<21)|(REG[rt]<<16)|(REG[rd]<<11)|(sh<<6)|fn)
    def label(name): labels[name]=len(words)
    def br(op, rs, rt, target):
        fixups.append((len(words),target)); i(op,rt,rs,0)
    def nop(): words.append(0)
    label('run')
    i(36,'t0','a0',0)                 # RLE control
    i(9,'a0','a0',1)                  # load delay
    i(12,'t1','t0',127)
    br(4,'t1','z','next')             # stock accepts zero-length runs
    i(12,'t0','t0',128)
    label('byte')
    br(4,'t0','z','write')
    r(33,'t2','z','z')                # zero-run value
    i(36,'t2','a0',0)                 # literal
    i(9,'a0','a0',1)                  # load delay
    label('write')
    i(40,'t2','a1',0)
    i(9,'t1','t1',-1)
    br(5,'t1','z','byte')
    i(9,'a1','a1',1)
    label('next')
    r(43,'t0','a1','a2')              # stock continues until >= 156 bytes
    br(5,'t0','z','run')
    r(33,'v0','a0','z')               # stock return: source end
    # Override only when a previously validated DBGC pointer is published.
    br(4,'t3','z','return')
    r(33,'t5','t3','t6')
    i(36,'t5','t5',12)
    r(0,'t4','z','t4',3)              # 24*preset (load delay)
    i(12,'t5','t5',63)                # cap mask to six channels
    br(4,'t5','z','return')
    r(33,'t4','t4','t3')
    i(9,'t4','t4',88)
    label('override')
    i(12,'t0','t5',1)
    br(4,'t0','z','skip')
    r(2,'t5','z','t5',1)
    i(35,'t0','t4',0)
    nop()                            # R3000 load delay
    i(43,'t0','t7',0)
    label('skip')
    i(9,'t4','t4',4)
    br(5,'t5','z','override')
    i(9,'t7','t7',24)
    label('return')
    r(8,'z','ra','z')
    nop()
    assert START+len(words)*4 == ENTRY
    # Preserve entry address and stock source lookup; no stack frame needed.
    r(0,'t0','z','a0',1)
    i(15,'t1','z',0x8009)
    r(33,'t0','t0','t1')
    i(37,'t2','t0',0x91DC)
    r(33,'t6','a0','z')               # load delay, remember ID
    i(9,'t0','t1',0x85C0)
    r(33,'a0','t2','t0')
    r(33,'t7','a1','z')
    i(9,'a2','a1',156)
    i(15,'t3','z',0x8001)
    i(35,'t3','t3',POINTER)
    r(0,'t4','z','t6',1)              # load delay
    words.append(0x08000000|((START>>2)&0x3ffffff))
    r(33,'t4','t4','t6')
    nop()                            # unreachable
    assert START+len(words)*4 == POINTER
    nop()                            # reserved data word: null pointer at boot
    assert START+len(words)*4 == END
    for index,target in fixups:
        words[index]|=(labels[target]-index-1)&65535
    return struct.pack('<'+'I'*len(words),*words)


def patch_executable(data):
    if hashlib.sha256(data).hexdigest()!=EXPECTED['SLUS_009.63']:
        raise ValueError('not verified USA retail SLUS_009.63')
    return data[:START-EXE_BASE]+program()+data[END-EXE_BASE:]


def data_records(data,lba=LBA):
    pos,stop=START-EXE_BASE,END-EXE_BASE
    while pos<stop:
        sector=pos//2048
        end=min(stop,(sector+1)*2048)
        yield (lba+sector)*2352+24+pos%2048,data[pos:end]
        pos=end


def named_ppf(records,undo=False):
    data=ppf(records)
    name='Mayhem USA Resident Camera R1'+(' Undo' if undo else ' Test')
    return data[:6]+name.encode().ljust(50,b' ')+data[56:]


def build(exe):
    new=patch_executable(exe)
    return named_ppf(data_records(new)),named_ppf(data_records(exe),True)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe',type=Path)
    parser.add_argument('out',type=Path)
    args=parser.parse_args()
    patch,undo=build(args.exe.read_bytes())
    args.out.mkdir(parents=True,exist_ok=True)
    for name,data in [('Mayhem-USA-Camera-Resident-R1-Test.ppf',patch),('Mayhem-USA-Camera-Resident-R1-Test-Undo.ppf',undo)]:
        (args.out/name).write_bytes(data)
