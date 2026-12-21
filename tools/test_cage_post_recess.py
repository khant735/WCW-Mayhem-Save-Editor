"""Run exact generated leaf machine words; verify four corners and return delay slot."""
import unittest
import struct
from build_cage_post_recess import body, RECESS, ROPE_OLD

def run(slot):
    obj=bytearray(range(32));reg=[0]*32
    reg[4]=0x80100000;reg[5]=0;reg[16]=slot;reg[31]=0x8001DA64
    old=reg[:]; words=struct.unpack("<14I",body()); writes=[];ret=None
    for j,w in enumerate(words):
        op=w>>26;rs=w>>21&31;rt=w>>16&31;rd=w>>11&31;sh=w>>6&31;fn=w&63
        x,y=reg[rs],reg[rt];imm=w&65535
        if op==0:
            if fn==2:reg[rd]=y>>sh
            elif fn==0:reg[rd]=y<<sh&0xffffffff
            elif fn==38:reg[rd]=x^y
            elif fn==8:ret=x;assert j==len(words)-2
            else:raise AssertionError(hex(w))
        elif op==12:reg[rt]=x&imm
        elif op==14:reg[rt]=x^imm
        elif op==9:reg[rt]=(x+(imm-65536 if imm&32768 else imm))&0xffffffff
        elif op in (40,41):
            off=x+imm-old[4];n=1 if op==40 else 2
            obj[off:off+n]=(y&((1<<(8*n))-1)).to_bytes(n,"little");writes.append((off,n))
        else:raise AssertionError(hex(w))
        reg[0]=0
    assert ret==old[31] and all(reg[i]==old[i] for i in range(32) if i not in (8,9))
    return obj,writes

class Test(unittest.TestCase):
    def test_four_corners(self):
        for slot,(x,z) in zip(range(0x80099ff8,0x8009a008,4),[(-32,32),(32,32),(32,-32),(-32,-32)]):
            actual,writes=run(slot)
            expected=bytearray(range(32))
            struct.pack_into("<h",expected,0,x);struct.pack_into("<h",expected,4,z);expected[28]=0
            self.assertEqual(actual,expected)
            self.assertEqual(writes,[(0,2),(4,2),(28,1)])
    def test_rope_endpoints(self):
        revised=tuple(v-RECESS if v>0 else v+RECESS for v in ROPE_OLD[:8])+ROPE_OLD[8:]
        self.assertEqual(revised,(736,704,736,704,-736,-704,-736,-704,520,648,776,12))

if __name__=="__main__":unittest.main()
