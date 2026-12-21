# Original-loader cage RAM capture and measured apron fit
21 December 2026 — USA retail SLUS-00963, Nitro; user capture `cage.bin` (8 MiB).

## Verified baseline
The first 2 MiB of the dump contains both original-loader calls (0x0c012f70), stock Y-position instructions, no post-recess wrapper and stock rope coordinates. Model at 0x801A7AF8, attached type-1 object at 0x801A7A38, translation (0,0,0). Header words 0x00010163, 0x00780001; vertex descriptor at +36 is count 120 and +40 is offset 60; +8=60, +12=1820. A 960-byte array contains signed 16-bit XYZ plus a zero halfword. The loaded-model capture is not a byte-for-byte copy of the disc asset. No raw RAM or extracted asset is distributed.

| Geometry | X | Y | Z |
|---|---|---|---|
| Original cage | -1049..1048 | 395..1347 | -1046..1046 |
| Nitro apron | -950..949 | top 394 | -949..948 |
| Proposed cage | -950..949 | 395..1347 | -949..948 |

Original cage height 952 units; 20 vertices at Y=395 (outer base), 20 at 396 (inner base), 40 at 871, 40 at 1347. Outer base extends ~98–99 units past apron on each side. Original base inner bounds X=-1024..1023 Z=-1021..1021. Post shafts reach Y=831 with outer X/Z about ±948–949. Rope centres at Y=520,648,776; side anchors ±768, endpoints ±736. All post translations zero. Four screenshots from 06:39:43–06:42:25 show original-height open-top cage above the apron, overhang beyond the posts, and wrestlers able to fight outside the ring. No working cage collision is established. Original Y=0 produces a base one unit above the apron, strong evidence for apron mounting, but not proof of intended match rules or developer intent.

## Standalone measured fit
[Forward](../patches/Mayhem-USA-Cage-Measured-Fit.ppf) · [Undo](../patches/Mayhem-USA-Cage-Measured-Fit-Undo.ppf). Apply only to a fresh USA retail 2352-byte-sector BIN (or a copy with only the direct loader). No save state or cheats. Existing patches preserved. Both PPFs are 685 bytes, data-only (no EDC/ECC repair).

Loader wrapper at 0x80048DE0, two hooks 0x8001D980 and 0x8001E6E4. Exact model ID 175, six header fields, and rolling 32-bit checksum (h=5381; h=h*33+word over 240 little-endian words, modulo 2^32; expected 0x9eeb4d11) must match before any mesh writes. The checksum is a practical guard, not cryptographic authentication. X'=((X+1049)*59349 >>16)-950; Z'=((Z+1046)*59428 >>16)-949. This Q16 transform matches exact floor-rational endpoint mapping at every vertex of the captured cage. No Y or other model bytes are written, so original height and base remain untouched; no repeated scaling on already fitted data. Model variants with different vertex data are deliberately rejected. Stock Y-position, original selector bytes and previous scaler region restored. Includes existing 32-unit inward post-assembly / rope-anchor experiment; rope and pad positions are correspondingly shifted, wrestler movement and climb/rope interactions are not yet adjusted. Not a globally validated arena fit.

Fitted base inner bounds X=-928..926, Z=-927..925. Inward post movement gives outer shaft edges about ±916–917, leaving a small estimated clearance (~8–11 units accounting for rail cross-section). Actual clearance and rope attachment need emulator confirmation. Geometry only; not a functional cage match.

## Verification
- Actual captured model executed through the existing MIPS branch/load-delay-aware interpreter: exactly 240 halfword X/Z writes, equal to the expected result, original Y and all other bytes unchanged. A second execution makes no changes. All 120 points match the exact rational mapping. Synthetic tests cover bad headers, changed checksum, non-cage ID, null and repeated model. Six fit/post tests passed.
- Stock executable hash and hook words checked. Forward/undo verified over the entire executable on stock, direct-loader-only and old consolidated fit; forward idempotent. Existing master restore includes all touched locations. No tested new DuckStation gameplay run; next capture should confirm fitted cage and actual post shifts.
- SHA256 forward: `4678f41812f90898a8caf8f8c766441219b22a34b92eb7c0264e32b1765fadb3`
- SHA256 undo: `498fee2cc20e2b7a814ce874aef9c11ef0ccdc47fd1f167f0cd7a37e096e731a`

[Builder](../tools/build_cage_measured_fit.py) · [Tests](../tools/test_cage_measured_fit.py) · [Diagnostic](../tools/inspect_cage_runtime.py).

## Subsequent user confirmation — 21 December 2026

After testing the standalone measured-fit PPF in DuckStation, the user confirmed that the cage now matches the ring size properly and suggested optional extra height in the future to increase gameplay difficulty. This supersedes the earlier pending visual-fit status, but not the pending numerical post-fit RAM measurements or collision, climbing, AI and match-rule work. Original 952-unit height remains the baseline. The two archived direct-loader-only screenshots in [the README restoration update](../README.md#2026-12-21--unused-steel-cage-restoration-wip) show the pre-fit model. The later user-uploaded screenshots (06:57:12–07:02:30) document the corrected visual fit at Nitro and World War III; five distinct views are embedded in the README, with the sixth linked separately. Exact post-fit numerical measurements and game mechanics remain unverified.
