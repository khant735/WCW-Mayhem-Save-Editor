"""Experimental DBGMNU camera-note codec for USA retail Mayhem.

The game has a native WCWCAM envelope, but the DBGC body is our own format.
Do NOT assume unmodified Mayhem (or V8E) can load this data.
"""
import argparse
import json
import operator
import struct
from functools import reduce
from pathlib import Path

from inspect_mayhem_camera_note import BLOCK, FRAME, PREFIX, VERSION, crc16, inspect, check_payload
from decode_retail_camera_presets import COUNT, SIZE, decode_executable

MAGIC = b"DBGC"
FORMAT_VERSION = 1
PAYLOAD_SIZE = 2048
FIELDS = ("x", "y", "z", "yaw", "pitch", "projection")
FIELDS_COUNT = len(FIELDS)
CHANNEL_STRIDE = 24
MASK_OFFSET = 12
VALUES_OFFSET = MASK_OFFSET + COUNT  # 88, word aligned
USED_END = VALUES_OFFSET + COUNT * FIELDS_COUNT * 4  # 1912
NOTE_NAME = PREFIX + b"WCWCAM"


def pack(edits):
    """edits: {preset_id: {field_name: native signed 32-bit value}}.

    A set mask bit explicitly replaces the stock base/offset word, even
    if the replacement is zero. No mode, tracking or clamp bytes are altered.
    """
    data = bytearray(PAYLOAD_SIZE)
    struct.pack_into("<H4sBBH", data, 2, VERSION, MAGIC, FORMAT_VERSION, COUNT, 0)
    for preset, fields in edits.items():
        if type(preset) is not int or not 0 <= preset < COUNT:
            raise ValueError("preset ID out of range")
        for field, value in fields.items():
            if field not in FIELDS:
                raise ValueError(f"unknown or unsupported field: {field}")
            if type(value) is not int or not -(1 << 31) <= value < (1 << 31):
                raise ValueError("expected a signed native 32-bit value")
            idx = FIELDS.index(field)
            data[MASK_OFFSET + preset] |= 1 << idx
            struct.pack_into("<i", data, VALUES_OFFSET + 24*preset + 4*idx, value)
    struct.pack_into("<H", data, 0, crc16(data[2:]))
    return bytes(data)


def unpack(payload):
    if len(payload) != PAYLOAD_SIZE or not check_payload(payload)["valid"]:
        raise ValueError("invalid native envelope")
    if struct.unpack_from("<4sBBH", payload, 4) != (MAGIC, FORMAT_VERSION, COUNT, 0):
        raise ValueError("not a supported DBGC note")
    if any(payload[USED_END:]):
        raise ValueError("nonzero reserved space")
    edits = {}
    for preset in range(COUNT):
        mask = payload[MASK_OFFSET+preset]
        if mask & ~0x3F:
            raise ValueError("unsupported mask bits")
        fields = {}
        for idx, field in enumerate(FIELDS):
            value = struct.unpack_from("<i", payload, VALUES_OFFSET+24*preset+4*idx)[0]
            if mask & (1 << idx):
                fields[field] = value
            elif value:
                raise ValueError("nonzero inactive slot")
        if fields:
            edits[preset] = fields
    return edits


def apply(record, preset, edits):
    """Reference implementation of post-decode override; no state changes."""
    if len(record) != SIZE or type(preset) is not int or not 0 <= preset < COUNT:
        raise ValueError("invalid decoded record or preset")
    result = bytearray(record)
    for idx, field in enumerate(FIELDS):
        if field in edits.get(preset, {}):
            struct.pack_into("<i", result, CHANNEL_STRIDE*idx, edits[preset][field])
    return bytes(result)


def test_card_copy(card, payload):
    """Add a single experimental note to a copy; never overwrite a live note.

    Use the supplied card's existing three-frame Mayhem icon/header as a
    template. Title uses the standard full-width Shift-JIS encoding.
    Not the game's original serializer. No other block is changed.
    """
    edits = unpack(payload)
    reports = inspect(card)
    if any(not s["valid"] for n in reports["notes"] for s in n["sections"]):
        raise ValueError("existing Mayhem note checksum failed")
    if any(n["name"] == NOTE_NAME.decode() for n in reports["notes"]):
        raise ValueError("WCWCAM already exists; refusing overwrite")
    template = next((n for n in reports["notes"] if n["name"] == (PREFIX+b"WCWOPT").decode()), None)
    if template is None:
        raise ValueError("expected a three-icon Mayhem options note as template")
    # Never allocate a deleted or linked block; only canonical free records.
    free = next((i for i in range(1,16)
                 if card[i*FRAME:(i+1)*FRAME] == bytes([0xA0])+bytes(7)+b"\xff\xff"+bytes(117)+bytes([0xA0])), None)
    if free is None:
        raise ValueError("no canonical free directory slot")
    directory = bytearray(FRAME)
    directory[0] = 0x51
    struct.pack_into("<I", directory, 4, BLOCK)
    directory[8:10] = b"\xff\xff"
    directory[10:10+len(NOTE_NAME)] = NOTE_NAME
    directory[-1] = reduce(operator.xor, directory[:-1], 0)
    header = bytearray(card[template["block"]*BLOCK:template["block"]*BLOCK+512])
    title = "ＷＣＷ　Ｃａｍｅｒａ　Ｎｏｔｅ".encode("shift_jis")
    header[4:68] = title.ljust(64, b"\0")
    note = bytes(header) + payload
    result = bytearray(card)
    result[free*FRAME:(free+1)*FRAME] = directory
    result[free*BLOCK:(free+1)*BLOCK] = note.ljust(BLOCK, b"\0")
    # Independently validate the resulting note and all stock notes.
    after = inspect(result)
    cam = next(n for n in after["notes"] if n["name"] == NOTE_NAME.decode())
    assert cam["block"] == free and cam["sections"][0]["valid"]
    assert unpack(result[free*BLOCK+512:free*BLOCK+512+PAYLOAD_SIZE]) == edits
    return bytes(result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    encode = commands.add_parser("pack")
    encode.add_argument("json", type=Path, help="mapping of preset IDs to raw field values")
    encode.add_argument("payload", type=Path)
    decode = commands.add_parser("unpack")
    decode.add_argument("payload", type=Path)
    card = commands.add_parser("test-card-copy")
    card.add_argument("source", type=Path)
    card.add_argument("payload", type=Path)
    card.add_argument("destination", type=Path)
    check = commands.add_parser("verify-defaults")
    check.add_argument("exe", type=Path)
    check.add_argument("payload", type=Path)
    args = parser.parse_args()
    if args.command == "pack":
        edits = {int(key): fields for key, fields in json.loads(args.json.read_text()).items()}
        result = pack(edits)
        with args.payload.open("xb") as out:
            out.write(result)
    elif args.command == "unpack":
        print(json.dumps(unpack(args.payload.read_bytes()), indent=2))
    elif args.command == "test-card-copy":
        result = test_card_copy(args.source.read_bytes(), args.payload.read_bytes())
        with args.destination.open("xb") as out:
            out.write(result)
    else:
        edits = unpack(args.payload.read_bytes())
        records = decode_executable(args.exe.read_bytes())
        modified = 0
        for row in records:
            before = bytes.fromhex(row["decoded_hex"])
            after = apply(before, row["preset"], edits)
            modified += before != after
        print(f"{len(records)} retail presets checked; {modified} would change (offline only)")


if __name__ == "__main__":
    main()
