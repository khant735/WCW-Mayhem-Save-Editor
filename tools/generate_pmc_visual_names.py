#!/usr/bin/env python3
"""Generate the reviewed descriptive-name C++ table from an audited group TSV.
No game data is read; this only copies manually recorded evidence and digests.
"""
import argparse
import csv
import json
import re
from pathlib import Path

def generate(source: Path, target: Path):
    rows = list(csv.DictReader(source.open(encoding="utf-8"), delimiter="\t"))
    seen_groups, seen_keys = set(), set()
    lines = ["// Manually inspected decoded-group identifiers. Generated from " + str(source) + "."]
    digest = re.compile(r"[0-9a-f]{64}\Z")
    for row in rows:
        group = int(row["group"])
        if group <= 0 or group in seen_groups:
            raise ValueError(f"duplicate/invalid group {group}")
        seen_groups.add(group)
        mode, pair_mode = int(row["mode"]), int(row["paired_mode"] or "0")
        a, b = row["decoded_sha256"], row["paired_sha256"]
        if not digest.fullmatch(a) or b and not digest.fullmatch(b) or not b and pair_mode:
            raise ValueError(f"invalid hash/mode in group {group}")
        key = (a, mode, b, pair_mode)
        if key in seen_keys:
            raise ValueError(f"duplicate identity in group {group}")
        seen_keys.add(key)
        if row["confidence"] == "unreviewed":
            continue
        if row["confidence"] not in ("high", "medium", "low") or not row["descriptive_name"] or not row["evidence"]:
            raise ValueError(f"invalid review in group {group}")
        values = [str(group), str(mode), str(pair_mode)]
        values.extend(json.dumps(v, ensure_ascii=True) for v in (a,b,row["confidence"],row["descriptive_name"],row["evidence"]))
        lines.append("{" + ", ".join(values) + "},")
    target.write_text("\n".join(lines)+"\n", encoding="utf-8")
    return len(lines)-1

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("target", type=Path)
    args = parser.parse_args()
    print(f"Generated {generate(args.source,args.target)} reviewed visual identity entries")
