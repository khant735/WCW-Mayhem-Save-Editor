"""Read-only starting points for Mayhem USA's camera/debug/SELECT investigation.

Run from a checkout:
    python tools/trace_camera_debug.py --bin "WCW Mayhem (USA).bin" --out camera_trace.json
or:
    python tools/trace_camera_debug.py --extracted /private/executables --out camera_trace.json

The extracted directory must contain the three original executables and camera.dat
(optional for extracted-mode). Never applies a patch. Candidate references are
static scans, not a disassembly or proof of execution; verify in a debugger.
"""
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path

from inspect_disc import Disc, big_entries
from prepare_recomp import EXPECTED, BASE

CAMERA_SHA = "0e507234b033f6f5fcd4294a5ec95ffc2b0a3717e9e7b00fdef1ea3c016be191"
DEBUG_FLAGS = 0x8009CFB4
MASKS = {0x1000: "PRNTMMNTM", 0x2000: "PRNTSTMN"}
NEEDLES = (b"LOADING CAMERA.DAT FROM", b"WCWCAM", b"WCW Camera Note", b"camera.dat", b"PRNTMMNTM", b"PRNTSTMN", b"momentum print",
           b"stamina print", b"#name", b"xFacing", b"TransisionFrames",
           b"Joys", b"Tur1", b"Tur2", b"Tur3", b"Tur4", b"stag",
           b"vict", b"PadInit", b"PadRead", b"PadGetState", b"PadStartCom")


def u32(b, p):
    return struct.unpack_from("<I", b, p)[0]


def signed16(n):
    return n if n < 0x8000 else n - 0x10000


def h(n):
    return f"0x{n:08X}"


def verify(name, data, expected):
    actual = hashlib.sha256(data).hexdigest()
    if actual != expected:
        raise ValueError(f"{name}: different revision ({actual}); no fixed-address analysis")
    return actual


def read_inputs(args):
    if args.extracted:
        executables = {name: (args.extracted / name).read_bytes() for name in EXPECTED}
        p = args.extracted / "camera.dat"
        camera = p.read_bytes() if p.is_file() else None
    else:
        with args.bin.open("rb") as stream:
            disc = Disc(stream, args.bin.stat().st_size)
            entries = {name: (lba, size) for name, lba, size in disc.root()}
            executables = {name: disc.read(*entries[name]) for name in EXPECTED}
            archive = disc.read(*entries["DATA.BIG"])
            matches = [(offset, size) for name, offset, size in big_entries(archive)
                       if name.lower() == "camera.dat"]
            if len(matches) != 1:
                raise ValueError("camera.dat was not uniquely identified")
            offset, size = matches[0]
            camera = archive[offset:offset + size]
    hashes = {name: verify(name, data, EXPECTED[name]) for name, data in executables.items()}
    if camera is not None:
        if len(camera) != 1122:
            raise ValueError("camera.dat size differs from indexed USA retail")
        hashes["camera.dat"] = verify("camera.dat", camera, CAMERA_SHA)
    return executables, camera, hashes


def camera_rows(data):
    if data is None:
        return {"available": False}
    text = data.rstrip(b"\0").decode("ascii")
    fields = ("xPos", "yPos", "zPos", "xFacing", "yFacing", "zFacing",
              "TransisionFrames", "Distance")
    rows, malformed = [], []
    for no, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split()
        if len(parts) != 9 or any(not re.fullmatch(r"[+-]?\d+", x) for x in parts[1:]):
            malformed.append({"line": no, "text": line, "reason": "expected name + eight integers"})
            continue
        rows.append({"name": parts[0], **dict(zip(fields, map(int, parts[1:])))})
    return {"available": True, "rows": rows, "malformed": malformed}


def image(name, data):
    if name.endswith(".OVR"):
        return BASE, data, 0
    if data[:8] != b"PS-X EXE":
        raise ValueError("invalid PS-X EXE header")
    addr, size = struct.unpack_from("<II", data, 0x18)
    if size > len(data) - 2048 or addr & 3:
        raise ValueError("invalid PS-X EXE load range")
    return addr, data[2048:2048+size], 2048


def string_hits(base, data):
    hits = {}
    folded = data.lower()
    for needle in NEEDLES:
        key = needle.decode("ascii")
        # Short preset names are only meaningful if bounded by NUL or whitespace.
        for m in re.finditer(re.escape(needle.lower()), folded):
            p = m.start()
            if len(needle) <= 4 and ((p and folded[p-1] not in b"\0 \t\r\n") or
                (m.end() < len(data) and folded[m.end()] not in b"\0 \t\r\n")):
                continue
            hits.setdefault(base+p, []).append(key)
    return hits


def reg_written(word):
    op, rt, rd, fn = word >> 26, (word >> 16) & 31, (word >> 11) & 31, word & 63
    if op == 0:
        return rd if fn in (0, 2, 3, 4, 6, 7, 9, 16, 18, 32, 33, 34, 35, 36, 37, 38, 39, 42, 43) else None
    if op == 3:
        return 31
    if op in (8, 9, 10, 11, 12, 13, 14, 15, 32, 33, 34, 35, 36, 37, 38, 39):
        return rt
    if op in (16, 17, 18, 19) and ((word >> 21) & 31) in (0, 2):
        return rt
    return None


def scan(base, data, targets, file_start=0):
    # Bounded constant propagation in sequential instruction candidates.
    # Reset at control transfers; deliberately misses some delay-slot/cross-block references.
    # No code-section boundaries are inferred, so embedded data can produce false positives.
    values = {0: (0, -1)}
    flags_loaded = {}
    hits = []
    for off in range(0, len(data)-3, 4):
        word = u32(data, off)
        op, rs, rt, imm = word >> 26, (word >> 21) & 31, (word >> 16) & 31, word & 0xFFFF
        pc = base+off
        record = lambda kind, target, **extra: hits.append({
            "kind": kind, "pc": h(pc), "file_offset": h(file_start+off),
            "target": h(target), "labels": targets[target], **extra})
        if word in targets:
            record("aligned_literal_pointer_candidate", word)
        old = values.get(rs)
        if old and rs and off-old[1] > 64:
            old = None
        result = None
        flag_result = None
        if op == 15:
            result = imm << 16
        elif op in (8, 9, 13) and old is not None:
            result = (old[0] | imm) if op == 13 else ((old[0] + signed16(imm)) & 0xFFFFFFFF)
            if result in targets:
                record("materialized_address_candidate", result)
        elif op in (32, 33, 34, 35, 36, 37, 38, 40, 41, 42, 43, 46) and old is not None:
            addr = (old[0]+signed16(imm)) & 0xFFFFFFFF
            if addr in targets:
                kind = "memory_write_candidate" if op >= 40 else "memory_read_candidate"
                record(kind, addr, register=rt)
                if op < 40 and addr == DEBUG_FLAGS:
                    flag_result = off
        if op == 12 and rs in flags_loaded and off-flags_loaded[rs] <= 48 and imm in MASKS:
            record("debug_flag_mask_candidate", DEBUG_FLAGS, mask=h(imm), password=MASKS[imm])
        if op == 13 and rs in flags_loaded and off-flags_loaded[rs] <= 48 and imm in MASKS:
            record("debug_flag_set_candidate", DEBUG_FLAGS, mask=h(imm), password=MASKS[imm])
        changed = reg_written(word)
        if changed:
            values.pop(changed, None)
            flags_loaded.pop(changed, None)
            if result is not None:
                values[changed] = result, off
            if flag_result is not None:
                flags_loaded[changed] = flag_result
        if op in (1,2,3,4,5,6,7) or (op == 0 and word & 63 in (8,9)):
            values = {0:(0,-1)}
            flags_loaded.clear()
    return hits


def build_report(executables, camera, hashes):
    images = {name: image(name, data) for name, data in executables.items()}
    local = {name: string_hits(base, body) for name,(base,body,_) in images.items()}
    modules = {}
    for name, (base, data, offset) in images.items():
        # The overlays overlap in RAM: never merge GAME and FLUFF symbols.
        targets = {DEBUG_FLAGS: ["shared cheat flags"],
                   0x80028858: ["memory-card load task entry"],
                   0x8008AFB0: ["camera loading message pointer"]}
        sources = [name] if name == "SLUS_009.63" else ["SLUS_009.63", name]
        for source in sources:
            for addr, labels in local[source].items():
                targets.setdefault(addr, []).extend(f"{source}:{label}" for label in labels)
        hits = scan(base, data, targets, offset)
        modules[name] = {"load_base": h(base),
                         "strings": {h(a): labels for a,labels in local[name].items()},
                         "references": hits}
    return {"revision": "USA SLUS_009.63", "sha256": hashes,
            "camera": camera_rows(camera), "modules": modules,
            "known_debug_flag_address": h(DEBUG_FLAGS),
            "known_debug_masks": {h(mask): label for mask,label in MASKS.items()},
            "limitations": [
                "Static references are candidates; check actual instruction boundaries and call chains.",
                "The main executable can call overlays; overlay load state needs runtime tracing.",
                "SELECT and right-stick input have not been located; do not patch candidate sites yet.",
                "M005 or any malformed record is reported without silently choosing field values.",
                "No disc writes, no executable rewrites, and no PPF output."]}


def self_test():
    # LUI t0,0x800A; ADDIU t0,t0,-0x3BA0; LW t1,0xB54(t0);
    # ANDI t2,t1,0x2000 -- shared flag access in existing USA analysis.
    words = [0x3C08800A, 0x2508C460, 0x8D090B54, 0x312A2000,
             0x3C0B8001, 0x356B1000, 0x80011000, 0x01204821, 0x312A2000]
    data = struct.pack("<" + "I"*len(words), *words)
    refs = scan(0x80010000, data, {DEBUG_FLAGS:["flags"],0x80011000:["camera.dat"]},2048)
    assert any(x["kind"]=="memory_read_candidate" and x["pc"]=="0x80010008" and
               x["file_offset"]=="0x00000808" for x in refs)
    assert sum(x["kind"]=="debug_flag_mask_candidate" for x in refs)==1
    assert any(x["kind"]=="materialized_address_candidate" for x in refs)
    assert any(x["kind"]=="aligned_literal_pointer_candidate" for x in refs)
    result = camera_rows(b"#name xPos\nGame 0 350 -4000 200 800 0 30 970\nM005 1 2 3 4 5 6 7 8 9\n")
    assert result["rows"][0]["Distance"]==970 and result["malformed"][0]["line"]==3
    print("Synthetic MIPS reference and camera-table tests passed")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    src = p.add_mutually_exclusive_group()
    src.add_argument("--bin", type=Path)
    src.add_argument("--extracted", type=Path)
    src.add_argument("--self-test", action="store_true")
    p.add_argument("--out", type=Path)
    args = p.parse_args()
    if args.self_test:
        self_test()
        return
    if not (args.bin or args.extracted) or not args.out:
        p.error("provide --bin or --extracted and --out, or --self-test")
    report = build_report(*read_inputs(args))
    with args.out.open("x", encoding="utf-8") as f:
        json.dump(report, f, indent=2)
        f.write("\n")
    print(args.out, "written: static candidates only; no disc modified")


if __name__ == "__main__":
    main()
