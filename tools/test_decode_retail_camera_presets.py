import unittest
from pathlib import Path
from decode_retail_camera_presets import decode_record, decode_executable, COUNT, SIZE


class Presets(unittest.TestCase):
    def test_runs(self):
        data, end = decode_record(bytes([0x82, 12, 34, 127, 27]), 0)
        self.assertEqual(data, bytes([12, 34]) + bytes(154))
        self.assertEqual(end, 5)

    def test_invalid(self):
        for data in (b"", b"\x00", b"\xff", bytes([127, 30])):
            with self.subTest(data=data), self.assertRaises(ValueError):
                decode_record(data, 0)

    def test_wrong_revision(self):
        with self.assertRaises(ValueError):
            decode_executable(b"PS-X EXE")

    def test_real_executable(self):
        exe = Path("upload/01-SLUS_009.63")
        if not exe.is_file():
            self.skipTest("local USA retail research executable not supplied")
        rows = decode_executable(exe.read_bytes())
        self.assertEqual(len(rows), COUNT)
        self.assertEqual([r["preset"] for r in rows], list(range(COUNT)))
        self.assertTrue(all(len(bytes.fromhex(r["decoded_hex"])) == SIZE for r in rows))
        self.assertEqual(rows[2]["packed_offset"], 0x52)
        self.assertEqual(rows[75]["packed_offset"], 0xBF9)


if __name__ == "__main__":
    unittest.main()
