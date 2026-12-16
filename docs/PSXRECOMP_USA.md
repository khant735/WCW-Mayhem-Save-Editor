# USA PSXRecomp static code research (16 December 2026)

## Inputs and tooling

User-supplied USA disc SLUS-00963, verified through the existing ISO9660 reader. Original binaries were extracted locally: SLUS_009.63 (974848 bytes), FLUFF.OVR (314916), GAME.OVR (314244). The SHA-256 identities are pinned in tools/prepare_recomp.py.

Upstream [RetroPortingToolKit/psxrecomp](https://github.com/RetroPortingToolKit/psxrecomp) revision `9487bbbdd0a141235f10f10239ef9918309b54fc`; shared MIPS core `ba7c9c123b3948b12f5e5d495f023c876bc07556`. Built the actual upstream psxrecomp-game and psxrecomp-analyze targets using GCC/G++ 14.2 directly from their CMake source lists because CMake was unavailable locally; no runtime build. Codegen fingerprint reported c0b86f5f.

## Actual generation results

| Input | Static analyzer functions | Analyzer byte coverage | Unresolved indirect transfers | C dispatch entries |
| --- | ---: | ---: | ---: | ---: |
| SLUS_009.63 | 2517 | 80.1% | 178 | 4242 |
| FLUFF.OVR | 300 | 59.6% | 5 | 108 scoped / 533 broad |
| GAME.OVR | 376 | 49.0% | 3 | 23 scoped / 579 broad |

The baseline executable's emitter produced 180 C shards (6545092 lines), dispatch and declarations. The other two have separate annotated MIPS listings, function tables, references, Ghidra imports, symbol maps, and both scoped and broad exploratory C outputs. The raw-overlay emitter was given static candidate seeds, not runtime-captured execution evidence. The broad translation uses a temporary analysis-only PS-X EXE wrapper and can misclassify data as instructions. Its dispatch table is not a verified runtime overlay. Analyzer function counts and emitter dispatch entries are different metrics. All tool invocations returned success; no native game compilation, runtime execution or gameplay verification was performed. Generated source is a machine translation, not the game's original C source.

## Load address evidence

The shared overlay base is 0x800B08E0: many absolute pointers resolve to aligned NUL-terminated strings in each overlay at exactly this base (1142 FLUFF pointer occurrences, 83 GAME pointer occurrences matched). In the main EXE, func_80015484 sets a1 to this same address before calling func_80073C00, and the startup code references the base. Names game.ovr and fluff.ovr are referenced from main code. The images overlap in RAM and must retain separate namespaces. Analysis wrappers have candidate entry seeds 0x800B6D9C (FLUFF) and 0x800B5CE0 (GAME), based upon direct-call targets from the main static analyzer whose corresponding overlay instruction begins with a negative-stack-adjustment prologue. These are research entry seeds, not verified overlay initialization routines. 55 and 4 such external seeds found respectively; high/verified analyzer entries augment those to 55 and 14 raw-emission roots. Actual overlay switching and complete seed coverage remain to be traced.

## Existing PAL port reference

[dotGrx/WCW-Mayhem-RECOMP](https://github.com/dotGrx/WCW-Mayhem-RECOMP), inspected at `7d75604c6a3fb432bc47da30eef47838ba65e9f9`, targets Europe SLES-02193, pins PSXRecomp 8077e71098ce0347d7d41d267630bc856816cf77 and has Ghidra seeds and PGXP/widescreen patches. Its published README specifies runtime password bits and PAL 25 fps; neither PAL unlock address nor timing should be assumed for USA.

The PAL executable entry PC is 0x80057548, USA entry PC 0x80057508. The two PAL prop-culling instruction sites at 0x80047BC0 and 0x80047BC4 do not match their expected words in the USA build at those addresses. Their exact expected contiguous instruction pair occurs once in the USA image at 0x80047C00 and 0x80047C04. This is a static signature match, not runtime validation of a widescreen patch. No PAL seeds or patches were fed into the USA generator.

## Reproduce locally

Clone the upstream revision and initialize its submodules. With CMake and a C++20 compiler available, build the two analysis/emitter tools without CHD support:

```sh
cmake -S psxrecomp/recompiler -B psxrecomp/recompiler/build -DPSXRECOMP_ENABLE_CHD=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build psxrecomp/recompiler/build --target psxrecomp-game psxrecomp-analyze
python tools/prepare_recomp.py "/path/to/WCW Mayhem (USA).bin" --framework psxrecomp --tools psxrecomp/recompiler/build --out /private/path/mayhem-code --broad-overlay-c
```

The reproduction helper was run end to end against the actual USA disc; all 311 C files across the five output groups were identical to the initial run. It refuses mismatched executable hashes. The public repository contains the original research helper and findings, not copyrighted disc data or game-derived source. Keep generated output private.

Next: trace the overlay loader, identify game-specific unlock and roster code, PCH/PTL/P3O parsing, CAW save writes, and compare BSA code/asset structures. Use the independent US code maps and appropriate region-specific references.
