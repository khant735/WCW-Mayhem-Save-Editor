import struct
import unittest
from build_cage_measured_fit import code, checksum, VERTEX_HASH, CAVE
from test_cage_apron_fit import FitCPU, make_model

class MeasuredCPU(FitCPU):
    def __init__(self,data,expected=VERTEX_HASH,mid=175,null=False):
        super().__init__(data,mid,null)
        self.mem.update({CAVE+i:x for i,x in enumerate(code(expected))})

def expected_bytes(data):
    changed=bytearray(data)
    for j in range(120):
        off=60+j*8; x,y,z,w=struct.unpack_from('<hhhh',data,off)
        struct.pack_into('<h',changed,off,-950+((x+1049)*59349>>16))
        struct.pack_into('<h',changed,off+4,-949+((z+1046)*59428>>16))
    return bytes(changed)

class Test(unittest.TestCase):
    def test_synthetic(self):
        raw=bytearray(make_model([(-1049,395,-1046),(1048,1347,1046)]+[(j-60,395+j,j-60) for j in range(118)]))
        struct.pack_into('<I',raw,12,1820)
        raw=bytes(raw); h=checksum(raw)
        cpu=MeasuredCPU(raw,h); fitted=cpu.run()
        self.assertEqual(fitted,expected_bytes(raw))
        writes=[(a-cpu.model,n) for a,n in cpu.writes if cpu.model<=a<cpu.model+len(raw)]
        self.assertEqual(sorted(writes),sorted((60+j*8+k,2) for j in range(120) for k in (0,4)))
        for bad,mid,null in [(fitted,175,False),(raw,174,False),(raw,175,True),(raw,175,False)]:
            expected=h if bad!=raw or mid!=175 or null else h^1
            cpu=MeasuredCPU(bad,expected,mid,null); self.assertEqual(cpu.run(),bad)
            self.assertFalse(any(cpu.model<=a<cpu.model+len(bad) for a,n in cpu.writes))
        for off in (0,4,8,12,36,40,62):
            bad=bytearray(raw); bad[off]^=1
            self.assertEqual(MeasuredCPU(bytes(bad),h).run(),bad)

if __name__=='__main__': unittest.main()
