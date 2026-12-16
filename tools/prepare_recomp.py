"""Reproduce the Mayhem USA static code research from a user-supplied raw BIN.

Requires built PSXRecomp psxrecomp-game and psxrecomp-analyze tools.
Generated outputs are game-derived; keep them outside the public repository.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
from inspect_disc import Disc

BASE = 0x800B08E0
EXPECTED = {
    "SLUS_009.63": "967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a",
    "FLUFF.OVR": "d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426",
    "GAME.OVR": "9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7",
}


def extract(bin_path, out):
    out.mkdir(parents=True, exist_ok=True)
    with bin_path.open("rb") as stream:
        disc = Disc(stream, bin_path.stat().st_size)
        entries = {n:(l,s) for n,l,s in disc.root()}
        for name, expected in EXPECTED.items():
            payload = disc.read(*entries[name])
            if hashlib.sha256(payload).hexdigest() != expected:
                raise ValueError(f"{name}: different revision; refusing fixed address research")
            (out/name).write_bytes(payload)


def external_seeds(edges, data):
    return sorted({
        e["to"] for e in edges
        if e["kind"] == "direct" and e["pc"] < BASE
        and BASE <= e["to"] <= BASE + len(data) - 4
        and (e["to"] - BASE) % 4 == 0
        and struct.unpack_from("<I", data, e["to"]-BASE)[0] & 0xffff8000 == 0x27bd8000
    })


def analysis_wrapper(data, entry):
    header = bytearray(2048)
    header[:8] = b"PS-X EXE"
    struct.pack_into("<IIII",header,16,entry,0,BASE,len(data))
    return header + data


def write_seeds(path, seeds):
    path.write_text("".join(f"0x{x:08X}\n" for x in sorted(seeds)), encoding="ascii")


def run(cmd, log):
    with log.open("w") as stream:
        subprocess.run([str(x) for x in cmd], stdout=stream, stderr=subprocess.STDOUT, check=True)


def analyze(tool, exe, out, seeds=None):
    out.mkdir(parents=True,exist_ok=True)
    cmd = [tool,exe,"--out",out,"--disasm",out/(exe.stem+".asm"),
           "--emit-tsv",out/"functions.tsv","--emit-ghidra",out/"ghidra_import.py",
           "--emit-symbol-addrs",out/"symbol_addrs.txt"]
    if seeds is not None: cmd += ["--seeds",seeds]
    run(cmd,out/"analyze.log")
    return json.loads((out/"analysis.json").read_text())


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("bin",type=Path)
    p.add_argument("--framework",type=Path,required=True)
    p.add_argument("--tools",type=Path,required=True,help="directory containing both compiled tools")
    p.add_argument("--out",type=Path,required=True)
    p.add_argument("--broad-overlay-c",action="store_true",help="extra speculative whole-image translation")
    args=p.parse_args()
    out=args.out.resolve()
    framework=args.framework.resolve()
    tools=args.tools.resolve()
    exe_dir=out/"executables"
    extract(args.bin,exe_dir)
    main_exe=exe_dir/"SLUS_009.63"
    analyze(tools/"psxrecomp-analyze",main_exe,out/"analysis")
    run([tools/"psxrecomp-game",main_exe,"--project-root",framework,
         "--strict","--out-dir",out/"main"],out/"main.log")
    edges=json.loads((out/"analysis"/"edges.json").read_text())["edges"]
    for name in ("FLUFF","GAME"):
        d=out/name.lower();d.mkdir(exist_ok=True)
        exe=exe_dir/(name+".OVR");data=exe.read_bytes()
        seeds=external_seeds(edges,data)
        if not seeds: raise ValueError(f"No plausible direct-call roots for {name}")
        seed_path=d/"external_seeds.txt";write_seeds(seed_path,seeds)
        wrapper=d/(name+".analysis.exe");wrapper.write_bytes(analysis_wrapper(data,seeds[0]))
        a=analyze(tools/"psxrecomp-analyze",wrapper,d,seed_path)
        roots=set(seeds)
        roots.update(f["addr"] for f in a["functions"]
                     if f["confidence"] in ("verified","high") and not f["is_data"])
        static=d/"static_seeds.txt";write_seeds(static,roots)
        run([tools/"psxrecomp-game",exe,"--overlay","--raw-module-base",hex(BASE),
             "--raw-module-entry",hex(seeds[0]),"--bios-profile",framework/"bios"/"SCPH1001.toml",
             "--seeds",static,"--out-dir",d/"generated"],d/"recompile.log")
        if args.broad_overlay_c:
            run([tools/"psxrecomp-game",wrapper,"--project-root",framework,"--seeds",seed_path,
                 "--strict","--out-dir",d/"broad_static_c"],d/"broad_static.log")
        print(name, "analysis functions",a["stats"]["total_functions"],"static roots",len(roots))


if __name__ == "__main__":
    main()
