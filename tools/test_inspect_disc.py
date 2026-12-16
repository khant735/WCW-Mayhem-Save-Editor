import io
import struct
import unittest
from inspect_disc import Disc, big_entries, rebuild_big, shpp_entries, walk


class InventoryTests(unittest.TestCase):
    def test_unpadded_big_size_and_alignment(self):
        data = rebuild_big([("x", b"123"), ("abc", b"56789")])
        self.assertEqual(struct.unpack_from(">I", data, 4)[0], 46)
        rows = list(big_entries(data))
        self.assertEqual([r[1] for r in rows], [40, 48])
        self.assertEqual(rebuild_big([(n, data[o:o+s]) for n,o,s in rows]), data)
        self.assertEqual(len(data), 53)

    def test_nested(self):
        child = rebuild_big([("x", b"123")])
        parent = rebuild_big([("child.big", child)])
        self.assertEqual([r[0] for r in walk(parent,"root")],
                         ["root/child.big", "root/child.big/x"])

    def test_invalid_member_bounds(self):
        data = bytearray(rebuild_big([("x", b"abc")]))
        struct.pack_into(">I", data, 16, len(data))
        with self.assertRaises(ValueError):
            list(big_entries(data))

    def test_shpp(self):
        d = b"SHPP" + struct.pack("<II", 25, 1) + b"GIMX" + b"test" + struct.pack("<I",24) + b"x"
        self.assertEqual(list(shpp_entries(d)), [("test",24)])
        with self.assertRaises(ValueError):
            list(shpp_entries(d[:-1]))

    def test_sector(self):
        raw = b"\0" + b"\xff"*10 + b"\0" + b"\0\0\0\x02" + b"\0\0\x08\0"*2 + b"x"*2048 + b"\0"*280
        disc = Disc(io.BytesIO(raw), len(raw))
        self.assertEqual(disc.read(0, 3), b"xxx")
        with self.assertRaises(ValueError):
            disc.read(0,2049)
        bad = raw[:18]+b"\x20"+raw[19:22]+b"\x20"+raw[23:]
        with self.assertRaises(ValueError):
            Disc(io.BytesIO(bad),len(bad)).sector(0)


if __name__ == "__main__":
    unittest.main()
