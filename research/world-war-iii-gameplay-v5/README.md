# World War III Gameplay V5 — camera recentering and dive/corner correction

2027-01-01 · USA retail SLUS-00963 · GameShark only · Experimental, offline verified.

**Owner report on V4:** Overall better, but ring 2 still has problems with all turnbuckle moves, especially diving; ring 3 camera becomes extremely unstable when both wrestlers are inside. The exact tested size and V4 optional module selection were not explicitly stated. This is not a confirmation that all V4 fixes work. Preserve the already confirmed visual V3 placement, V1 travel, V2 apron boundaries and V3 entry.

**Subsequent owner gameplay test (100%, 2027-01-01):** V5 camera did not improve ring 3, and Optional Landing did not resolve the remaining problems. With both wrestlers inside ring 3, the camera zooms up above their heads; Gorilla Press temporarily restores normal framing, as does a wrestler exiting ring 3. When P1 is in ring 3 and CPU elsewhere, camera appears to follow CPU. See [V6 camera experiment](../world-war-iii-gameplay-v6/README.md).

## Codes

Keep the matching visual V3, Gameplay V1–V3 and V4 camera + exit/corners enabled. Retain V4 optional ropes only if already tested working. These are supplements, not a full WW3 stack. Start at 100% on a fresh boot. Do not enable Complete and individual Camera/Dive modules together. Optional Landing is separate and not included in Complete.

| Ring size | Camera (154 writes) | Dive/corners (74 writes) | Complete V5 (228 writes) | Optional landing (26 writes) |
|---|---|---|---|---|
| 100% | [Add](GS_100_WW3_V5_Camera.txt) | [Add](GS_100_WW3_V5_Dive_Corners.txt) | [Add](GS_100_WW3_V5_Complete.txt) | [Add](GS_100_WW3_V5_Landing.txt) |
| 125% | [Add](GS_125_WW3_V5_Camera.txt) | [Add](GS_125_WW3_V5_Dive_Corners.txt) | [Add](GS_125_WW3_V5_Complete.txt) | [Add](GS_125_WW3_V5_Landing.txt) |
| 150% | [Add](GS_150_WW3_V5_Camera.txt) | [Add](GS_150_WW3_V5_Dive_Corners.txt) | [Add](GS_150_WW3_V5_Complete.txt) | [Add](GS_150_WW3_V5_Landing.txt) |
| 200% | [Add](GS_200_WW3_V5_Camera.txt) | [Add](GS_200_WW3_V5_Dive_Corners.txt) | [Add](GS_200_WW3_V5_Complete.txt) | [Add](GS_200_WW3_V5_Landing.txt) |

[Restore camera](GS_Restore_WW3_V5_Camera.txt) · [Restore dive/corners](GS_Restore_WW3_V5_Dive_Corners.txt) · [Restore complete V5](GS_Restore_WW3_V5_Complete.txt) · [Restore optional landing](GS_Restore_WW3_V5_Landing.txt)

The 100%–200% modules have identical writes, relying on the size-specific V3 selector and original single-ring scale baseline. The restoration files are size-independent and restore V5 only, leaving prior codes intact. Disable affected cheats and reboot rather than restoring during a match. Keep each overlay guard adjacent to its write.

## Native camera trace

* 800170EC–80017124: participant array 801099A8, stride 1A0; count at 8009C478. Event id 8009C47B = 0D for World War III.
* 80016B8C: decompresses a 156-byte camera record via 80016B00, using u16 index table 800891DC and data at 800885C0.
* 800189E4 and 80018A18: evaluates camera preset every frame; the original call to 80016B8C is redirected through resident helper 8004F3EC. Native return value is unused by caller before next call.
* Presets 2, 3 and 36 hold fixed position (0, approx. 1766.44, -3072). Presets 14 and 15 are also fixed position. Coordinates use 512 fixed-point units per world unit. The camera's original Z is in front of ring 3 at all four presets: centre -3808/-4760/-5712/-7616. As wrestlers move across the old camera plane, the dynamic orientation calculation (80017EBC, target minus camera coordinates) can reverse direction. This is an evidence-based failure hypothesis, not a live trace of the reported camera glitch.
* For the five selected presets only, when event 0D has two participants whose roots select the same extra ring, translate fixed X/Z channels (record +0x00/+0x30) by that ring's centre. Verify flags at +4/+0x34 are zero. Keep Y, orientation/target channels, interpolation, zoom and all other bytes untouched. Each frame starts from fresh decompression, so offsets cannot accumulate. Ring1, different-ring cases, non-WW3, other counts and other presets deliberately retain native behaviour. Native camera switching/clipping, ring3 special presets, transition frames and cross-ring framing remain unverified.

## Dive and corner trace

| Hook | Native routine | Correction |
|---|---|---|
| 800B7244 | 800B6E58 via 800B722C | Translate fixed (8,8) reference to active ring using V4 facing helper 8002102C; preserve native angular difference calculation. |
| 800C83FC | 800B69C8 | Local directional turnbuckle input, original rotated displacement and translated target fields +22/+24. |
| 800C9640 | 800B70DC | Evaluate the signed ±1600 quadrant target and native angle in ring-local space. |
| 800C2C60, 800C399C, 800C9BB4 | 800B72D8 | Side-facing predicate now sees ring-local root and same original heading. |
| 800BC704, 800C76E0 | 800B73CC | Measure distance to native rope boundary relative to current ring; retain scaled rope constants. |
| 800C845C | 800B6E58 | If opponent pointer is absent or opponent +A8 is nonzero, translate fallback (8,8). Otherwise retain actual opponent world target, including different-ring target. |

All local wrappers use Gameplay V3 80058780 / 800588C4. They retain native animation and movement code. Ring selection remains geometric, not persisted per actor; ties at touching corners, paired grapple and dive trajectory tables, cross-ring targets, rope rebounds/Irish whips, and CPU AI remain unverified. No claim that all corner animations now work.

## Optional landing experiment

800CFE7C first clamps global ringside table at 800D78B0; leave this world clamp intact. At 800CFF34 redirect only apron exclusion tail through V3 wrapper (trampoline preserves overwritten native instruction and original delay-slot semantics). At 800C63D4 redirect native apron/canvas clamp 800CFAB8 through the local wrapper. The latter reads native apron table 800D7878; its ±952 dimensions are not present in the published size audit, so do not treat larger-size behaviour as corrected. The exclusion tail's immediate constants already have size-specific writes from single-ring scaling. Try optional Landing at 100% only initially. All four files are supplied for offline comparison, not gameplay certification. No weapon, wrestler-scale, Y or speed write is introduced.

## Verification and caveats

10,316 isolated assertions passed using a delay-slot/load-delay MIPS interpreter, including actual resident camera decompression across all 76 presets and four sizes, flags checks, pairs of ring roots, different events and participant counts, no cumulative drift, V4 published code provenance, localized corner facing/rope distance, native input routine with stubbed trig values, and local apron exclusion/clamp equivalence. Angle-helper calls use argument-checking stubs rather than executing the GTE-dependent angle routine. These tests do not run the full game, render a scene, or validate emulator recompiler timing. 1,928 guarded halfword/restoration comparisons passed across presets/modules. No halfword overlap with single-ring, visual V3, travel V1, Gameplay V2/V3/V4 audits. Two resident candidate regions 8004F3EC–8004F51C and 8006D6E8–8006D818 were scanned for external branch/jump/literal/nearby LUI+immediate references in SLUS, GAME, FLUFF; none found. Indirect references cannot be excluded. See Address_Audit.csv for exact originals and new values and Verification.txt for hashes.

To reproduce: privately obtain original binaries, copy V3 generate.py as v3.py, cpu3.py and d.py from previous research, V4 generate.py as v4.py. Copy earlier six audits to ring.csv, ww3.csv, travel.csv, v2.csv, v3.csv, v4.csv as described in V4. Copy V5 generate.py as v5.py, run python v5.py, python test.py, python verify.py and python caves.py. No original binaries are distributed.

## Test order

1. Start at 100%, existing matching stack. Add only Camera first. Put both wrestlers in ring 3 and move across it. Check the camera stabilises without ring1 regression; then repeat ring2. Test each wrestler travelling separately (cross-ring camera is unchanged).
2. On fresh boot retain Camera if successful, add Dive/Corners. Try four turnbuckles in ring2 and ring3: climb, stand, normal dismount, dive at opponent and empty canvas, CPU dives. Note corner, move, direction and whether landing or camera is wrong.
3. If diving/exit landing clips or snaps, separately test optional Landing at 100%. Check running entry and exits again. Restore only the failed module on reboot or disable it and reboot.
4. Only after 100% works, test 125/150/200. Full three-ring gameplay remains WIP.
