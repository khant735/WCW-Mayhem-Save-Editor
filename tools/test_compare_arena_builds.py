import struct
import unittest
from compare_arena_builds import tim_indexed8, compare_texture, slot_matches
from compare_arena_assets import sha

def fixture(i0=1,i1=2,color=31):
    palette=[0]*256;palette[1]=color;palette[2]=0x8000
    return (struct.pack('<II',16,9)+struct.pack('<I4H',524,0,0,256,1)+
            struct.pack('<256H',*palette)+struct.pack('<I4H',14,0,0,1,1)+bytes((i0,i1)))
class CompareBuildTests(unittest.TestCase):
    def test_indexed8_rgba(self):
        info,pixels=tim_indexed8(fixture())
        self.assertEqual((info['width'],info['height']),(2,1))
        self.assertEqual(pixels,bytes((255,0,0,255,0,0,0,255)))
    def test_same_indices_different_palette(self):
        a,b=fixture(),fixture(color=31<<5)
        ai,ap=tim_indexed8(a);bi,bp=tim_indexed8(b)
        q=compare_texture(({**ai,'name':'a','sha256':sha(a)},ap),({**bi,'name':'b','sha256':sha(b)},bp))
        self.assertTrue(q['same_indices']);self.assertFalse(q['same_palette'])
        self.assertEqual(q['equal_rgba_pixels'],1);self.assertFalse(q['same_rgba'])
    def test_invalid_tim(self):
        with self.assertRaises(ValueError):tim_indexed8(fixture()[:-1])
    def test_slot_match(self):
        m={'faces':[{'material':(1,0),'name':'a'},{'material':(0,1),'name':'b'},{'material':None}]}
        self.assertEqual(slot_matches(m,{'a':({'slot':1},b''),'b':({'slot':0},b'')}),2)
        self.assertEqual(slot_matches(m,{'a':({'slot':0},b''),'b':({'slot':1},b'')}),0)
if __name__=='__main__':unittest.main()
