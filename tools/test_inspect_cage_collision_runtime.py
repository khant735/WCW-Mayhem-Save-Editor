import struct
import unittest
from inspect_cage_collision_runtime import (
    ACTOR_BASE, BASE, SIGNATURE, STRIDE, TABLE, inspect, region,
)


class CollisionSnapshotTests(unittest.TestCase):
    def setUp(self):
        self.ram = bytearray(0x200000)
        def word(a, v):
            struct.pack_into("<I", self.ram, a-BASE, v)
        for a, v in SIGNATURE.items():
            word(a, v)
        for slot in range(4):
            p = ACTOR_BASE + slot * STRIDE
            word(TABLE + slot*4, p)
            struct.pack_into("<hhhh", self.ram, p+4-BASE, slot, -760, 952, 400)
        word(ACTOR_BASE+0x17C, ACTOR_BASE+STRIDE)
        word(ACTOR_BASE+STRIDE+0x17C, ACTOR_BASE)
        word(ACTOR_BASE+0x68, 3)

    def test_region_edges(self):
        for x, z, expected in [(760,-760,1),(-761,0,3),(952,0,3),
                               (0,-953,2),(953,952,2)]:
            self.assertEqual(region(x,z),expected)

    def test_snapshot(self):
        rows = inspect(self.ram)
        self.assertEqual(len(rows),2)
        self.assertEqual(rows[0]["coordinate_region"],3)
        self.assertEqual(rows[0]["current_state"],3)
        self.assertEqual(rows[0]["y"],400)

    def test_reject_wrong_overlay(self):
        self.ram[0x800CC3B4-BASE] ^= 1
        with self.assertRaises(ValueError):
            inspect(self.ram)

    def test_reject_wrong_pointer(self):
        self.ram[TABLE-BASE] ^= 1
        with self.assertRaises(ValueError):
            inspect(self.ram)

    def test_reject_wrong_length(self):
        with self.assertRaises(ValueError):
            inspect(self.ram[:-1])


if __name__ == "__main__":
    unittest.main()
