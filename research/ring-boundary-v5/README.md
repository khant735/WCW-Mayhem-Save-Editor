# Ring Size Modifier V5 — ringside collision and barricade scaling (WIP)
2027-01-01 · PlayStation USA retail SLUS-00963 · GameShark only

**Runtime report from project owner:** after V4, "That works." In context this confirms climbing/running re-entry now works. The exact size and optional groups enabled were not stated. V1–V4 remain unchanged. V5 is **offline verified**; subsequent user screenshots at 125% versus 100% show remaining guardrail/ramp and crowd overlap, documented in [V6](../ring-boundary-v6/README.md).

## Installation

Keep the working matching V1 Visual/Gameplay, V2, V3 and V4 configuration. Add BOTH new entries of the same scale for a fresh normal singles match: Ringside Collision (98 guarded halfword writes) and Fence Visual (64 halfword writes; depends on V1 Visual already installed). Enable before arena construction and use CPU Interpreter where possible. Never switch scale mid-match or load an old running-match save state. Begin with 125%; 150% and especially 200% are diagnostic only. Expanded arena floor, stage and camera are not yet aligned; do not enter the ramp/backstage as a normal gameplay test. The V5 entries are additional to, not replacements for, V1–V4.

| Width and length | Collision | Barricade visual |
|---|---|---|
| 125% | [GameShark](GS_125_Ringside_Collision.txt) | [GameShark](GS_125_Fence_Visual.txt) |
| 150% | [GameShark](GS_150_Ringside_Collision.txt) | [GameShark](GS_150_Fence_Visual.txt) |
| 200% | [GameShark](GS_200_Ringside_Collision.txt) | [GameShark](GS_200_Fence_Visual.txt) |
| 100% restoration | [Restore](GS_100_Ringside_Collision.txt) | [Restore](GS_100_Fence_Visual.txt) |

[Exact original/replacement halfwords](Address_Audit.csv) · [Offline verification](Verification.txt)

Disable V5 entries before using their restoration entries, then cold boot/reload the match. For full stock restoration disable/restore V1–V4 as well. The fence restore returns its two loader hooks to retail; if you previously enabled the optional V1 cage visual hooks, re-enable them separately after a reboot if desired. Already loaded meshes won't shrink in place. No PPF, retail executable or asset file is distributed.

## Original retail provenance

Private Drive copies retrieved and SHA-256 calculated:
- SLUS_009.63: 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR: 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR: d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426
- MOTEX.BIG: 64d7896c54cb6b1ef127b4620d503965644a65ec164986d43a9671c80af4c047
- DATA.BIG: 9bc84905477c232adce31721d3e8e173b54048aae73b32861976d847bc693816

The first three match V1–V4 hashes. GAME.OVR base 800B08E0, first halfword 0006; FLUFF first halfword 0005. Every GAME write has the D00B08E0 0006 guard (not a complete overlay integrity check). Prior registry research was used; raw linkinfo.pln was not independently re-acquired in this pass.

## Native ringside and ramp collision

Two seven-halfword (14-byte) signed tables exist in GAME.OVR. First four records at 800D78B0 are (region, xmin, xmax, zmin, zmax, height start, height end):

| Region | Stock X | Stock Z | Stock Y start/end |
|---|---|---|---|
| 2 | −1704..1704 | −1704..1704 | 0/0 |
| 6 | −400..400 | 1705..2850 | 0/190 |
| 7 | −550..550 | 2851..4000 | 190/190 |
| 8 | −550..550 | 4001..7000 | 400/400 |

800CE34C selects using projected actor +0C/+0E; 800CE3D0 uses actual +06/+08. Both select first matching inclusive rectangle, otherwise return null. 800CDA94 calls projected selector at 800CDAC4, selects fallback region by actor +6C when outside, then checks four corners of the actor bounding box via 800CE500 at 800CDB50; flags at +118/+11C/+120/+124 are consumed to nudge paired or single actors within the outer region. 800CE208 calls current-coordinate selector, and 800CE234–800CE2A0 computes ramp height from Z and the intact height field 190; changing ramp length changes gradient, not standing height. Type 7 sets height directly. The original +06/+08 positions and +12 height fields are not scaled as actor data.

Second table at 800D78E8: 17 records, same size but the last two halfwords are horizontal transverse bounds, **not height**. 800CCE80 selects records 0–12 for region states 1/2 and 13–16 for state 8. 800CE468 looks up projected position; type 1 compares actor bounding-box Z (+110/+112), type 0 compares X (+10C/+10E), and applies the native ±16 position correction at 800CCF90/800CCFB8 and 800CD070/800CD094. For rows 0–3, ringside rectangles use the stock apron ±952 and outer ±1704; rows 4–8 cover ramp and entry strips; rows 9–12 are near the stock logical ring ±760. Rows 13–16 (a different state/area) are unchanged. This is a positional region/collision trace, not a complete mapping of AI or every arena.

The new table values scale absolute region boundaries and preserve 288-unit transverse clearances and inclusive seams (B+1, Z+1, Q+1). This preserves fixed collision clearance rather than scaling the wrestler. Native direct boundary checks at 800CC9A0/D0 use B+1 and CC9B0/B4/E0/E4 restore the root to ±(B−150); V5 preserves the fixed 150-unit clearance. None of these writes overlaps V1–V4 collision addresses. Native movement and animation speed are untouched.

| Size | R (logical ring) | A (apron) | B (outer floor) | B−150 | Near ramp Z | Far ramp Z |
|---|---:|---:|---:|---:|---:|---:|
| 100% | 760 | 952 | 1704 | 1554 | 1705 | 2850 |
| 125% | 950 | 1190 | 2130 | 1980 | 2131 | 3562 |
| 150% | 1140 | 1428 | 2556 | 2406 | 2557 | 4275 |
| 200% | 1520 | 1904 | 3408 | 3258 | 3409 | 5700 |

The first table's far platform end 4000 and exit end 7000 also scale. Ramp-related absolute cutoffs remain at 800CE1E4 and 800B939C (3901) and 800B9D44/7C (4001); their exact state semantics and corresponding stage/entrance meshes are not yet reconciled. Therefore the expanded ramp limits are a **collision hypothesis**, not a working full entrance route.

## Barricade and surrounding 3D world

Direct inspection of original MOTEX.BIG geometry (signed X/Y/Z vertex bounds):

| Asset | Vertices | X | Y | Z |
|---|---:|---|---|---|
| fence.p3o | 186 | −1742..1747 | 1..290 | −1758..2909 |
| fencehi.p3o | 342 | −1742..1747 | 1..290 | −1758..2909 |
| ring.p3o | 51 | −950..949 | 0..392 | −949..948 |
| ringhigh.p3o | 153 | −950..949 | 0..394 | −949..948 |
| cage.p3o | 120 | −1049..1048 | 395..1347 | −1046..1046 |
| arena.p3o | 180 | −4906..4906 | 0..2695 | −4906..4203 |
| nitroh.p3o | 429 | −1927..1927 | 1..1661 | 2036..5111 |
| nitrob.p3o | 93 | −4236..4236 | 0..0 | −1914..5120 |
| nnitrob.p3o | 102 | −4236..4236 | 0..0 | −1914..4655 |

The stock fence's X and negative-Z positions leave a small margin outside the logical floor. At 200% the enlarged apron (±1904) already exceeds the stock fence and floor edge. V5 makes both fence LOD meshes use the same horizontal multiplier as V1. It redirects the two original fence/cage loader calls 8001D980 and 8001E6E4 from 0C012F70 to 0C0123C3 (80048F0C), calls the original loader at 8004BDC0, checks IDs 139/140, P3O magic 0163, group count 1, vertex count 186 or 342, vertex offset 60, then uses V1's existing directory/bounds checks and X/Z loop at 80048E88 onwards. The same scale is inherited from the enabled V1 Visual code; the fence text is identical between percentages. Fifth stack argument, original return pointer and stack restored. The Y, UVs and all non-vertex bytes are unchanged. The original loader tail's restoration bytes are in the audit.

The extra resident code occupies 80048F0C–80048F83, the remaining tail of the same candidate-unused original function used by V1. No direct branches or aligned pointer targets into the newly occupied tail were found in the inspected retail executable/GAME/FLUFF scan from outside that function. This does not prove there are no indirect references. This code is experimental; do not use with the earlier standalone cage fit/height wrapper or another cheat using this region. Do not enable the optional V1 cage visual hook concurrently, since it writes the same two calls. V5 dispatches other IDs through the original V1 post-loader check, including ID 175 if a compatible cage-ID-only loader has restored the stock cage model. This does not implement cage physics.

The arena mesh is not a single object: resident selector tables at 80089B14 and 80089AE4 feed different stage/floor calls 8001D59C, 8001D650 and 8001D6EC, plus other calls on the alternate construction path. The original venue meshes have distinct stage dimensions and base-floor extents; e.g. high/low Nitro mesh begins at Z≈2036 and different arenas have different entrance shapes. No separate ring-step model was identified by filename in the inspected archive. The exact step geometry/attachment, floor seams, stage placement and other scene meshes have **not been corrected**. Particularly at 200%, the fixed stock floor's negative-Z edge (e.g. −1914) can fall short of the new boundary (−3408). Do not claim the entire surrounding environment is fixed or walk into a graphical void. A future coordinated world transform must move the floor/stage/steps and related anchors together, with model ID and Y/normal verification.

## Camera, steel cage, Irish whips, rebounds and dives

DATA.BIG contains camera.dat (1122 bytes). It has named stock position/target/transition/distance records; Game uses (0,350,−4000) looking at (200,800,0), distance 970; P002 uses distance 1190, P009 470. Existing DBGMNU research traces native evaluator 800189E4, per-channel clamps and interpolation at 8001848C (min/max loads +0C/+10 and threshold +08), automatic evaluation 8001B658, final pose at 80099E9C and projection conversion call 8001B86C → 80018D94. This explains why indiscriminately multiplying a camera distance or removing the clamp is not a verified solution: preset selection, target tracking, distance, occluders and projection remain distinct. No camera code is issued in V5; camera clipping is open.

V1/V3 rope distances and transition gates remain untouched. 800B73CC calculates signed side distance from actor facing and X/Z; V1 corrected its absolute ring edges. V3 optional linked running travel compares both coordinate deltas against 1521 at 800C729C/C2C4 and exits the state via 800B8A14 state 3 when exceeded. Its existing same-percentage code is a candidate for long Irish-whip travel, not a verified Irish whip implementation. Do not change movement or animation speed. V3 corner climb anchor 696/728 and optional corner/paired-movement codes remain available; diving, landing and dismount trajectories were not executed in a live match. No new player hitbox, dive speed, state dispatch or turnbuckle coordinates are altered by V5.

Original cage dimensions and height preserved through the shared V1 visual scaler; visual-only cage relative overhang scales. The older fitted cage PPF changes geometry/origin and uses the same candidate code region, so compatibility is not established. A cage match, confinement, climb, escape, rope rebound with cage, and cage-specific collision must be verified independently. No cage collision patch is claimed.

## Offline verification and first live test

9,996 executions of the native region selector routines on stock and three scaled tables, 252 hard-clamp snippet checks, 196 four-corner occupancy checks, and 12 V1+V5 wrapper executions on genuine low/high fence and cage byte arrays with a stub loader (including unrelated ID rejection). Both forward/restore sequences recover complete corresponding retail file bytes at every scale. No PS1 emulator match or animation sequence was run; these are instruction-level and byte-level checks, not runtime evidence. The full 125/150/200 percentages are supplied but V4 user confirmation is not proof of all three.

Recommended live order: normal singles match at 125%, walk around all four sides, inspect both fence LODs, test outer boundary facing each side, exit and re-enter, run at ropes, whip opponent across both axes, rebound both directions, climb and dive from all corners, inspect camera near fence. Do not enable 150% or 200% for routine play until stage/floor alignment is verified. Send screenshots and a 2 MiB RAM dump if invisible walls, floor gaps, camera clipping or failed interactions remain.

## V6 follow-up: 200% fence guard correction
Only three 200% fence wrapper branch immediates were corrected (80048F30 FFF0, 80048F4C FFE9, 80048F5C FFE5) to reach the 200% V1 epilogue 80048EF4. Nine offline fence/cage/null/malformed/other-ID tests passed. The 125%, 150% and original restoration entries are unchanged. This is not gameplay confirmation.
