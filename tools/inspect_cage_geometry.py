"""Read-only Mayhem USA cage geometry and PMC ID inventory (no asset export)."""
import argparse
import csv
import hashlib
import json
import struct
from pathlib import Path

from inspect_disc import Disc, big_entries

MODELS = ["cage.p3o", "ringhigh.p3o", "ring.p3o"] + [
    f"tbuckle{i}.p3o" for i in range(1, 5)]
INDEX = Path(__file__).resolve().parents[1] / "resources/disc-index/bigf_members.csv"


def model_geometry(data):
    # The investigated models have just one vertex group.
    if len(data) < 60 or data[:4] != b"\x63\x01\x01\x00":
        raise ValueError("unsupported model header or multiple vertex groups")
    n = struct.unpack_from("<H", data, 6)[0]
    start, end = struct.unpack_from("<II", data, 8)
    count, offset = struct.unpack_from("<II", data, 36)
    if not (n == count and n > 0 and offset == start and
            60 <= offset and offset % 4 == 0 and
            offset + 8 * count <= end <= len(data)):
        raise ValueError("invalid vertex group")
    points = [struct.unpack_from("<hhh", data, offset + 8*i) for i in range(n)]
    bounds = {axis: [min(p[i] for p in points), max(p[i] for p in points)]
              for i, axis in enumerate("xyz")}
    levels = {}
    for x, y, z in points:
        levels.setdefault(y, []).append((x, z))
    # Per-height horizontal extents reveal rails/feet and possible top closure.
    return {"vertices": n, "bounds": bounds,
            "y_levels": [{"y": y, "vertices": len(ps),
                          "x": [min(p[0] for p in ps), max(p[0] for p in ps)],
                          "z": [min(p[1] for p in ps), max(p[1] for p in ps)]}
                         for y, ps in sorted(levels.items())]}


def pmc_ids(data):
    if len(data) < 4:
        raise ValueError("truncated PMC")
    count, kind = struct.unpack_from("<HB", data)
    stride = 12 if kind == 0 else 4
    table_end = 4 + count * stride
    if table_end > len(data):
        raise ValueError("truncated PMC directory")
    ids = []
    for i in range(count):
        offset = struct.unpack_from("<I", data, 4 + stride*i)[0]
        if not table_end <= offset <= len(data)-4:
            raise ValueError("bad PMC record offset")
        rel = struct.unpack_from("<H", data, offset+2)[0]
        if not 4 <= rel or offset + rel + 2 > len(data):
            raise ValueError("bad PMC footer offset")
        aid = struct.unpack_from("<H", data, offset+rel)[0]
        if aid >= 570:
            raise ValueError("animation ID outside verified retail table")
        ids.append(aid)
    return {"kind": kind, "count": count, "ids": ids}


def ram_ids(data):
    if len(data) not in (2*1024*1024, 8*1024*1024):
        raise ValueError("expected a raw 2 or 8 MiB RAM dump")
    pointers = struct.unpack_from("<570I", data, 0xA6260)
    if any(p and not 0x80000000 <= p < 0x80200000 for p in pointers):
        raise ValueError("unexpected pointer in retail animation table")
    return [i for i, p in enumerate(pointers) if p]


def inspect(bin_path, index_path=INDEX, ram_paths=()):
    with index_path.open(newline="") as f:
        indexed = {row["path"]: row for row in csv.DictReader(f)}
    report = {"models": {}, "animations": {}, "ram": {}}
    with bin_path.open("rb") as f:
        disc = Disc(f, bin_path.stat().st_size)
        root = {name: (lba, size) for name, lba, size in disc.root()}
        for archive in ("MOTEX.BIG", "DATA.BIG"):
            payload = disc.read(*root[archive])
            members = {name: (offset, size) for name, offset, size in big_entries(payload)}
            selected = MODELS if archive == "MOTEX.BIG" else sorted(
                path.split("/")[1] for path in indexed
                if path.startswith("DATA.BIG/") and path.lower().endswith(".pmc"))
            for name in selected:
                offset, size = members[name]
                data = payload[offset:offset+size]
                row = indexed[archive+"/"+name]
                digest = hashlib.sha256(data).hexdigest()
                if digest != row["sha256"] or size != int(row["size"]):
                    raise ValueError(f"{name}: does not match USA retail index")
                if archive == "MOTEX.BIG":
                    report["models"][name] = model_geometry(data)
                else:
                    report["animations"][name] = pmc_ids(data)
    all_ids = {i for entry in report["animations"].values() for i in entry["ids"]}
    report["disc_animation_ids"] = sorted(all_ids)
    present = set()
    for ram in ram_paths:
        ids = ram_ids(ram.read_bytes())
        report["ram"][str(ram)] = ids
        present.update(ids)
    if ram_paths:
        report["disc_ids_not_resident_in_supplied_dumps"] = sorted(all_ids-present)
    cage = report["models"]["cage.p3o"]["bounds"]
    lo, hi = cage["y"]
    report["cage_placement"] = {
        "original_y0": [lo, hi],
        "floor_test_y_minus394": [lo-394, hi-394],
        "scale150_y_minus394": [lo-394, hi+(hi-lo)//2-394],
        "scale200_y_minus394": [lo-394, hi+(hi-lo)-394],
    }
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bin", type=Path, help="clean USA retail MODE2/2352 image")
    parser.add_argument("--ram", type=Path, action="append", default=[])
    args = parser.parse_args()
    print(json.dumps(inspect(args.bin, ram_paths=args.ram), indent=2))


if __name__ == "__main__":
    main()
