# World War 3/III — Gameplay Travel V1 (for final V3 placement)

2027-01-01 · WCW Mayhem PS1 USA retail SLUS-00963 · GameShark only

The owner-confirmed [V3 placement](../world-war-iii-v3/README.md) is unchanged. This first independent gameplay experiment expands the **ringside travel envelope** to match the three-ring layout. It does not yet make rings 2 and 3 playable surfaces. No independent emulator gameplay test was performed; the exact native snippets and restore bytes were checked offline.

**Owner gameplay confirmation (2027-01-01):** perimeter walking now reaches the guardrail fences around all three rings. Rings 2 and 3 still have no physical apron boundary, can be walked through, and cannot be climbed into. [Gameplay V2](../world-war-iii-gameplay-v2/README.md) is the separate, offline-tested apron collision experiment. Other movement modes and larger presets remain unconfirmed.

## Installation

At 100%, retain the existing WW3 V3 100% visual groups and add only the 45-write travel supplement below, or use the complete merged entry instead. At 125%, 150% or 200%, the complete entry is preferred: it includes the matching consolidated single-ring V1–V7 defaults, unchanged WW3 V3 ring/world/static ropes, and this travel supplement, with duplicates removed. Do not enable the previous complete groups alongside the new complete code. Begin on a fresh retail boot, World War III event 0D, ordinary singles match. Use a CPU interpreter if possible, and no unrelated cheats or optional cage codes. Do not enable these codes for other venues: the guard identifies GAME.OVR, not the selected event. If necessary, split long entries at complete guard/write pairs; native cheat-device line capacity and emulator/recompiler timing are untested.

| Size | Travel supplement only | Entire matching WW3 V3 + travel | Restore travel only (matching base) | Restore stock from entire entry |
|---|---|---|---|---|
| 100% | [45 writes](GS_100_WW3_Outer_Travel.txt) | [449 writes](GS_100_Complete_WW3_V3_Travel.txt) | [Restore](GS_100_Restore_Single_Ring_Boundaries.txt) | [Restore](GS_Restore_Stock_From_100_Complete.txt) |
| 125% | [45 writes](GS_125_WW3_Outer_Travel.txt) | [1122 writes](GS_125_Complete_WW3_V3_Travel.txt) | [Restore](GS_125_Restore_Single_Ring_Boundaries.txt) | [Restore](GS_Restore_Stock_From_125_Complete.txt) |
| 150% | [45 writes](GS_150_WW3_Outer_Travel.txt) | [1122 writes](GS_150_Complete_WW3_V3_Travel.txt) | [Restore](GS_150_Restore_Single_Ring_Boundaries.txt) | [Restore](GS_Restore_Stock_From_150_Complete.txt) |
| 200% | [45 writes](GS_200_WW3_Outer_Travel.txt) | [1122 writes](GS_200_Complete_WW3_V3_Travel.txt) | [Restore](GS_200_Restore_Single_Ring_Boundaries.txt) | [Restore](GS_Restore_Stock_From_200_Complete.txt) |

At larger sizes the standalone supplement replaces 13 existing default V5 addresses; remove those original writes before enabling it. Do not rely on cheat update order. The complete merged entry is already conflict-free. Disable active scaled cheats before restoration and cold boot/reload; existing allocated meshes will not be removed by restoring code bytes. For a travel-only rollback from a merged entry, disable it and use the matching travel restore, then re-enable the previous V3 and single-ring baseline. The full restoration restores only the groups in the supplied merged entry, not unrelated modifications. All travel writes are individually guarded with D00B08E0 0006 (GAME versus FLUFF). No PPF and no original binaries are distributed.

## Phase 1 — outer envelope

V3 retains ring centres (0,0), (-W,-W), (0,-2W), W=1904×scale. The original outer floor is ±B, B=1704×scale. The V3 world transform shifts negative lateral vertices by -W and negative longitudinal vertices by -2W. Expanding the positive side would put wrestlers through the unchanged fence. The travel envelope therefore becomes:

| Size | X min | X max | Z min | Z max | Visual fence minimum X/Z (V3 measured) |
|---|---:|---:|---:|---:|---:|
| 100% | -3608 | 1704 | -5512 | 1704 | -3646 / -5566 |
| 125% | -4510 | 2130 | -6890 | 2130 | -4558 / -6958 |
| 150% | -5412 | 2556 | -8268 | 2556 | -5469 / -8349 |
| 200% | -7216 | 3408 | -11024 | 3408 | -7292 / -11132 |

The table uses the nominal V3 fence envelope with the original margin proportionally scaled. Visual world geometry is unmodified. Mesh extents alone do not prove every individual fence segment, floor seam or corner aligns.

### Native addresses (GAME.OVR, base 800B08E0)

- 800D78B2 / 800D78B6: region 2 rectangle X min and Z min. Positive bounds and ramp records remain at baseline. Both actual and projected region selectors (800CE3D0 / 800CE34C) use the same table. Four-corner occupancy 800CE500, paired/single outside collision 800CDA94, and walking/running region 2 movement path 800D04B0 (loads outer table at D06FC–D0800) consume this data.
- 800CC990–800CC9B4 and 800CC9C4–800CC9E4: stock signed absolute-coordinate hard clamp replaced by explicit independent signed X/Z comparisons. A negative violation moves the result to min+150; a positive violation to max−150. The original s2/s1 correction deltas at CC9B8/E8 and s3 initialization are retained. No code cave or new actor data.
- 800D78EA / 800D78EE / 800D78F2: extend left ringside row X min, Z min and Z transverse minimum. 800D78FC / 800D7900: extend right row Z min and Z transverse minimum. Keep the original 288-unit transverse margin. The rear row 2 (800D7904) is deliberately kept at its original scaled extent: extending its narrow X corridor down the whole venue would introduce an artificial channel towards ring 3. The extended central zone is handled by the outer rectangle. Other action-specific boundary rows remain stock/matching V5.
- Native actor X/Z, Y, animation and running speed, ring/mat sizes, existing rope and turnbuckle geometry untouched. No new instructions in the resident executable or WW3 allocation caves.

## Phase 2 — ring-local gameplay research (not issued)

Current projected ring classifier CC3CC–CC418 only recognises ring 1 (inside ±R = 1, apron ±A = 3, outside = 2). Ring 2 and ring 3 remain region 2. Turning a second ring into a native region-1 area solely by changing this classifier would make CD79C, B7A70, BA1D8 and B7B9C apply origin-centred clamps and targets, likely pulling the wrestler back toward ring 1. Maintain separate current and projected ring IDs, and use offsets from V3 when converting to ring-local coordinates. Do not change root coordinates globally without translating the associated targets and linked actors.

Native region-2 height dispatch CF444 → jump-table entry 800B0D3C → CF5B8 (sets actor+0A=0 under its argument gate), with calls from C23F4 and C66BC; CF3F8 writes active region +68 and height reference +12. CE778 clamps actual height against +12. These are useful starting points for independent mat support, but changing a height alone does not establish climbing or travel. Ring 1 height 400 remains native. No fake collision/height-only teleport is supplied.

Next: trace locality through region classification, actor bounding boxes, movement rollback, entry gate BA1D8, state 44/45/46 completion, four corner anchors, rope state and return from rings 2/3. Test player/CPU separately, simultaneous occupancy, Irish whips, grapples across ring IDs, dives between adjacent corners, count-out and camera. Additional ring ropes are still static visual clones and share no independent rope deform/rebound logic. Camera and weapon placement across the expanded enclosure remain open.

## Gameplay test order

1. 100% stock ring size + confirmed V3 + travel supplement only. Exit ring 1 normally. Walk around the side of ring 2 and along the long barricade toward ring 3; try returning the same route. Keep outside the two decorative aprons; stepping through their mats is still expected to be possible.
2. Run both directions along the outer path (not through the additional rings). Check for early invisible walls, crowd/barricade penetration and camera culling. Try both human and CPU wrestlers. If available select match rules that allow extended ringside testing; count-out is intentionally untouched.
3. Return to ring 1 and test climb/run re-entry, normal rebounds, turnbuckle and grapple. Repeat at 125% only after the stock-size travel works. 150% and 200% diagnostic only. Report active preset, side/direction, whether walking or running stops, and ideally a RAM dump at the obstruction.

## Evidence and reproducibility

[Exact addresses and matching restoration values](Address_Audit.csv) · [Offline checks](Verification.txt). 1024 isolated native tests: 400 hard-clamp cases, 544 actual/projected region selector cases, 36 region-2 running cases, 24 four-corner occupancy cases, 20 second-table selector cases. Check counts are across 4 scales; selector count includes exact seams and transformed ring centres. MIPS subset interpreter models branch and load delays; this is not full PS1 emulation. Verified no overlap with the 404 V3 placement writes; 13 intentional overlaps with V5 single-ring writes deduplicated in combined entries. Complete resident and GAME restoration tested byte-for-byte. No live match or device test; no independent collision/grapple/AI/camera proof.

To reproduce privately: put generate_travel.py, merge.py, cpu.py and [d.py](../ring-boundary-v4/d.py) in a scratch directory with the three original retail files. Copy the prior V5 Address_Audit.csv as Address_Audit.csv, the consolidated single-ring Address_Audit.csv as ring.csv, and final V3 Address_Audit.csv as ww3.csv. Copy the four previous WW3 complete entries as ww3_100.txt etc., the three consolidated single-ring entries as single_125.txt etc., plus the two full previous restoration entries as restore_ww3.txt and restore_single.txt. Run python generate_travel.py then python merge.py; outputs go in out/. The input source files remain untouched.
