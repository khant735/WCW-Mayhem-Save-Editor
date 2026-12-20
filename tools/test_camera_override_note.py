"""Offline envelope, card-copy and R3000 instruction tests."""
import struct
import unittest
from pathlib import Path

import camera_override_note as n
from camera_override_apply_mips import program, wrapper

CODE, RECORD, PAYLOAD, RETURN = 0x80001000, 0x80100000, 0x80110000, 0x80002000


def execute(preset, record, payload, enabled=True, executable=None, resident=False, payload_address=PAYLOAD):
    """Strict little-endian MIPS-I subset, including load and branch delays."""
    memory = {}
    for base, buf in ((CODE, program()), (RECORD, record), (payload_address, payload)):
        memory.update({base+i: v for i,v in enumerate(buf)})
    code = program()
    pointer_slot = 0x80118000  # synthetic test address, not a proposed live allocation
    stack = 0x801FF000
    if executable is not None:
        code = wrapper(CODE, pointer_slot)
        for i,v in enumerate(code): memory[CODE+i]=v
        # Load authentic native unpacker and compressed table for an integrated test.
        for start,end in ((0x80016B00,0x80016B8C),(0x800885C0,0x80089274)):
            off=start-0x8000F800
            for i,v in enumerate(executable[off:off+end-start]): memory[start+i]=v
        for i,v in enumerate(struct.pack("<I", payload_address if enabled else 0)): memory[pointer_slot+i]=v
        for i in range(-32,0): memory[stack+i]=0xA5
    if resident:
        from build_camera_resident_decoder_ppf import START, ENTRY, END, POINTER, program as resident_program
        assert executable is not None
        memory.update({START+i:v for i,v in enumerate(resident_program())})
        memory.update({POINTER+i:v for i,v in enumerate(struct.pack("<I",payload_address if enabled else 0))})
    regs = [0] * 32
    regs[29] = stack
    regs[4], regs[5], regs[6], regs[31] = preset & 0xffffffff, RECORD, payload_address if enabled else 0, RETURN
    pending = None
    stores = []

    def read(addr, size):
        assert size == 1 or addr % size == 0
        return int.from_bytes(bytes(memory[addr+i] for i in range(size)), "little")

    def write(reg, value):
        if reg:
            regs[reg] = value & 0xffffffff

    def step(pc):
        nonlocal pending
        w = read(pc,4)
        op, rs, rt, rd, sh, fn = w>>26, (w>>21)&31, (w>>16)&31, (w>>11)&31, (w>>6)&31, w&63
        imm = w & 0xffff
        simm = imm if imm < 0x8000 else imm - 0x10000
        x, y = regs[rs], regs[rt]
        old, pending = pending, None
        if old:
            write(*old)
        addr = (x + simm) & 0xffffffff
        if op == 0:
            if fn == 0: write(rd, y << sh)
            elif fn == 2: write(rd, y >> sh)
            elif fn == 33: write(rd, x+y)
            elif fn == 42: write(rd, int((x if x<0x80000000 else x-2**32)<(y if y<0x80000000 else y-2**32)))
            elif fn == 43: write(rd, int(x<y))
            elif fn == 8: return x
            else: raise AssertionError(hex(w))
        elif op == 9: write(rt, addr)
        elif op == 11: write(rt, int(x < (simm & 0xffffffff)))
        elif op == 12: write(rt, x & imm)
        elif op == 15: write(rt, imm<<16)
        elif op == 6: return pc+4+4*simm if x==0 or x&0x80000000 else pc+8
        elif op in (2,3):
            if op==3: write(31,pc+8)
            return (pc&0xF0000000)|((w&0x03ffffff)<<2)
        elif op in (4,5):
            return pc + 4 + 4*simm if (x == y) == (op == 4) else pc+8
        elif op in (35,36,37):
            pending = (rt, read(addr, {35:4,36:1,37:2}[op]))
        elif op in (40,43):
            size = 1 if op==40 else 4
            if executable is not None and stack-32<=addr<=stack-size:
                assert op==43
            elif executable is not None and 0x80016B00<=pc<0x80016B8C and op==40:
                assert RECORD<=addr<RECORD+len(record)
            else:
                assert op==43 and RECORD <= addr <= RECORD+len(record)-4
                assert (addr-RECORD)%24 == 0
                stores.append(addr-RECORD)
            for j,b in enumerate((y&((1<<(8*size))-1)).to_bytes(size, "little")): memory[addr+j] = b
        else: raise AssertionError(hex(w))
        return None

    pc = ENTRY if resident else CODE
    for _ in range(2500 if executable is not None else 160):
        if pc == RETURN:
            assert regs[29]==stack
            if executable is not None:
                # Stock unpacker returns pointer immediately after the stream.
                entry=struct.unpack_from("<H", executable, 0x800891DC-0x8000F800+2*preset)[0]
                packed=executable[0x800885C0-0x8000F800:0x800891DC-0x8000F800]
                from decode_retail_camera_presets import decode_record
                _,end=decode_record(packed,entry)
                assert regs[2]==0x800885C0+end
            return bytes(memory[RECORD+i] for i in range(len(record))), stores
        assert (START <= pc < POINTER if resident else CODE <= pc < CODE+len(code) or executable is not None and 0x80016B00<=pc<0x80016B8C)
        target = step(pc)
        if target is None:
            pc += 4
        else:
            assert step(pc+4) is None
            pc = target
    raise AssertionError("routine failed to return")


def reseal(payload):
    buf = bytearray(payload)
    struct.pack_into("<H", buf, 0, n.crc16(buf[2:]))
    return bytes(buf)


class Tests(unittest.TestCase):
    def test_empty_and_full(self):
        self.assertEqual(n.unpack(n.pack({})), {})
        edits = {p:{f: (p*6+i-228)*65536 for i,f in enumerate(n.FIELDS)}
                 for p in range(n.COUNT)}
        self.assertEqual(n.unpack(n.pack(edits)), edits)
        self.assertEqual(n.PAYLOAD_SIZE-n.USED_END, 136)

    def test_zero_override(self):
        record = bytes([0x55])*n.SIZE
        edits = n.unpack(n.pack({0:{"x":0}}))
        self.assertEqual(n.apply(record,0,edits), bytes(4)+record[4:])
        self.assertEqual(n.apply(record,1,edits), record)

    def test_reject_invalid(self):
        for bad in ({-1:{"x":1}}, {76:{"x":1}}, {0:{"transition":1}},
                    {1:{"x":2**31}}, {1:{"x":-2**31-1}}, {0:{"yaw":False}}):
            with self.subTest(bad=bad), self.assertRaises(ValueError): n.pack(bad)
        payload = n.pack({0:{"x":123}})
        for offset in (4,8,9,10,12,92,2047):
            b = bytearray(payload)
            b[offset] ^= 0x80
            with self.subTest(offset=offset), self.assertRaises(ValueError): n.unpack(reseal(b))
        for b in (payload[:-1], payload+b"\0", payload[:-1]+b"\1"):
            with self.assertRaises(ValueError): n.unpack(b)

    def test_all_masks_all_presets_instruction_level(self):
        # 76 x 64 combinations, all six channels, including zero, sign bit,
        # and extreme raw bit patterns (not assertions of gameplay validity).
        record = bytes((i*17+31)&255 for i in range(n.SIZE))
        for mask in range(64):
            edits = {p:{field:(0,-2147483648,2147483647,-1,65536,-65536)[j]
                        for j, field in enumerate(n.FIELDS) if mask & (1<<j)}
                     for p in range(n.COUNT)}
            payload = n.pack(edits)
            parsed = n.unpack(payload)
            for p in range(n.COUNT):
                got, stores = execute(p,record,payload)
                self.assertEqual(got,n.apply(record,p,parsed))
                self.assertEqual(stores,[24*j for j in range(6) if mask&(1<<j)])

    def test_disabled_and_out_of_bounds(self):
        record = bytes(range(n.SIZE))
        payload = n.pack({0:{"x":0},75:{"projection":0}})
        for p in (-1,76,255,0x10000,0xffffffff):
            self.assertEqual(execute(p,record,payload),(record,[]))
        for p in (0,75):
            self.assertEqual(execute(p,record,payload,False),(record,[]))

    def test_real_retail_records(self):
        path=Path("upload/01-SLUS_009.63")
        if not path.exists(): self.skipTest("retail executable unavailable")
        rows=n.decode_executable(path.read_bytes())
        self.assertEqual(len(rows),76)
        edits={p:{"x":-123456,"projection":3276800} for p in range(n.COUNT)}
        payload=n.pack(edits)
        for row in rows:
            p=row["preset"]
            before=bytes.fromhex(row["decoded_hex"])
            got, stores=execute(p,before,payload)
            self.assertEqual(got,n.apply(before,p,edits))
            self.assertEqual(stores,[0,120])
            self.assertEqual(got[4:120],before[4:120])
            self.assertEqual(got[124:],before[124:])
            self.assertEqual(execute(p,before,n.pack({})),(before,[]))

    def test_native_decoder_wrapper(self):
        path=Path("upload/01-SLUS_009.63")
        if not path.exists(): self.skipTest("retail executable unavailable")
        exe=path.read_bytes()
        rows=n.decode_executable(exe)
        edits={i:{"x":-123456,"yaw":0,"projection":6553600} for i in range(n.COUNT)}
        data=n.pack(edits)
        for row in rows:
            preset=row["preset"]
            stock=bytes.fromhex(row["decoded_hex"])
            clean, sites=execute(preset,bytes(n.SIZE),data,False,exe)
            self.assertEqual((clean,sites),(stock,[]))
            got,sites=execute(preset,bytes(n.SIZE),data,True,exe)
            self.assertEqual(got,n.apply(stock,preset,edits))
            self.assertEqual(sites,[0,72,120])

    def test_real_card_preservation(self):
        path=next(Path("chat_files").glob("*/Mayhem.mcd"),None)
        if path is None: self.skipTest("user card unavailable")
        original=path.read_bytes()
        edits={2:{"x":65536,"projection":655360},75:{"yaw":0}}
        payload=n.pack(edits)
        result=n.test_card_copy(original,payload)
        old,new=n.inspect(original),n.inspect(result)
        cam=next(k for k in new["notes"] if k["name"]==n.NOTE_NAME.decode())
        slot=cam["block"]
        self.assertEqual(old["free_blocks"]-1,new["free_blocks"])
        self.assertEqual([k for k in new["notes"] if k!=cam],old["notes"])
        self.assertEqual(n.unpack(result[slot*n.BLOCK+512:slot*n.BLOCK+2560]),edits)
        for j,(a,b) in enumerate(zip(original,result)):
            if a!=b:
                self.assertTrue(slot*n.FRAME<=j<(slot+1)*n.FRAME or slot*n.BLOCK<=j<(slot+1)*n.BLOCK)
        self.assertEqual(path.read_bytes(),original)
        with self.assertRaises(ValueError): n.test_card_copy(result,payload)

if __name__ == "__main__":
    unittest.main(verbosity=2)
