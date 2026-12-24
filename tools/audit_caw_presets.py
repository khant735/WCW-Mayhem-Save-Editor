#!/usr/bin/env python3
"""Resolve the retail preset's ordered texture inputs against original archives.

This is a source audit, not a texture compositor or assembled-model exporter.
The prototype comparisons use retail keys and never claim native prototype
selector equivalence. Only names, dimensions and coverage are emitted.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from collections import defaultdict

from mayhem_caw_tables import (SLUS_SHA, FLUFF_SHA, FLUFF_BASE, GROUPS, ARCHIVES,
                              Image, exe_image, inspect_groups, inspect_menus)
from trace_caw_local import Trace
from audit_caw_archives import members, records, key, decoded


def archive_index(path):
    out = defaultdict(list)
    for package, _, data in members(path.read_bytes()):
        if data[:4] != b"SHPP":
            continue
        for name, _, record, w, h, _ in records(data):
            out[(package.lower(), key(name))].append((record, w, h))
    return out


def find_source(index, base, package, name, layer):
    # Native compositor 0x80056BE4–0x80056C54: layer zero checks
    # the loaded base package first; fallback uses the group directory.
    for p in ([base, package] if layer == 0 else [package]):
        entries = index.get((p, key(name)), [])
        if len(entries) > 1:
            return {"package": p, "status": "ambiguous"}, None
        if entries:
            record, w, h = entries[0]
            return {"package": p, "status": "present", "size": [w, h]}, record
    return {"status": "missing"}, None


def native_links(path):
    entries = list(members(path.read_bytes()))
    data = next(b for n, _, b in entries if n.lower() == "linkinfo.pln")
    if len(data) < 2304 or struct.unpack_from("<I", data)[0] != 2304:
        raise ValueError("unsupported LINKINFO layout")
    def name(off):
        if not 2304 <= off < len(data):
            raise ValueError("invalid LINKINFO string offset")
        return data[off:data.index(0, off)].decode("ascii")
    out = []
    for i in [1, 2, 3, 4, *range(24, 45)]:
        model, flags, texture = struct.unpack_from("<III", data, i*12)
        out.append({"slot": i, "model": name(model), "texture": name(texture),
                    "flags": flags})
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    for arg in ("exe", "fluff", "retail", "prototype_psx", "prototype_caw", "filesys"):
        ap.add_argument(arg, type=Path)
    args = ap.parse_args()
    exe, fluff = args.exe.read_bytes(), args.fluff.read_bytes()
    if hashlib.sha256(exe).hexdigest() != SLUS_SHA or hashlib.sha256(fluff).hexdigest() != FLUFF_SHA:
        raise ValueError("unsupported executable revision")
    m, f = exe_image(exe), Image(fluff, FLUFF_BASE)
    groups, menu = inspect_groups(m), inspect_menus(f)
    retail, proto, proto_caw = (archive_index(p) for p in
                               (args.retail, args.prototype_psx, args.prototype_caw))
    presets = []
    # REF first; NONE is inherited, so cannot be a fixed template.
    for i in [12, *range(1, 12)]:
        t = Trace(m, f)
        t.call(0x8003C6B0, 3, i)
        base = "skin%d.psh" % (t.r(0x8009ea49, 1)+1)
        rows = []
        for (g, layer), value in t.layers(groups).items():
            if not value:
                continue
            name = t.resolve(g, layer)
            if not name:
                continue
            row = {"group": GROUPS[g], "layer": layer, "selector": value, "key": name}
            if not name[0].isalpha():
                row["kind"] = "non-texture selector"
            else:
                row["kind"] = "texture"
                rr, rb = find_source(retail, base, ARCHIVES[g], name, layer)
                row["retail"] = rr
                for revision, index in (("prototype_psx", proto), ("prototype_caw", proto_caw)):
                    pp, pb = find_source(index, base, ARCHIVES[g], name, layer)
                    if rb is not None and pb is not None:
                        pp["decoded_equal_to_retail"] = decoded(rb) == decoded(pb)
                    row[revision] = pp
            rows.append(row)
        presets.append({"id": i, "name": menu[3]["labels"][i]["name"], "retail_base": base,
                        "layers": rows})
    print(json.dumps({"presets": presets, "link_slots": native_links(args.filesys)}, indent=2))


if __name__ == "__main__":
    main()
