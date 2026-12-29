# Build 172 — shared authored root coordinates for linked PMC preview

## Reproduction and evidence

The two user-supplied Sting screenshots on 29 December demonstrate separation of paired actors, but do not identify the selected record or exact tick. Build 171 independently subtracts *each* clip's initial root; the default automatic companion is also displaced 750 scene units on Z and rotated 180 degrees. That is a useful roster layout, not a coordinate system for paired clips. Both original revisions (private research archive, SHA-256 checked) contain matching relative authored XYZ tracks for the linked Sting holds. No game asset or extracted proprietary animation stream is committed.

| Routine or evidence | USA retail | July prototype |
|---|---|---|
| Default root key accessor (Q12 X/Z 3686, Y 3800) | 80054cb0 | 80057cb0 |
| Root interpolation | 80044ba8 | 80047f68 |
| Render root path | 80044f30 | 800482f0 |
| Root mirror block (actor +51 bit 0) | 80044f38–80044f58 | 800482f8–80048318 |
| Contact coordinate helper | 800439a4 | 80046d64 |
| Root orientation accessor | 80054e2c | 80057e2c |
| Rotation transform called by contact helper | 80045a4c | 80048df4 |
| GAME contact helper calls | 800b8e94, 800b8f3c | 800bc1ac, 800bc254 |
| GAME linked actor X/Z difference | 800b8fcc/800b8fd4 | 800bc2e4/800bc2ec |

The executable takes the sampled root, conditionally negates its X halfword, then applies actor/world transform and vertical correction. GAME calls the contact helper for two root/orientation samples and subtracts X/Z against linked actor coordinates. Thus contact placement is not simply a universal 180-degree turn or static world gap. The complete dynamic world transform, correction and state dispatch are **not** reproduced in the preview.

The new default paired inspection subtracts one shared origin (attacker first scaled key) from both scaled Q12 root tracks, keeps their authored orientation (no extra yaw), and mirrors both tracks together when the primary mirror is enabled. Eligibility requires matched native root and rotation anchors, a native wrestler bank, unique same-bank +14 response with victim flag and matching nonzero PCH action class. Special stateful IDs 45 and 124 retail / 118 July are excluded. No label- or wrestler-specific placement overrides. Same native 30 Hz timeline, manual delay if selected; shorter clip holds its final sample. The automatic first companion and simple Compare pair use this mode; other slots, manual clips, unsupported banks, external and standalone playback retain prior behavior. Character scene > Align first paired response (authored XYZ) can restore the previous independent layout. Root travel is applied to an eligible pair even with the standalone travel option off; independent slot XYZ/yaw/mirror are bypassed only for that first linked response.

F8 reports native anchors, whether the last draw actually used the common frame, primary/response ID, local tick, sampled XYZ and applied yaw. This is an authored-coordinate preview rather than a simulation of gameplay contact.

## Real-data regression

The portable read-only `native-cpp/pmc_pair_audit.cpp` accepts the user's original DATA.BIG, MOTEX.BIG and executable. It validates shared-coordinate differences and assembled mesh topology at first, middle and last scene ticks, normal and mirrored. 1,246 retail pairs (14,952 sampled meshes) and 1,250 July pairs (15,000 meshes) pass. Nine named reference cases per revision were also checked. Nearest vertex distance (native model units) is a geometry sanity check, not a proof of collision, intended contact or release.

| Retail clip pair | July IDs | Retail IDs | Durations (ticks) | Old automatic grid → shared-frame closest vertices at tick 50 |
|---|---|---|---|---|
| Sting LEGLOKI | 329/330 | 335/336 | 222/221 | 497.08 → 3.00 |
| Sting LEGLOKS | 362/363 | 368/369 | 210/195 | 373.64 → 4.90 |
| Sting MLTDWN | 217/218 | 223/224 | 138/119 | 484.56 → 3.32 |
| Hogan PWRSLAM | 231/232 | 237/238 | 105/83 | 412.97 → 1.41 |
| Goldberg PWRSLAM | 216/215 | 222/221 | 207/164 | 522.34 → 5.20 |
| Scott Hall PWRBOMB | 219/220 | 225/226 | 118/118 | 414.07 → 4.58 |
| Kevin Nash PWRBOMB | 226/225 | 232/231 | 105/101 | 330.55 → 3.61 |
| DDP DIAMCUT | 196/195 | 202/201 | 61/65 | 283.42 → 6.16 |
| Rey HURAA | 214/213 | 220/219 | 61/61 | 290.23 → 126.92 |

July produces the same figures for the first eight rows; Rey differs with its revision's model (278.69 → 118.40). Some late samples still separate, e.g. Hall tick 100; that may be a release or timing effect, not evidence to force contact. No automatic delay, time stretch, universal offset, loop or release is inferred from mesh proximity.

Six portable tests pass; both original whole archive audits pass. `tools/verify_pmc_pair_root.py` exercises all 256 actor flag bytes and seven signed X values, 1,792 native instruction fixtures per revision, checking Y/Z unchanged. Existing `verify_pmc_matrices.py` also passes per revision: 2,000 root key and 1,000 Q12 blend vectors, 2,400 mirror rotation vectors, 1,000 local and 1,000 root matrices, 1,000 interpolation vectors and 4,096 trig entries.

## Outstanding

Native automatic mirror dispatch and contact equations are partially traced, but the exact dynamic actor facing, response-start tick, submission repeat region, release selection, interruptions and chained move transitions require further state-machine tracing/runtime confirmation. Build 171 hold and ability evidence remains intact. The +CE countdown of 5 is not a verified visual five-frame delay. This build does not claim complete gameplay emulation or runtime visual parity; no full PS1 emulator capture or interactive Windows rendering was available for this audit.
