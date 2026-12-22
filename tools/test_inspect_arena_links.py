import struct
import unittest
from inspect_arena_links import records, memory_reader, selectors, RECORDS


class ArenaLinksTests(unittest.TestCase):
    def test_records(self):
        offset = RECORDS * 12
        data = struct.pack('<III', offset, 2, offset + 6) * RECORDS
        data += b'a.p3o\0one.ptl\0two.ptl\0'
        self.assertEqual(records(data)[175], ('a.p3o', ['one.ptl', 'two.ptl']))
        with self.assertRaises(ValueError):
            records(data[:-1])

    def test_selectors(self):
        base = 0x80000000
        ram = bytearray(0x100000)
        def put(addr, fmt, *vals):
            struct.pack_into(fmt, ram, addr - base, *vals)
        put(0x80089B10, '<I', 0x80090000)
        put(0x80090000, '<I', 0x80090100)
        ram[0x90100:0x90109] = b'mat0.ptl\0'
        put(0x80089B14, '<18H', *([2] * 18))
        put(0x80089AE4, '<18H', *([3] * 18))
        links = [('ring.p3o', ['ring.ptl']), ('arenal.p3o', ['arenal.ptl']),
                 ('arenah.p3o', ['arenah.ptl']), ('arenab.p3o', [])]
        rows = list(selectors(memory_reader(ram, base), links))
        self.assertEqual(len(rows), 18)
        self.assertEqual(rows[0], (0, 'mat0.ptl', '2: arenah.p3o [arenah.ptl]',
                                   '1: arenal.p3o [arenal.ptl]', '3: arenab.p3o [no explicit PTL]'))
        self.assertEqual(rows[1][1], '(default)')

    def test_bounds(self):
        read = memory_reader(b'abc', 0x1000)
        self.assertEqual(read(0x1001, 2), b'bc')
        with self.assertRaises(ValueError):
            read(0xfff, 2)
        with self.assertRaises(ValueError):
            read(0x1002, 2)


if __name__ == '__main__':
    unittest.main()
