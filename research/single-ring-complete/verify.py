"""Verify consolidated GameShark files using privately supplied original retail files.
Usage: python verify.py /path/to/original/retail/files
No game binary is modified on disk; all patches run on in-memory copies.
"""
import csv, hashlib, struct, sys
from pathlib import Path

here = Path(__file__).resolve().parent
original = Path(sys.argv[1])
expected = {
    "SLUS_009.63": "967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a",
    "GAME.OVR": "9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7",
    "FLUFF.OVR": "d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426",
}
retail = {name: (original / name).read_bytes() for name in expected}
for name, data in retail.items():
    assert hashlib.sha256(data).hexdigest() == expected[name], name
assert struct.unpack_from("<I", retail["SLUS_009.63"], 0x18)[0] == 0x80010000
assert retail["GAME.OVR"][:2] == b"\x06\x00"
assert retail["FLUFF.OVR"][:2] == b"\x05\x00"

def parse(name):
    result = {}
    guarded = False
    for line in (here / name).read_text().splitlines():
        a, v = line.split()
        if a == "D00B08E0":
            assert v == "0006" and not guarded
            guarded = True
            continue
        address, value = int(a, 16), int(v, 16)
        assert address >> 24 == 0x80 and not address & 1
        assert 0 <= value <= 0xffff and address not in result
        assert guarded == (address >= 0x800B08E0)
        result[address] = (value, guarded)
        guarded = False
    assert not guarded
    return result

def location(address, guard):
    return ("GAME.OVR", address - 0x800B08E0) if guard else ("SLUS_009.63", address - 0x80010000 + 0x800)

def check_stock(rows):
    for a, (v, guarded) in rows.items():
        name, offset = location(a, guarded)
        assert 0 <= offset <= len(retail[name])-2
        assert struct.unpack_from("<H", retail[name], offset)[0] == v, hex(a)

def apply(rows, memory, overlay="GAME.OVR"):
    for a, (v, guarded) in rows.items():
        if guarded and memory[overlay][:2] != b"\x06\x00":
            continue
        name, offset = location(a, guarded)
        if guarded:
            name = overlay
        struct.pack_into("<H", memory[name], offset, v)

stock = parse("GS_Restore_Complete_Single_Ring.txt")
extra = parse("GS_Restore_All_V1_V7_Including_Optional.txt")
assert len(stock) == 686 and len(extra) == 832 and sum(g for _,g in stock.values()) == 372
assert all(extra[a] == v for a,v in stock.items())
check_stock(stock)
check_stock(extra)
with (here / "Address_Audit.csv").open(newline="") as f:
    audit = {int(r["Address"], 16): r for r in csv.DictReader(f)}
assert set(audit) == set(stock)
assert all(int(audit[a]["Original"], 16) == v for a,(v,_) in stock.items())
for scale in (125, 150, 200):
    code = parse(f"GS_{scale}_Complete_Single_Ring.txt")
    assert set(code) == set(stock)
    for a,(v,g) in code.items():
        assert g == stock[a][1] and v == int(audit[a][f"{scale}%"],16)
    ram = {k: bytearray(v) for k,v in retail.items()}
    apply(code, ram)
    apply(stock, ram)
    assert all(ram[k] == v for k,v in retail.items())
    apply(code, ram, "FLUFF.OVR")
    assert ram["FLUFF.OVR"] == retail["FLUFF.OVR"]
    print(f"PASS {scale}%: 686 unique writes, 372 guarded, byte-exact default restore, FLUFF untouched")
# An in-memory synthetic dirty value at every optional/default address verifies
# the comprehensive restoration independently of the optional patch order.
ram = {k: bytearray(v) for k,v in retail.items()}
for a, (v,g) in extra.items():
    name,off = location(a,g)
    struct.pack_into("<H",ram[name],off,v ^ 0xffff)
apply(extra,ram)
assert all(ram[k] == v for k,v in retail.items())
print("PASS all-known optional restoration: 832 unique writes, byte-exact synthetic round trip")
