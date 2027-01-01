# Ring Size Modifier — boundary follow-up (2027-01-01)

USA retail SLUS-00963 only. Add these **supplements** to the existing same-percentage Visual and Gameplay codes: [original README](../../README.md). Do not combine different percentages. No PPF, original game files or asset data are distributed.

## Evidence and use

**Subsequent user runtime report (2027-01-01):** walking now reaches the ropes; running still stops short and turnbuckle climbing leaves the wrestler suspended away from the enlarged pad. This confirms the walking improvement only. See [V3 running and turnbuckle follow-up](../ring-boundary-v3/README.md) for separate offline-tested candidates.

The owner's two Goldberg screenshots show a visible gap between the wrestler and the scaled ropes when movement stops. The screenshots do not establish which cheat groups were active or their exact scale. The original game has a separate bounding-box clamp omitted from the 2026-12-31 recipe.

Start on a clean boot at 125%; enable original Visual + Gameplay plus `GS_125_01_Body_Bounds.txt` before match load. The apron supplement is optional for the next stage of tests: `GS_125_02_Apron.txt`. Groups 03 and 04 are separately isolated experimental candidates. Do not enable them until baseline movement has been tested. Do not use 200% for normal matches: the stock outer area conflicts with its apron. Original height and wrestler dimensions are not modified by any of these writes.

| Group | Halfword writes | Status |
|---|---:|---|
| 01 Body Bounds | 20 | Offline execution verified; not PS1 runtime tested |
| 02 Apron | 20 | Offline execution verified; not PS1 runtime tested |
| 03 Entry Exit | 10 | Original instructions/formulas verified; behavior untested |
| 04 Side Selection | 4 | Original instructions/formulas verified; behavior untested |

Full exact addresses, signed original instruction interpretations, restoration values and all three replacements: [Address_Audit.csv](Address_Audit.csv). [Verification log](Verification.txt).

Disable all modified cheat entries before enabling corresponding GS_100 restoration entries; restore original Visual and Gameplay separately using the previous README. Cold boot/reload the match after restoring, since already-loaded meshes or actor state are not rebuilt by writing instruction originals. Disabling a cheat alone need not undo a RAM write. The D00B08E0 0006 guard precedes every write to distinguish GAME.OVR from FLUFF.OVR; not a general overlay integrity check. Recompiler/instruction cache timing not runtime tested.

## Direct retail trace

SHA256 from privately supplied originals:
- SLUS_009.63 (974848 bytes): 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR (314244 bytes): 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR (314916 bytes): d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426

GAME.OVR base 800B08E0; resident EXE payload base 80010000 after 0x800-byte header. Addresses are RAM, not disc offsets. Original visual recipe already adjusts rope endpoints 768, rope side contact 736, logical ring R=760, apron A=952 and corner destination 712. The 2026-12-31 research also documents unchanged rope contact height and tolerance.

### Main omission: wrestler bounding-box collision

Call 800C62A8 -> 800CD79C in the actor update. Actor+68 must be region 1; action 73 and animations 11/14 bypass. Body extents +10C/+10E/+110/+112 are checked on X and Z; root coordinates +6/+8 are corrected by boundary minus extent. Paired actors receive the same correction where +91/+17C/+160 permit. The single-actor animation 89 path also calls 800D0444; its downstream effects have not been exercised. Caller uses return value to update actor+89 in certain contexts.

Stock body clamp ±772 is R+12. Preserve this fixed 12-unit margin, rather than increasing body dimensions. Negative strict comparisons use -L+1; positive comparisons use L. No collision-shape, animation speed, action IDs or vertical data are changed.

| Preset | R | A | L=R+12 |
|---|---:|---:|---:|
| 100% | 760 | 952 | 772 |
| 125% | 950 | 1190 | 962 |
| 150% | 1140 | 1428 | 1152 |
| 200% | 1520 | 1904 | 1532 |

### Apron and entry/exit

800B846C calls 800B7B9C for region 3. The routine separately limits positions around the corner (664=R-96), caps outer axes at 880=A-72, and pushes the actor outside the inner square of 856=A-96 with 857. The original signed comparisons and inclusive offsets remain intact. The new apron thresholds preserve those margins.

800BA2D8–800BA448 contains directional and region-dependent transition predicates: 632=R-128, 976=A+24, 1192=A+240, and a horizontal strip with offsets R-1 and 2R-1. Group 03 changes those only. It does NOT establish correct entry/exit animation endpoints or match count logic.

800B8454 -> 800B7A70 tests movement via 800B7524; 800B7B18/30/44/6C still check +481/-480 and can call 800B7570. That state-transition routine references action 73 and writes target coordinates ±1600 at 800B7640/7688/7768; 800B76BC/77A0 use 481 and 800B76EC/77D0 use 601. No changes to these values yet: the destination and resulting physics must be observed before moving it, especially where apron and outside world overlap. No claim of corrected rope rebounds, Irish whips or running rope animation. Existing rope side/height detection is not the rebound state machine.

### Turnbuckles, other movement limits and cage

800D344C and the path around 800D36D0 calculate distances to stock ±760 based on actor +0C/+0E; group 04 updates these side-selection constants. The previous recipe adjusts corner destinations (800BDEE4–800BDF08); neither change proves climbing, diving, corner grapples or rope breaks. Remaining candidate movement checks include 800B92C8–800B92E0 (±664), 800C0DA4–800C0DC8 (±664), 800BB558–800BB5D0 (state-dependent coordinate storage), and 800D0C18–800D2560 (several position-based action conditions). They are not part of these codes. Cage visual scaling alone does not prove cage confinement/climbing; test separately.

### Ringside geometry is an independent blocker

800C630C -> 800CDA94 selects region-2 outside collision data; 800CE34C/800CE3D0 scan four 14-byte rectangular region records beginning 800D78B0. The original records (signed 16-bit fields shown) are:

| Address | Type | X min,max | Z min,max | Remaining fields |
|---|---:|---|---|---|
| 800D78B0 | 2 | -1704,1704 | -1704,1704 | 0,0 |
| 800D78BE | 6 | -400,400 | 1705,2850 | 0,190 |
| 800D78CC | 7 | -550,550 | 2851,4000 | 190,190 |
| 800D78DA | 8 | -550,550 | 4001,7000 | 400,400 |

At 125% apron leaves 514 units to this stock square; 150% leaves 276; 200% apron extends 200 units **beyond** the region-2 square. The rectangles connect to additional paths and the arena mesh is not enlarged by these codes. The table is deliberately untouched. A full ringside/world fix needs geometry-specific barricade, steps, entrance, floor and path collision analysis. Do not widen the table in isolation.

### Camera

Existing [R4 camera research](../camera-resident-r4.md) identifies frame update 8001B574, native selection/evaluator 800189E4, final pose 80099E9C and projection/conversion 80018D94 called at 8001B86C. These are investigation points, not proven clipping constants. No camera clipping or zoom cheat issued. Black area in one supplied screenshot is not sufficient to diagnose clipping.

## Offline checks and next steps

A small instruction-level interpreter ran the actual original/edited body clamp and apron instruction ranges with MIPS branch/load delays. 92 body clamp cases (stock and 3 scales, opposite axes, corners, single/paired, region/state/animation bypass) and 44 apron cases (stock and 3 scales, edges/corners) passed with untouched Y. Not a full PS1 CPU or match emulation. All 54 writes per preset were checked against original full instructions, non-overlap with earlier address audit, signed ranges, GAME byte-for-byte restoration and FLUFF guard rejection. Tests do not establish when the cheats are applied in DuckStation or when a recompiler invalidates translated code. Groups 03/04 only static-verified.

Live test: clean retail 125% with original Visual + Gameplay + group 01; walk and run to all 4 ropes with both human and CPU, then test rebound, Irish whip, grapple, corner, climb/dive, exit/entry, count-out and camera. Add group 02 only next, then independently group 03 and 04. Record which entries were enabled and capture raw 2 MiB PS1 RAM (80000000–801FFFFF) at movement stop and before/after a rebound; confirm 800CC3CC and 800CD840 instruction writes. Repeat at 150% after baseline succeeds. Keep 200% experimental until matching arena and outer collision fixes exist.
