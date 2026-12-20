"""Read-only assessment of USA retail WCW Mayhem memory-card payloads.

Does not create or change any memory-card entry. A valid WCWCAM envelope
does not establish the format of its camera data or whether retail loads it.
"""
import argparse
import hashlib
import operator
import struct
from functools import reduce
from pathlib import Path

BLOCK = 8192
FRAME = 128
VERSION = 0x0138
CAMERA_SIZE = 2048
PREFIX = b"BASLUS-00963"
EXE_SHA256 = "967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a"
TABLE_OFFSET = 0x87EC0


def crc16(data, initial=0xFBEA):
    """Reflected CRC-16 (poly 0xA001, initial 0xFBEA, no final XOR)."""
    crc = initial
    for value in data:
        crc ^= value
        for _ in range(8):
            crc = (crc >> 1) ^ (0xA001 if crc & 1 else 0)
    return crc


def verify_executable(exe):
    if hashlib.sha256(exe).hexdigest() != EXE_SHA256:
        raise ValueError("Not the unmodified USA retail SLUS_009.63")
    lut = exe[TABLE_OFFSET:TABLE_OFFSET + 512]
    for i in range(256):
        expected = lut[i] | (lut[i + 256] << 8)
        if crc16(bytes([i]), 0) != expected:
            raise ValueError(f"Checksum table mismatch at index {i}")
    return 256


def check_payload(payload):
    if len(payload) < 4:
        raise ValueError("Truncated payload")
    stored, version = struct.unpack_from("<HH", payload)
    actual = crc16(payload[2:])
    return {"stored": stored, "actual": actual, "version": version,
            "valid": stored == actual and version == VERSION}


def inspect(card):
    if len(card) != 16 * BLOCK or card[:2] != b"MC":
        raise ValueError("Expected a raw 128 KiB PS1 memory-card image")
    result = {"free_blocks": 0, "notes": []}
    for i in range(1, 16):
        frame = card[i * FRAME:(i + 1) * FRAME]
        if reduce(operator.xor, frame[:127], 0) != frame[127]:
            raise ValueError(f"Directory checksum mismatch in frame {i}")
        if frame[0] == 0xA0:
            result["free_blocks"] += 1
        if frame[0] != 0x51:
            continue
        name = frame[10:30].split(b"\x00", 1)[0]
        if not name.startswith(PREFIX):
            continue
        if struct.unpack_from("<I", frame, 4)[0] != BLOCK:
            raise ValueError(f"{name!r}: multi-block/invalid note is unsupported")
        if frame[8:10] != b"\xff\xff":
            raise ValueError(f"{name!r}: unexpected linked block")
        block = card[i * BLOCK:(i + 1) * BLOCK]
        if block[:2] != b"SC" or block[2] not in (0x11, 0x12, 0x13):
            raise ValueError(f"{name!r}: invalid save header")
        icon_count = block[2] & 15
        offset = FRAME * (1 + icon_count)
        # The audited retail notes contain three icons; do not guess offsets
        # for unfamiliar variants.
        if icon_count != 3:
            raise ValueError(f"{name!r}: unexpected icon count")
        sections = []
        if name == PREFIX + b"WCWOPT":
            sections = [("options", 0, 128), ("created wrestlers", 128, 5504)]
        elif name.startswith(PREFIX + b"WCWGAM."):
            sections = [("career", 0, 384)]
        elif name == PREFIX + b"WCWCAM":
            sections = [("camera envelope", 0, CAMERA_SIZE)]
        entry = {"name": name.decode("ascii", errors="replace"), "block": i,
                 "icon_count": icon_count, "sections": []}
        for label, relative, length in sections:
            start = offset + relative
            if start + length > BLOCK:
                raise ValueError(f"{name!r}: payload exceeds block")
            entry["sections"].append({"label": label, "offset": start,
                                      "length": length, **check_payload(block[start:start + length])})
        result["notes"].append(entry)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("card", type=Path)
    parser.add_argument("--exe", type=Path, help="Verify CRC against original retail executable")
    args = parser.parse_args()
    if args.exe:
        print(f"Verified {verify_executable(args.exe.read_bytes())}/256 CRC table entries")
    results = inspect(args.card.read_bytes())
    print(f"Free blocks: {results['free_blocks']}")
    valid = True
    for note in results["notes"]:
        print(f"{note['name']} (block {note['block']}, {note['icon_count']} icons)")
        for section in note["sections"]:
            print(f"  {section['label']}: {section['length']} bytes; "
                  f"version {section['version']:04X}; "
                  f"CRC stored {section['stored']:04X}, calculated {section['actual']:04X} "
                  f"({'PASS' if section['valid'] else 'FAIL'})")
            valid &= section["valid"]
    return 0 if valid else 1


if __name__ == "__main__":
    raise SystemExit(main())
