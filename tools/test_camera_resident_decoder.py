"""Verify the replacement decoder, PPF boundary, and undo before live testing."""
import struct
import unittest
from pathlib import Path
import camera_override_note as n
from build_camera_resident_decoder_ppf import START, ENTRY, END, POINTER, EXE_BASE, LBA, program, build
from test_camera_override_note import execute

def parse_ppf(data):
    assert data[:6]==b'PPF10\0'
    pos=56
    while pos<len(data):
        offset,size=struct.unpack_from('<IB',data,pos)
        pos+=5
        assert size and pos+size<=len(data)
        yield offset,data[pos:pos+size]
        pos+=size

class Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.exe=Path('upload/01-SLUS_009.63').read_bytes()
        cls.rows=n.decode_executable(cls.exe)
    def test_static_references(self):
        base=0x80010000
        expected={0x80016BB4:START,0x800180A8:ENTRY,0x80018A18:ENTRY,0x80019468:ENTRY}
        found={}
        for path,address,header in [(Path('upload/01-SLUS_009.63'),base,2048),
          (Path('upload/02-GAME.OVR'),0x800B08E0,0),(Path('upload/03-FLUFF.OVR'),0x800B08E0,0)]:
            dat=path.read_bytes()[header:]
            for idx,(w,) in enumerate(struct.iter_unpack('<I',dat)):
                pc=address+4*idx
                if w>>26 in (2,3):
                    dest=(pc&0xf0000000)|((w&0x3ffffff)<<2)
                    if START<=dest<END and not START<=pc<END: found[pc]=dest
                # Raw literal pointer scan; checks direct indirect-call candidates.
                if START<=w<END and w%4==0:
                    self.fail(f'raw pointer into reclaimed routines at {pc:#x}: {w:#x}')
        self.assertEqual(found,{k:v for k,v in expected.items() if k>=END})
    def test_stock_equivalence(self):
        payload=n.pack({})
        for row in self.rows:
            index=row['preset']
            stock=bytes.fromhex(row['decoded_hex'])
            result=execute(index,bytes([0xa5])*n.SIZE,payload,False,self.exe,resident=True)
            self.assertEqual(result,(stock,[]))
            self.assertEqual(execute(index,bytes(n.SIZE),payload,True,self.exe,resident=True),(stock,[]))
    def test_all_masks_and_presets(self):
        for mask in range(64):
            edits={p:{field:(0,-2147483648,2147483647,-1,65536,-65536)[j]
                        for j,field in enumerate(n.FIELDS) if mask&(1<<j)}
                   for p in range(n.COUNT)}
            payload=n.pack(edits)
            for row in self.rows:
                p=row['preset']
                stock=bytes.fromhex(row['decoded_hex'])
                got,stores=execute(p,bytes(n.SIZE),payload,True,self.exe,resident=True)
                self.assertEqual(got,n.apply(stock,p,edits))
                self.assertEqual(stores,[24*j for j in range(6) if mask&(1<<j)])
    def test_ppf_undo(self):
        patch,undo=build(self.exe)
        def apply(buf,ppf):
            for off,data in parse_ppf(ppf):
                lba, within=divmod(off,2352)
                self.assertTrue(24<=within<=2072-len(data))
                loc=(lba-LBA)*2048+within-24
                self.assertTrue(START-EXE_BASE<=loc<=END-EXE_BASE-len(data))
                buf[loc:loc+len(data)]=data
        copy=bytearray(self.exe)
        apply(copy,patch)
        self.assertEqual(copy[START-EXE_BASE:END-EXE_BASE],program())
        self.assertEqual(copy[POINTER-EXE_BASE:END-EXE_BASE],bytes(4))
        self.assertEqual(copy[:START-EXE_BASE],self.exe[:START-EXE_BASE])
        self.assertEqual(copy[END-EXE_BASE:],self.exe[END-EXE_BASE:])
        apply(copy,undo)
        self.assertEqual(copy,self.exe)
    def test_v8e_nonoverlap(self):
        cases=list(Path('chat_files').glob('*/Mayhem-USA-Camera-Debug-Menu-V8E*.ppf'))
        if not cases: self.skipTest('user V8E files unavailable')
        patch,undo=build(self.exe)
        resident={off+i for off,data in parse_ppf(patch) for i in range(len(data))}
        for p in cases:
            existing={off+i for off,data in parse_ppf(p.read_bytes()) for i in range(len(data))}
            self.assertFalse(resident&existing,p.name)

if __name__=='__main__': unittest.main(verbosity=2)
