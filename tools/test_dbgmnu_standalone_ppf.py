"""Standalone installation, exact rollback and optional sector repair tests."""
import unittest
from pathlib import Path
import build_dbgmnu_standalone_ppf as s
from build_camera_hud_ppf import repair

def fixtures():
    files={n:Path(p).read_bytes() for n,p in (
        ("SLUS_009.63","upload/01-SLUS_009.63"),
        ("GAME.OVR","upload/02-GAME.OVR"),
        ("FLUFF.OVR","upload/03-FLUFF.OVR"))}
    pairs=[]
    for n,_,_ in s.STAGES:
        paths=[n+".ppf",n+"-Undo.ppf"]
        pairs.append(tuple((Path("patches",p) if Path("patches",p).exists()
                            else next(Path("chat_files").glob("*/"+p))).read_bytes() for p in paths))
    return files,pairs

class Tests(unittest.TestCase):
    def test_full_staged_equivalence_and_stock_undo(self):
        files,pairs=fixtures()
        patch,undo,final,diffs=s.build(files,pairs)
        expected=files
        # R2 includes R1, so the actual four-stage installation is identical.
        for i in (0,2,3,4):expected=s.apply(expected,pairs[i][0])
        self.assertEqual(final,expected)
        self.assertEqual(s.apply(files,patch),expected)
        self.assertEqual(s.apply(expected,undo),files)
        self.assertEqual(s.apply(expected,patch),expected)
        self.assertEqual(expected["FLUFF.OVR"],files["FLUFF.OVR"])
        self.assertEqual(len(diffs),1702)
        for data in (patch,undo):
            positions=[o+i for o,c in s.parse(data) for i in range(len(c))]
            self.assertEqual(positions,sorted(set(positions)))
        self.assertEqual(patch,Path("patches",s.NAME+".ppf").read_bytes())
        self.assertEqual(undo,Path("patches",s.NAME+"-Undo.ppf").read_bytes())

    def test_wrong_revision_rejected(self):
        files,pairs=fixtures()
        bad=dict(files);bad["GAME.OVR"]=b"wrong"
        with self.assertRaises(ValueError):s.build(bad,pairs)
        corrupted=list(pairs);corrupted[0]=(b"bad",pairs[0][1])
        with self.assertRaises(ValueError):s.build(files,corrupted)

    def test_synthetic_raw_sector_repair(self):
        files,pairs=fixtures()
        _,_,_,diffs=s.build(files,pairs)
        # Synthetic sector headers, authentic original data at verified LBAs.
        class Raw:
            def __init__(self):self.sectors={}
            def seek(self,offset):self.offset=offset
            def read(self,n):return self.sectors[self.offset]
        raw=Raw()
        for sector in {off//2352 for off in diffs}:
            for name,lba in s.LBAS.items():
                pos=(sector-lba)*2048
                if 0<=pos<len(files[name]):break
            data=files[name][pos:pos+2048].ljust(2048,b"\0")
            header=b"\0"+b"\xff"*10+b"\0"+b"\0\0\0\2"+bytes(8)
            raw.sectors[sector*2352]=repair(header+data+bytes(280))
        patch,undo,_,_=s.build(files,pairs,raw)
        def apply(sectors,ppf):
            updated={o:bytearray(d) for o,d in sectors.items()}
            for off,c in s.parse(ppf):
                base=off//2352*2352;p=off-base
                updated[base][p:p+len(c)]=c
            return {o:bytes(d) for o,d in updated.items()}
        updated=apply(raw.sectors,patch)
        for d in updated.values():self.assertEqual(repair(d),d)
        self.assertEqual(apply(updated,undo),raw.sectors)

if __name__=="__main__":unittest.main()
