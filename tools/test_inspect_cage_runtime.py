import struct
import unittest
from inspect_cage_runtime import inspect, BASE
import build_cage_apron_fit as apron
import build_cage_post_recess as recess
import build_cage_direct_probe as direct
import build_cage_position_probe as position
import build_cage_scale_probe as scale
from test_cage_scale_probe import model

class Test(unittest.TestCase):
    def test_simulated_fit(self):
        ram=bytearray(2*1024*1024)
        def put(a,b):ram[a-BASE:a-BASE+len(b)]=b
        put(apron.CAVE,apron.code())
        put(recess.CAVE,recess.body())
        for addr in apron.HOOKS:put(addr,apron.jal(apron.CAVE))
        for addr in recess.HOOKS:put(addr,scale.jal(recess.CAVE))
        for addr,_ in direct.SITES:put(addr,struct.pack("<I",direct.NEW))
        for addr,w in position.STOCK.items():put(addr,struct.pack("<I",w))
        put(recess.ROPE,struct.pack("<12i",736,704,736,704,-736,-704,-736,-704,520,648,776,12))
        # Synthetic fitted model in heap and a type-1 object attached to it.
        p,o=0x80110000,0x80108000
        data=bytearray(model([394+(i%2)*600 for i in range(120)]))
        for j in range(120):
            struct.pack_into("<h",data,60+j*8,-950 if j%2 else 949)
            struct.pack_into("<h",data,64+j*8,-949 if j%2 else 948)
        put(p,data)
        put(o+16,struct.pack("<I",p));put(o+30,b"\x01")
        r=inspect(ram)
        self.assertEqual(r["fit_code"],"apron-fit")
        self.assertEqual(r["old_position"],"stock")
        self.assertTrue(r["post_recess_code"] and r["direct_loader_active"])
        c=r["candidate_cages"][0]["attached_type1_candidates"][0]
        self.assertEqual(c["world_bounds"],{"x":[-950,949],"y":[394,994],"z":[-949,948]})
        # Move object down: world Y should reveal the retained old offset.
        put(o+2,struct.pack("<h",-394))
        self.assertEqual(inspect(ram)["candidate_cages"][0]["attached_type1_candidates"][0]["world_bounds"]["y"],[0,600])
        # Restore old scale code and recognize it rather than mislabel as fit.
        put(apron.CAVE,scale.code(150))
        self.assertEqual(inspect(ram)["fit_code"],"old 150% scale")

if __name__=="__main__":unittest.main()
