"""Withdrawn USA retail research probes: in-game testing changed the Options username only.
These are not validated CAW edits or original hidden character unlocks.
"""
import argparse
import hashlib
import struct
from pathlib import Path

SOURCE_SHA = "63c042d84a78db29350a0ad2b0c5f1f40be52ee34658fcb59bf5110dc67134a9"
SETTINGS = (0x2200, 0x80)
CAWS = (0x2280, 0x1580)
RECORD = 0x2284
TEMPLATE = RECORD + 0x3C
PROBES = (
    ("01-Meng-template-only.mcd", "MENG", 0x16),
    ("02-Tokyo-Magnum-template-only.mcd", "TOKYO MAGNUM", 0x1C),
    ("03-Sting-template-control.mcd", "STING", 0x27),
    ("04-Rename-only-control.mcd", "NAME TEST", None),
)

def crc16(data):
    c = 0xFBEA
    for b in data:
        c ^= b
        for _ in range(8):
            c = (c >> 1) ^ (0xA001 if c & 1 else 0)
    return c

def check_section(card, section):
    offset, size = section
    return (struct.unpack_from("<H", card, offset)[0] == crc16(card[offset+2:offset+size])
            and card[offset+2:offset+4] == b"\x38\x01")

def build(card, name, template):
    if len(card) != 131072 or hashlib.sha256(card).hexdigest() != SOURCE_SHA:
        raise ValueError("Only the exact supplied USA TESTCAW card is supported")
    if not all(check_section(card, s) for s in (SETTINGS, CAWS)):
        raise ValueError("Checksum or format mismatch")
    if card[RECORD:RECORD+8] != b"TESTCAW\0":
        raise ValueError("Target record does not match")
    encoded = name.encode("ascii")
    if len(encoded) > 15 or template not in (None, 0x16, 0x1C, 0x27):
        raise ValueError("Unsupported probe")
    out = bytearray(card)
    # First name is followed by zeros in this specific fixture. Keep all later bytes.
    out[RECORD:RECORD+16] = encoded.ljust(16, b"\0")
    if template is not None:
        struct.pack_into("<H", out, TEMPLATE, template)
    offset, size = CAWS
    struct.pack_into("<H", out, offset, crc16(out[offset+2:offset+size]))
    allowed = set(range(RECORD, RECORD+16)) | {offset, offset+1}
    if template is not None:
        allowed |= {TEMPLATE, TEMPLATE+1}
    assert len(out) == len(card)
    assert all(a == b or i in allowed for i,(a,b) in enumerate(zip(card,out)))
    assert all(check_section(out, s) for s in (SETTINGS, CAWS))
    return bytes(out)

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("source", type=Path)
    ap.add_argument("output", type=Path)
    ap.add_argument("--experimental-unverified", action="store_true",
                    help="Reproduce failed historical probes for research only")
    args = ap.parse_args()
    if not args.experimental_unverified:
        ap.error("Probes failed in-game CAW validation; use --experimental-unverified only for research")
    source = args.source.read_bytes()
    args.output.mkdir(parents=True, exist_ok=True)
    for filename, name, template in PROBES:
        out = build(source,name,template)
        with (args.output / filename).open("xb") as f:
            f.write(out)
        print(filename, hashlib.sha256(out).hexdigest(),
              "changed", sum(a!=b for a,b in zip(source,out)))
    assert args.source.read_bytes() == source

if __name__ == "__main__":
    main()
