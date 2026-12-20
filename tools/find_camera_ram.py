"""Find candidate camera preset records in a raw 2 MiB PS1 main-RAM dump.

Read-only, US Mayhem research. A match is not proof that it drives the camera.
Optional --camera-dat accepts the extracted text table, rejecting malformed rows
individually instead of silently choosing a field. With no file, use four
distinct numeric signatures transcribed from the user's known table.
"""
import argparse
import json
import struct
from pathlib import Path

from trace_camera_debug import camera_rows

BASE = 0x80000000
SIZE = 2 * 1024 * 1024
FIELDS = ("xPos", "yPos", "zPos", "xFacing", "yFacing", "zFacing",
          "TransisionFrames", "Distance")
PROBES = {
    "Joys": (300, 1230, -820, -9990, 700, 2860, 50, 3200),
    "Tur4": (-1648, 1664, 1231, 1648, 0, -1231, 50, 3200),
    "M008": (612, 1394, 2551, 448, 1300, 1969, 180, 650),
    "P009": (-1964, 1267, 1287, 129, 791, -77, 0, 470),
}


def scan(data, rows, base=BASE):
    results = []
    for name, values in rows.items():
        # Common signed 16- and 32-bit record representations. Do not infer
        # field order, padding, fixed-point scaling or structs from no match.
        for fmt in ("<8h", "<8i", "<6i2h", "<6h2i"):
            try:
                pattern = struct.pack(fmt, *values)
            except struct.error:
                continue
            offset = data.find(pattern)
            while offset != -1:
                label = name.encode("ascii")
                preceding = data[max(0, offset-32):offset]
                following = data[offset+len(pattern):offset+len(pattern)+32]
                near_name = label in preceding or label in following
                results.append({"preset": name, "address": f"0x{base+offset:08X}",
                                "offset": offset, "layout": fmt,
                                "near_ascii_name": near_name})
                offset = data.find(pattern, offset + 1)
        # Raw ASCII table residue is separate from packed-record matches.
        label = name.encode("ascii")
        offset = data.find(label)
        while offset != -1:
            if (offset == 0 or data[offset-1] in b"\0\r\n\t ") and (
                offset+len(label) == len(data) or data[offset+len(label)] in b"\0\r\n\t "):
                results.append({"preset": name, "address": f"0x{base+offset:08X}",
                                "offset": offset, "layout": "name-only",
                                "near_ascii_name": True})
            offset = data.find(label, offset+1)
    return sorted(results, key=lambda x: (x["offset"], x["preset"], x["layout"]))


def retail_view(data):
    # Both verified December 18 dumps use the resident USA view pointer and
    # the camera update's fixed-point state. The latter is written at
    # 0x8001B86C (a0=0x80099E9C) and converted at 0x80018E80.
    ptr = struct.unpack_from("<I",data,0x883c8)[0]
    if ptr != 0x80088360:
        return {"verified_layout": False, "pointer": hex(ptr)}
    p = ptr-BASE
    position = struct.unpack_from("<3h",data,p+0x24)
    target = struct.unpack_from("<3h",data,p+0x2c)
    state = 0x99e9c
    internal = [struct.unpack_from("<i",data,state+off)[0] for off in (0,0x18,0x30)]
    projection = struct.unpack_from("<i",data,0x99f80)[0]
    # Compare against the original conversion, not unverified field names.
    return {"verified_layout": tuple(x>>9 for x in internal)==position,
            "position": position, "look_at": target, "projection_h": projection,
            "internal_fixed_point_position": internal,
            "internal_orientation_words": [struct.unpack_from("<i",data,state+off)[0]
                                           for off in (0x48,0x60)],
            "internal_projection_word": struct.unpack_from("<i",data,state+0x78)[0],
            "projection_conversion_matches": (struct.unpack_from("<i",data,state+0x78)[0]>>16)+300==projection}


def normalize_ram(data):
    if len(data)==SIZE:
        return data
    if len(data)==4*SIZE and not any(data[SIZE:]):
        return data[:SIZE]
    raise ValueError("expected raw 2 MiB RAM or 8 MiB with a zero-only 6 MiB tail")


def self_test():
    ram = bytearray(SIZE)
    ram[0x1000:0x1004] = b"Joys"
    struct.pack_into("<8h", ram, 0x1008, *PROBES["Joys"])
    struct.pack_into("<8i", ram, 0x1040, *PROBES["Tur4"])
    hits = scan(ram, PROBES)
    assert any(h["address"] == "0x80001008" and h["layout"] == "<8h"
               and h["near_ascii_name"] for h in hits)
    assert any(h["address"] == "0x80001040" and h["layout"] == "<8i" for h in hits)
    assert not scan(bytes(SIZE), PROBES)
    assert normalize_ram(bytes(4*SIZE)) == bytes(SIZE)
    try:
        normalize_ram(bytes(4*SIZE-1)+b"X")
    except ValueError:
        pass
    else:
        raise AssertionError("accepted nonzero padding")
    print("RAM signature tests passed (packed 16-bit, 32-bit, empty dump).")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--ram", type=Path)
    p.add_argument("--camera-dat", type=Path)
    p.add_argument("--out", type=Path)
    p.add_argument("--self-test", action="store_true")
    a = p.parse_args()
    if a.self_test:
        self_test()
        return
    if not a.ram or not a.out:
        p.error("provide --ram and --out, or --self-test")
    ram = a.ram.read_bytes()
    try:
        ram = normalize_ram(ram)
    except ValueError as e:
        p.error(str(e))
    rows, malformed = PROBES, []
    if a.camera_dat:
        parsed = camera_rows(a.camera_dat.read_bytes())
        rows = {r["name"]: tuple(r[f] for f in FIELDS) for r in parsed["rows"]}
        malformed = parsed["malformed"]
        if not rows:
            p.error("no valid camera records")
    result = {"retail_view": retail_view(ram), "matches": scan(ram, rows), "malformed_rows": malformed,
              "note": "Candidates only: use debugger read/write breakpoints to prove live use."}
    with a.out.open("x", encoding="utf-8") as f:
        json.dump(result, f, indent=2)
        f.write("\n")
    print(f"{len(result['matches'])} candidates; no RAM or game files modified.")


if __name__ == "__main__":
    main()
