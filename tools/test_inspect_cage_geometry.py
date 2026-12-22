import struct
import unittest
from inspect_cage_geometry import model_geometry, pmc_ids, ram_ids


class CageInspectionTests(unittest.TestCase):
    def test_model(self):
        data = bytearray(100)
        data[:4] = b"\x63\x01\x01\x00"
        struct.pack_into("<HHII", data, 4, 1, 3, 60, 84)
        struct.pack_into("<II", data, 36, 3, 60)
        for i, p in enumerate([(-950, 394, 950), (950, 831, -950), (0, 394, 0)]):
            struct.pack_into("<hhhH", data, 60+i*8, *p, 0)
        g = model_geometry(data)
        self.assertEqual(g["bounds"]["y"], [394, 831])
        self.assertEqual(g["y_levels"][0]["vertices"], 2)
        struct.pack_into("<I", data, 40, 64)
        with self.assertRaises(ValueError):
            model_geometry(data)

    def test_pmc_both_directory_types(self):
        for kind, stride, numbered in ((0, 12, True), (1, 4, True), (1, 4, False)):
            footer = 344
            extent = footer + (8 if numbered else 4)
            data = bytearray(40 + 2 * extent)
            struct.pack_into("<HB", data, 0, 2, kind)
            for j, (offset, aid) in enumerate(((40, 569), (40+extent, 0))):
                struct.pack_into("<I", data, 4+j*stride, offset)
                struct.pack_into("<HH", data, offset, 0x105, footer)
                t = offset+footer
                if numbered:
                    struct.pack_into("<HH", data, t, aid, extent)
                    t += 4
                data[t:t+4] = bytes((11, 2, 0, 10))
            result = pmc_ids(data)
            self.assertEqual(result["ids"], [569, 0] if numbered else [])
            self.assertEqual(result["unnumbered_records"], 0 if numbered else 2)
            data[-1] = 0
            with self.assertRaises(ValueError):
                pmc_ids(data)

    def test_ram(self):
        data = bytearray(2*1024*1024)
        struct.pack_into("<I", data, 0xA6260+569*4, 0x80100000)
        self.assertEqual(ram_ids(data), [569])
        struct.pack_into("<I", data, 0xA6260, 1)
        with self.assertRaises(ValueError):
            ram_ids(data)


if __name__ == "__main__":
    unittest.main()
