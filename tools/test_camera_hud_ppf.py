"""Instruction-level harness for the experimental camera HUD (not a PS1 emulator)."""
import struct
import unittest
from build_camera_hud_ppf import START, END, program, data_records, ppf, repair, BASE


def run_path(position, aim, projection, player=0, hidden=0, pointer=0x80088360):
    memory={}
    def put(addr,data):
        memory.update((addr+i,x) for i,x in enumerate(data))
    def get(addr,n):
        return bytes(memory.get(addr+i,0) for i in range(n))
    def store32(addr,num): put(addr,struct.pack('<I',num&0xffffffff))
    def signed(v,bits): return v-(1<<bits) if v&(1<<(bits-1)) else v
    put(START,program())
    store32(0x800883c8,pointer)
    put(0x80088384,struct.pack('<3h',*position))
    put(0x8008838c,struct.pack('<3h',*aim))
    store32(0x80099f80,projection)
    r=[0]*32; r[29]=0x801ff000; r[18]=player
    put(r[29]+0x308,bytes([hidden]))
    draws=[]; pc=START
    def cstring(addr):
        out=bytearray()
        while memory.get(addr,0):
            out.append(memory[addr]); addr+=1
        return out.decode('ascii')
    def simple(w):
        if w==0: return
        op=w>>26; rs=(w>>21)&31; rt=(w>>16)&31; imm=signed(w&65535,16)
        addr=(r[rs]+imm)&0xffffffff
        if op==15:r[rt]=(w&65535)<<16
        elif op==9:r[rt]=addr
        elif op in (33,35,36):
            n={33:2,35:4,36:1}[op];v=int.from_bytes(get(addr,n),'little')
            r[rt]=signed(v,n*8) if op==33 else v
        elif op==43:store32(addr,r[rt])
        else:raise AssertionError(hex(w))
    for _ in range(100):
        if pc==END:return draws
        w=int.from_bytes(get(pc,4),'little');op=w>>26
        if op in (2,3,4,5):
            if op in (4,5):
                eq=r[(w>>21)&31]==r[(w>>16)&31]
                target=pc+4+4*signed(w&65535,16) if eq==(op==4) else pc+8
            else:target=0x80000000|((w&0x3ffffff)<<2)
            simple(int.from_bytes(get(pc+4,4),'little'))
            if op==3:
                if target==0x8005d640:
                    fmt=cstring(r[5]); count=fmt.count('%d')
                    args=[signed(v&0xffffffff,32) for v in [r[6],r[7],int.from_bytes(get(r[29]+16,4),'little'),int.from_bytes(get(r[29]+20,4),'little')]]
                    put(r[4],(fmt%tuple(args[:count])).encode()+b'\0')
                elif target==0x80040d04:
                    draws.append((cstring(r[4]),r[5],r[6]))
                else:raise AssertionError(hex(target))
                # Caller's scratch registers may be clobbered.
                for i in range(2,16):r[i]=0xfeedface
                target=pc+8
            pc=target
        else:
            simple(w);pc+=4
    raise AssertionError('did not return to stamina path')


class TestHUD(unittest.TestCase):
    def test_snapshot_values(self):
        self.assertEqual(run_path((0,1766,-3072),(-926,-2643,8908),813),
                         [('CAM 0 1766 -3072',12,48),('AIM -926 -2643 8908 H813',12,62)])
        self.assertEqual(run_path((582,1053,-3599),(-575,-1081,8969),300),
                         [('CAM 582 1053 -3599',12,48),('AIM -575 -1081 8969 H300',12,62)])
    def test_skip(self):
        for kw in ({'player':1},{'hidden':1},{'pointer':0}):
            self.assertEqual(run_path((1,2,3),(4,5,6),7,**kw),[])
    def test_ppf(self):
        original=bytearray(314244); revised=original[:]
        revised[START-BASE:END-BASE]=program()
        records=list(data_records(revised))
        patch=ppf(records)
        self.assertEqual(patch[:6],b'PPF10\0')
        pos=56; contents=b''
        while pos<len(patch):
            offset,n=struct.unpack_from('<IB',patch,pos);pos+=5
            self.assertEqual(offset,records[0][0])
            contents+=patch[pos:pos+n];pos+=n
        self.assertEqual(contents,program())
    def test_edc_ecc(self):
        s=bytearray(2352);s[:12]=b'\0'+b'\xff'*10+b'\0';s[15]=2
        s[16:24]=b'\x00\x00\x08\x00'*2
        a=repair(s)
        self.assertEqual(repair(a),a)
        s[123]^=1; b=repair(s)
        self.assertNotEqual(a[2072:],b[2072:])
        self.assertEqual(repair(b),b)

if __name__=='__main__': unittest.main()
