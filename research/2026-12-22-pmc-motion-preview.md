# Retail PMC skeletal motion preview — 22 December 2026 (WIP)

## Evidence

The user supplied three retail DATA.BIG members and the USA executable. Each bank size and SHA-256 matches the existing retail BIGF member index. No original executable, bank, model or texture is distributed with the tool. The executable has the PS-X EXE header, load address 0x80010000, declared body size 0xED800 and verified instruction anchors at 0x8004584C and 0x80055BD4.

| Bank | Bytes | Layout | Records | Distinct stored IDs | Keys | Duration (ticks) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| anim01.pmc | 97,164 | 1 | 96 | None stored in these records | 1,402 | 12–157 |
| BB_pw.pmc | 110,720 | 0 | 84 | 84 | 2,260 | 20–169 |
| base_pw.pmc | 124,356 | 0 | 117 | 116 | 1,850 | 12–169 |
| Total | | | 297 | | 5,512 | |

All 297 entries decode without rejection. There is a duplicate ID in the base bank; preserve the separate directory rows rather than discarding one. Labels are first-party file metadata, not established human-readable move names.

## Container and clip format

The retail loader at 0x800540A0 obtains the little-endian 16-bit count at bank+0 and layout byte at +2. Directory entries begin at +4. Layout 0 has 12-byte entries: 32-bit record start followed by up to eight ASCII label bytes. Layout 1 has four-byte record starts. Sorted unique offsets bound each record to the next start or end of the file.

The observed records start with 0x0105, followed by the 16-bit record-relative footer pointer at +2. Both observed layouts have a 344-byte motion header. At +6 are 21 descriptors of 16 bytes. The first 20 describe angle tracks: three signed 16-bit base values, unsigned stream offset, axis flags, and three unsigned per-axis bit widths. The final descriptor points to the root position stream (offset field at record+332). At record+342 is the quantization mode byte.

* In the two layout-0 banks, the footer has ID (u16, below 570), record byte extent (u16), duration (u8), key count (u8), and one unsigned tick per key.
* Contrary to applying the loader's ID-bearing branch indiscriminately, in the actual layout-1 anim01.pmc the footer begins directly with the duration and key count. It has no stored ID/extent prefix. The preview distinguishes these from numbered compact footers by checking both the record extent and strict timeline; ambiguity is rejected rather than guessing.
* All observed timelines start at zero, are strictly increasing, and end at duration minus one. The root stream contains exactly three signed little-endian halfwords per key, with zero or two trailing padding bytes before the footer in these samples.

## Angle decoding

The retail routines around 0x80055BC0 and 0x80055CEC read the base vectors and packed axis values. A compressed track reads unsigned LSB-first bits, key by key, X/Y/Z order, using the descriptor widths for active axes. The viewer applies signed base scaling and integer delta scaling based on the observed operations:

- base = (signed base component × scale) >> 12
- delta = signed low 32 bits of (unsigned packed value × 46603) >> shift
- **Corrected after user playback test:** shift 12 for mode 0, 11 for mode FF, 10 for mode FE. The initial implementation reversed 0 and FE because it misread the MIPS branch delay slots.
- Mode 2 in the alternate anim01 bank is interpreted as shift 14, based on matching source clips whose packed delta ratios are close to 4:1 versus numbered mode 0. Mode 1 uses shift 13 as a corresponding hypothesis; these alternate-mode interpretations are not native-code verified. See the correction report below.
- Angles use 4096 units per revolution.

The actual supplied SLUS_009.63 confirms the static 20-channel permutation at 0x8008F3A0 is identity (0–19) and the initial integer rotation scale at 0x8008B344 is 336. Root joint 1 and the special cases 376, 377, 503 and 504 use 364 based on the native decode branches. The viewer reads/validates these static values directly from the user's mounted executable, with the verified retail defaults if it cannot read them. Dynamic changes to the native scale or channel table in gameplay have not yet been traced. Interpolation uses shortest-path angle wrapping rather than reproducing the exact PS1 fixed-point interpolation.

## Integration

The native 3D preview retains the existing V6 20-joint table/19 model group mapping (joint 11 has no geometry). Candidate forward kinematics rotates rigid parts around parent- and child-side offsets. The root uses Y/Z/X matrix composition and other joints Z/Y/X, following the inspected rotation routines. This floating-point interpretation is experimental, not an exact GTE or native pose implementation. Zero rotation exactly reproduces the established V6 bind-pose coordinates in the synthetic test.

The bank and record controls appear only for structurally compatible wrestler models. Load the retail disc, select the wrestler model in MOTEX.BIG, choose the bank (same-stem wrestler-specific bank suggested when available), and choose the record. The preview begins in bind pose. Use Play PMC/Pause, previous/next tick and the optional root travel checkbox. Playback loops on an elapsed-time clock at an assumed 30 ticks/s, independent of achievable renderer FPS. Stable bind-pose framing avoids automatic zoom/recentering every frame. The same animated geometry is passed to the software, Vulkan, OpenGL, DX11 and DX12 rendering paths; the existing OBJ export remains a static bind-pose export.

Root travel is off initially. When enabled, the viewer linearly interpolates the raw XYZ samples relative to the first key. Native root scaling, orientation, offsets, collision, placement and synchronized two-wrestler choreography are still unresolved.

## Verification

- Portable synthetic regression tests include bounded directory/record parsing for both layouts, numbered compact footer, bit extraction, sample timeline, angle wrap, root interpolation, executable profile validation, identity pose, child transform propagation, stable camera fit, overflow/invalid input guards and unchanged source bytes.
- The freshly decoded 297 clips were evaluated for all 17,849 integer ticks using the previously supplied Bam Bam Bigelow P3O (348 vertices, 503 faces), both in-place and with relative root travel. Every tick yielded changed coordinates and no overflow or pose exception; the first tick of each clip also generated a nonempty GPU draw stream. This checks numerical integrity, not limb alignment or movement semantics.
- Portable native regression suite and cage inventory tests passed locally. The Windows workflow must verify the native GUI build. The retail disc UI and animation silhouettes still need a user visual check. The remaining 64 retail banks and prototype PMC format have not been exercised on actual samples during this pass.

The read-only [MayhemPmcAudit](../native-cpp/pmc_audit.cpp) CLI can inventory all available banks on a mounted retail disc, or inspect local extracted banks:
```
MayhemPmcAudit --exe SLUS_009.63 base_pw.pmc BB_pw.pmc anim01.pmc
MayhemPmcAudit "Mayhem.cue"
```
It reports the entry count, decoded/rejected records, unique stored IDs, key totals and tick ranges. No asset bytes are exported. For the older cage inventory, compact unnumbered entries are counted separately rather than assigned fictitious IDs.


## Playback correction following the user's recording

[Follow-up investigation](2026-12-22-pmc-quantization-correction.md): the recording showed the first BB animation (ID 379) looping with correct timing but only a fraction of its intended motion. The initial shift table was reversed for numbered 0/FE records. Correcting it produces a recognizable overhead two-arm strike sequence on the actual model. The exact native packed-bit decoder was executed in a small bounded instruction interpreter and matched 246,600 scalar angle outputs for the two numbered banks, including all 14 keys of ID 379. Static geometry, camera, and frame timer are unchanged. Native matrix rounding, root placement, gameplay transitions and paired moves remain WIP.
