"""Read-only decoder for the 76 USA retail camera records in SLUS_009.63."""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from prepare_recomp import EXPECTED

BASE = 0x80010000
HEADER = 0x800
PACKED = 0x800885C0
OFFSETS = 0x800891DC
COUNT = 76
SIZE = 156


def decode_record(packed, start):
    """Mirror 80016B00: high bit = literal, otherwise zero run."""
    out = bytearray()
    pos = start
    while len(out) < SIZE:
        if pos >= len(packed):
            raise ValueError("truncated run header")
        control = packed[pos]
        pos += 1
        length = control & 127
        if not length or len(out) + length > SIZE:
            raise ValueError("invalid run length")
        if control & 128:
            if pos + length > len(packed):
                raise ValueError("truncated literal")
            out.extend(packed[pos:pos + length])
            pos += length
        else:
            out.extend(bytes(length))
    return bytes(out), pos


def decode_executable(data):
    if hashlib.sha256(data).hexdigest() != EXPECTED["SLUS_009.63"]:
        raise ValueError("not the verified USA retail executable")
    def off(address):
        return address - BASE + HEADER
    packed = data[off(PACKED):off(OFFSETS)]
    offsets = struct.unpack_from("<" + "H" * COUNT, data, off(OFFSETS))
    rows = []
    for index, start in enumerate(offsets):
        decoded, end = decode_record(packed, start)
        if index + 1 < COUNT and end != offsets[index + 1]:
            raise ValueError(f"record {index} does not end at next offset")
        rows.append({"preset": index, "packed_offset": start,
                     "packed_size": end-start, "decoded_hex": decoded.hex()})
    return rows


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("executable", type=Path)
    args = p.parse_args()
    print(json.dumps(decode_executable(args.executable.read_bytes()), indent=2))
