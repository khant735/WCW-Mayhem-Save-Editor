import struct
import unittest
from mayhem_caw_tables import (Image, GROUP_TABLE, PRESET_TABLE, FLUFF_BASE,
                               MENU_FILE_OFFSET, exe_image, inspect)


def fixture():
    base = 0x80010000
    main = bytearray(0x90000)
    fluff = bytearray(0x40000)
    def put(buf, origin, address, fmt, *values):
        struct.pack_into(fmt, buf, address-origin, *values)
    for group in range(11):
        desc = base + 0x1000 + group * 8
        rows = base + 0x2000 + group * 0x50
        count = 10 if group < 4 else 9
        put(main, base, GROUP_TABLE + group * 4, '<I', desc)
        put(main, base, desc, '<II', count, rows)
        for layer in range(count):
            put(main, base, rows + layer * 5, '<B4s', layer, b'xy\0\0')
    for index in range(13):
        pointer = base + 0x4000 + index * 8
        put(main, base, PRESET_TABLE + index * 8, '<b3xI', -1 if index == 0 else 1, pointer)
        put(main, base, pointer, '<BB B', 7, 0xFE, 0xFF)
    # 42 descriptors, selected template descriptor count 13. All other
    # counts are artificial, summing to the independently recorded total.
    counts = [0, 0, 15, 13] + [15]*11 + [14]*29 + [0]*16
    assert len(counts) == 60 and sum(counts) == 599
    for index, count in enumerate(counts):
        ptr = FLUFF_BASE + (0x33E90 if index == 3 else 0x2000 + index * 0x100)
        put(fluff, FLUFF_BASE, FLUFF_BASE + MENU_FILE_OFFSET + index * 8, '<II', count, ptr)
        for n in range(count):
            string = FLUFF_BASE + 0x8000 + index * 0x100 + n * 8
            put(fluff, FLUFF_BASE, ptr+n*4, '<I', string)
            put(fluff, FLUFF_BASE, string, '<8s', f'{index}:{n}'.encode())
    for index in range(7):
        ptr = base + 0x6000 + index * 32
        string = base + 0x7000 + index * 16
        put(main, base, 0x8008CEC8 + index * 4, '<I', ptr)
        put(main, base, ptr, '<II', string, 1)
        put(main, base, string, '<8s', b'TEST')
    return main, fluff, base


class Tests(unittest.TestCase):
    def test_all_rows(self):
        m, f, b = fixture()
        r = inspect(Image(m, b), Image(f, FLUFF_BASE))
        self.assertEqual(len(r['groups']), 11)
        self.assertEqual([l['save_record_offset'] for g in r['groups'] for l in g['layers']], list(range(0x70, 0xD7)))
        self.assertEqual(len(r['presets']), 13)
        self.assertEqual(r['presets'][0]['initial_base_selector'], -1)
        self.assertEqual(r['presets'][0]['overrides'], [{'parameter': 7, 'signed_value': -2, 'raw_value': 254}])
        self.assertEqual(r['presets'][12]['menu_name'], '3:12')
        self.assertEqual(sum(len(t['labels']) for t in r['menus']), 599)

    def test_outside_image_pointer(self):
        m, f, b = fixture()
        struct.pack_into('<I', m, GROUP_TABLE-b, 0x90000000)
        with self.assertRaises(ValueError):
            inspect(Image(m, b), Image(f, FLUFF_BASE))

    def test_bad_preset_parameter(self):
        m, f, b = fixture()
        m[0x4000] = 60
        with self.assertRaises(ValueError):
            inspect(Image(m, b), Image(f, FLUFF_BASE))

    def test_bad_menu_count(self):
        m, f, b = fixture()
        struct.pack_into('<I', f, MENU_FILE_OFFSET+3*8, 14)
        with self.assertRaises(ValueError):
            inspect(Image(m, b), Image(f, FLUFF_BASE))

    def test_exe_header(self):
        header = bytearray(0x800)
        header[:8] = b'PS-X EXE'
        struct.pack_into('<II', header, 0x18, 0x80010000, 4)
        self.assertEqual(exe_image(header+b'abcd').read(0x80010000, 4), b'abcd')
        with self.assertRaises(ValueError):
            exe_image(header+b'ab')


if __name__ == '__main__':
    unittest.main()
