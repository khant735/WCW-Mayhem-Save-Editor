import hashlib
import tempfile
import unittest
from pathlib import Path
from build_mayhem_exact_disc_restore import make
from build_mayhem_master_restore import parse

class Test(unittest.TestCase):
    def test_exact_patch(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);good=p/"good.bin";bad=p/"bad.bin";out=p/"restore.ppf"
            data=bytes(range(256))*294
            self.assertEqual(len(data)%2352,0)
            altered=bytearray(data)
            for j in list(range(100,1000))+[0,2047,2072,2351,len(data)-1]:
                altered[j]^=255
            good.write_bytes(data);bad.write_bytes(altered)
            count,sha=make(good,bad,out,validate=False)
            self.assertEqual(count,905)
            for off,v in parse(out.read_bytes()).items():altered[off]=v
            self.assertEqual(altered,data)
            self.assertEqual(sha,hashlib.sha256(data).hexdigest())
    def test_size_mismatch(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);a=p/"a";b=p/"b";a.write_bytes(bytes(2352));b.write_bytes(bytes(4704))
            with self.assertRaises(ValueError):make(a,b,p/"x.ppf",validate=False)

if __name__=="__main__":unittest.main()
