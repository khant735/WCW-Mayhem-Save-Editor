#!/usr/bin/env python3
"""Compare two MayhemPmcAudit --fingerprints logs (read-only, no game data)."""
import argparse
import collections
import csv
import sys

COLUMNS = (
    "revision executable_anchors scale executable_scale bank row id label layout offset bytes "
    "duration rotation_keys root_keys mode crc32 raw_sha256 timing_sha256 rotation_sha256 "
    "root_sha256 decoded_sha256 channel_map"
).split()


def read_records(path):
    rows = []
    with open(path, encoding="utf-8-sig") as source:
        for line in source:
            if not line.startswith("PMC_RECORD_V1\t"):
                continue
            fields = line.rstrip("\r\n").split("\t")[1:]
            if len(fields) != len(COLUMNS):
                raise ValueError(f"{path}: malformed PMC_RECORD_V1 row")
            row = dict(zip(COLUMNS, fields))
            for key in ("raw_sha256", "decoded_sha256", "timing_sha256", "rotation_sha256", "root_sha256"):
                if len(row[key]) != 64 or any(c not in "0123456789abcdef" for c in row[key]):
                    raise ValueError(f"{path}: invalid {key}")
            rows.append(row)
    if not rows:
        raise ValueError(f"{path}: no fingerprint records")
    return rows


def shape(r):
    return tuple(r[k] for k in ("duration", "rotation_keys", "root_keys"))


def identity(a, b):
    raw = a["raw_sha256"] == b["raw_sha256"] and a["bytes"] == b["bytes"]
    decoded = a["decoded_sha256"] == b["decoded_sha256"]
    if raw:
        return "raw+decoded-hash" if decoded else "raw-hash-only"
    if decoded:
        return "decoded-hash"
    return "metadata-only"


def compare(left, right, bank=None, row=None, include_metadata=False):
    by_raw, by_decoded, by_shape = (collections.defaultdict(list) for _ in range(3))
    for i, r in enumerate(right):
        by_raw[(r["raw_sha256"], r["bytes"])].append(i)
        by_decoded[r["decoded_sha256"]].append(i)
        by_shape[shape(r)].append(i)
    for a in left:
        if bank is not None and (a["bank"].casefold() != bank.casefold() or a["row"] != str(row)):
            continue
        candidates = set(by_raw[(a["raw_sha256"], a["bytes"])]) | set(by_decoded[a["decoded_sha256"]])
        if include_metadata:
            candidates.update(by_shape[shape(a)])
        for index in sorted(candidates):
            b = right[index]
            yield (identity(a, b), a["revision"], a["bank"], a["row"], a["id"], a["label"], a["mode"],
                   b["revision"], b["bank"], b["row"], b["id"], b["label"], b["mode"],
                   a["duration"], b["duration"], a["rotation_keys"], b["rotation_keys"],
                   a["root_keys"], b["root_keys"],
                   a["timing_sha256"] == b["timing_sha256"],
                   a["rotation_sha256"] == b["rotation_sha256"],
                   a["root_sha256"] == b["root_sha256"],
                   a["mode"] == b["mode"], a["executable_anchors"], b["executable_anchors"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("left")
    parser.add_argument("right")
    parser.add_argument("--bank", help="Select the reference bank (case-insensitive)")
    parser.add_argument("--row", type=int, help="One-based reference row in --bank")
    parser.add_argument("--include-metadata", action="store_true", help="Include weak duration/key-count matches (can be large)")
    args = parser.parse_args()
    if (args.bank is None) != (args.row is None) or (args.row is not None and args.row < 1):
        parser.error("--bank and positive --row must be used together")
    try:
        left, right = read_records(args.left), read_records(args.right)
        if args.bank and not any(r["bank"].casefold() == args.bank.casefold() and r["row"] == str(args.row) for r in left):
            raise ValueError("reference bank/row not found")
        # This compares logged fingerprints, not direct bytes, not semantic move identity.
        writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
        writer.writerow("tier left_revision left_bank left_row left_id left_label left_mode right_revision right_bank right_row right_id right_label right_mode left_duration right_duration left_rotation_keys right_rotation_keys left_root_keys right_root_keys timing_hash_equal rotation_hash_equal root_hash_equal mode_equal left_executable_anchors right_executable_anchors".split())
        counts = collections.Counter()
        for match in compare(left, right, args.bank, args.row, args.include_metadata):
            writer.writerow(match)
            counts[match[0]] += 1
        print(f"{len(left)} reference records, {len(right)} candidate records; pairs: {dict(counts)}", file=sys.stderr)
    except (OSError, ValueError) as exc:
        parser.exit(2, f"Error: {exc}\n")


if __name__ == "__main__":
    main()
