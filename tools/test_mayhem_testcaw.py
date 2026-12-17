import hashlib
import struct
import unittest
from unittest.mock import patch
import mayhem_testcaw as m

class TestCaw(unittest.TestCase):
    def fixture(self):
        b = bytearray(131072)
        b[m.RECORD:m.RECORD+8] = b"TESTCAW\x00"
        struct.pack_into("<H", b, m.TEMPLATE, 0x2e)
        b[m.RECORD+0x44:m.RECORD+0xd8] = bytes(range(0x94))
        for offset, size in (m.SETTINGS, m.CAWS):
            b[offset+2:offset+4] = b"\x38\x01"
            struct.pack_into("<H", b, offset, m.crc16(b[offset+2:offset+size]))
        return bytes(b)

    def test_crc_reference(self):
        self.assertEqual(m.crc16(b""), 0xfbea)
        self.assertEqual(m.crc16(b"123456789"), 0x28c4)

    def test_probes(self):
        original = self.fixture()
        with patch.object(m, "SOURCE_SHA", hashlib.sha256(original).hexdigest()):
            for _, name, template in m.PROBES:
                result = m.build(original, name, template)
                self.assertEqual(result[m.RECORD:m.RECORD+16].rstrip(b"\0"), name.encode())
                self.assertEqual(struct.unpack_from("<H", result, m.TEMPLATE)[0], 0x2e if template is None else template)
                self.assertTrue(m.check_section(result, m.CAWS))
                self.assertEqual(result[:m.CAWS[0]], original[:m.CAWS[0]])
                self.assertEqual(result[m.RECORD+0x44:], original[m.RECORD+0x44:])
    def test_altered_source_rejected(self):
        with self.assertRaises(ValueError):
            m.build(self.fixture(), "MENG", 0x16)

if __name__ == "__main__":
    unittest.main()
