import struct
import unittest
from compare_arena_assets import (canonical, compare_models, binary_similarity, floor_overlap,
                                  decode_p3o, ptl, shpp, big_members)

def model(vertices, faces):
    return dict(vertices=vertices,groups=[(0,len(vertices))],materials=[],faces=faces)
def face(points, uv=(), material=None, name=None):
    return dict(xyz=tuple(points),uv=tuple(uv),material=material,name=name,packet=b'a',other=b'b')
class CompareTests(unittest.TestCase):
    def test_reordered_coordinates_and_uv(self):
        p=((0,0,0),(2,0,0),(2,0,2),(0,0,2))
        uv=((0,0),(1,0),(1,1),(0,1))
        a=model(list(p),[face(p,uv,(0,0),'a')])
        b=model(list(reversed(p)),[face(p[::-1],uv[::-1],(1,1),'b')])
        q=compare_models(a,b)
        self.assertEqual(q['shared_xyz_records'],4)
        self.assertEqual(q['exact_faces'],1)
        self.assertEqual(q['shared_textured_geometry_and_uv'],1)
        self.assertEqual(q['shared_textured_geometry_uv_material_name'],0)
        self.assertEqual(q['shared_group_xyz_multisets'],1)
    def test_retriangulated_floor(self):
        p=((0,0,0),(2,0,0),(2,0,2),(0,0,2))
        a=model(list(p),[face(p)])
        b=model(list(p),[face(p[:3]),face((p[0],p[2],p[3]))])
        self.assertEqual(compare_models(a,b)['exact_faces'],0)
        try: import PIL
        except ImportError: self.skipTest('Pillow missing')
        q=floor_overlap(a,b,32)
        self.assertEqual(q['overlap_percent'],100)
        self.assertEqual(q['nitro_pixels'],q['mayhem_pixels'])
        self.assertEqual(q['nitro_pixels'],q['shared_pixels'])
    def test_binary_denominator(self):
        self.assertEqual(binary_similarity(b'abc',b'abcd')['percent'],75)
    def test_invalid_headers(self):
        for parser in (decode_p3o,ptl,shpp,big_members):
            with self.assertRaises(ValueError): parser(b'abcd')
    def test_shifted_material_table(self):
        # One textured triangle with a 36-byte auxiliary record after the
        # paired packets. The independent header pointer locates its name.
        h=32; v=h+24; idx=v+24; first=idx+8; second=first+40
        end=second+40; tail=end+36
        b=bytearray(tail+17)
        struct.pack_into('<4H',b,0,0x163,1,1,3)
        struct.pack_into('<5I',b,8,v,first,first,second,end)
        struct.pack_into('<I',b,28,tail|(1<<24))
        struct.pack_into('<3I',b,h,3,v,first)
        struct.pack_into('<HHII',b,h+12,1,1,idx,0)
        struct.pack_into('<4H',b,idx,0,4,8,0)
        for packet in (first,second):
            b[packet+7]=0x34
        b[end:tail]=bytes([0xcd])*36
        b[tail:tail+4]=b'test'
        m=decode_p3o(bytes(b))
        self.assertEqual(m['materials'],['test'])
        self.assertEqual(m['faces'][0]['name'],'test')
        struct.pack_into('<I',b,28,1|(1<<24))
        with self.assertRaises(ValueError): decode_p3o(bytes(b))
    def test_ptl_tim(self):
        tim=struct.pack('<II',16,2)+struct.pack('<IHHHHH',14,0,0,1,1,0x1234)
        entry=bytearray(32);entry[:4]=b'test';struct.pack_into('<I',entry,20,36)
        rec=ptl(struct.pack('<HH',1,0x5029)+entry+tim)
        self.assertEqual(rec[0]['name'],'test');self.assertEqual(rec[0]['bytes'],len(tim))
    def test_shpp_frame_directory(self):
        frame=struct.pack('<IHH',0x42,8,8)+b'\0'*8
        blob=b'SHPP'+struct.pack('<III',24+len(frame),1,0)+b'1.bm'+struct.pack('<I',24)+frame
        self.assertEqual(shpp(blob)[0]['width'],8)
if __name__=='__main__': unittest.main()

