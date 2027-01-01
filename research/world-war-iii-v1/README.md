# World War III Three Ring Modifier V1 — visual experiment (WIP)

**Historical update (2027-01-01):** the owner subsequently reported partial 100% V1 gameplay success, but the middle ring appeared on the wrong side. See [WW3 V2](../world-war-iii-v2/README.md) for corrected offsets, screenshot and current verification status. The text below preserves the original pre-test V1 record.

2027-01-01 · WCW Mayhem PS1 USA retail SLUS-00963 · GameShark only

This is a new, independent experimental RAM modification, not a replacement for Ring Size Modifier V1–V7. The previous 125% weapon-placement result remains user-confirmed; **none of the three-ring groups has been tested in a running game**. Native instruction wrappers and their layout calculations were executed offline with stubbed allocator/asset-loader/rope setup; neither GPU rendering nor native allocation, texture residency, match reload, nor gameplay was validated.

## Layout and installation

The entrance is at positive Z. Ring 1 stays at its original (0,0) location to retain its existing collision reference. Ring 2 is offset **positively along X by half the logical apron width**, and Ring 3 returns to X=0. Numbering proceeds longitudinally away from the entrance (negative Z), not across X.

```text
        ENTRANCE / TITANTRON (+Z)
                Ring 1 [0,0]
                    ↓ 384 gap
                      Ring 2 [+A,-P]
                    ↓ 384 gap
                Ring 3 [0,-2P]
                      (-Z)
```

A = 952 × scale, P = 2A + 384. The gap is between logical apron edges; actual mesh bounds are a few units inside the logical apron, so actual visual gaps are slightly larger. All heights, wrestler dimensions, movement/animation speed and relative rope/post geometry are unchanged.

| Preset | Apron half-width A | Ring 1 X/Z | Ring 2 X/Z | Ring 3 X/Z | Total logical apron span Z |
|---|---:|---|---|---|---:|
| 100% | 952 | 0 / 0 | 952 / −2288 | 0 / −4576 | 6480 |
| 125% | 1190 | 0 / 0 | 1190 / −2764 | 0 / −5528 | 7908 |
| 150% | 1428 | 0 / 0 | 1428 / −3240 | 0 / −6480 | 9336 |
| 200% | 1904 | 0 / 0 | 1904 / −4192 | 0 / −8384 | 12192 |

Select **World War III** in a normal singles match, not a cage/backstage mode. Start with stock 100% to isolate the new code, or the previously working 125% V1–V7 baseline for the next test. At 100% disable all older size modifiers. At 125/150/200% keep matching V1 visual, V5 fence visual, V6 arena world visual (and the existing same-scale gameplay entries if desired); the new rings call V1's installed model scaler. Do not mix percentages, enable optional cage codes, change presets mid-match or load a previously constructed match save state. CPU interpreter recommended for initial testing. Enable before a fresh match. Use separate cheat entries and do not attempt ordinary gameplay in rings 2/3.

| Size | 1 — Ring instances | 2 — World extension | 3 — Static ropes (separate experiment) |
|---|---|---|---|
| 100% | [Code](GS_100_Ring_Instances_Experimental.txt) | [Code](GS_100_World_Extension_Experimental.txt) | [Code](GS_100_Static_Ropes_Experimental.txt) |
| 125% | [Code](GS_125_Ring_Instances_Experimental.txt) | [Code](GS_125_World_Extension_Experimental.txt) | [Code](GS_125_Static_Ropes_Experimental.txt) |
| 150% | [Code](GS_150_Ring_Instances_Experimental.txt) | [Code](GS_150_World_Extension_Experimental.txt) | [Code](GS_150_Static_Ropes_Experimental.txt) |
| 200% | [Code](GS_200_Ring_Instances_Experimental.txt) | [Code](GS_200_World_Extension_Experimental.txt) | [Code](GS_200_Static_Ropes_Experimental.txt) |
| Restore retail instructions | [Restore](GS_Restore_Ring_Instances.txt) | [Restore](GS_Restore_World_Extension.txt) | [Restore](GS_Restore_Static_Ropes.txt) |

Test **1+2 first** (mats/posts only). Check camera angles and match stability, then restart with the same pair and add 3 to render static extra ropes. If there is a crash, freeze, flicker, corrupted textures or missing scene, disable all three and cold boot; report the exact group(s), event and scale. Extra rings require more PS1 RAM and GPU packet space. Group 3 alone duplicates ropes without mats and is not a complete scene. Each group has its own exact restoration file: disable the corresponding modification first, restore hooks before reclaimed code, then cold boot. Restoring WW3 alone retains the previous ring-size configuration; full stock 100% also requires disabling/restoring V1–V7. Do **not** assume that writing original instructions into a live match deletes already allocated objects.

## Retail provenance and native trace

Original private Drive executable/overlays were retrieved and SHA-256 verified; the original MOTEX.BIG and user-supplied linkinfo.pln scratch copies match earlier documented retail hashes.

- SLUS_009.63: 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR: 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR: d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426
- MOTEX.BIG: 64d7896c54cb6b1ef127b4620d503965644a65ec164986d43a9671c80af4c047
- linkinfo.pln (6550 bytes): ff0af581e0bfb67b2fa562b7a54a8dd7140d5306d3757ca46000154a0048f492

The resident scene constructor at 8001CFA0 reads event selector 8009C47B. Tables at 80089AE4/80089B14 map index 13 (0D) to floor 90 (ww3b.p3o), high stage 112 (ww3h.p3o; low stage 111). Linkinfo's 12-byte registry confirms 145 ww3fx, 139/140 fence, 170 arena, 171–174 tbuckle4..1, 176 ringhigh and 177 ring. The common ring/post objects are type 1; procedural ropes are type 6. No new overlay writes.

### Native object ownership

- 800138D8 calls 80043640 with capacity 800 pointers; 80043640 allocates/zeros 800 × 4 bytes and stores list base at 800A2584, capacity at 800A2580. 800440F8 allocates an object, clears it, turns visibility on and appends at the first null list entry; there is no allocator-side capacity guard. Normal ring/post allocation size is 176 bytes. Rope objects are 500 bytes.
- 8004BDC0 resolves a1 × 12 through the registry pointer 800A4DA0, obtains model data via 80073AF8 for the normal path, binds texture references to the entity, and returns model pointer in v0. 80044758 attaches the model at entity +16. 8004449C/80044284 handle model/texture and entity-owned buffer cleanup; sharing the same model pointer across entities is unsafe.
- 800443BC iterates visible entities and calls 80043F50 at 8004440C. Type 1 dispatch runs 80044C50 then 80045BEC. 80044C50 reads entity X (short +0), Y (+2), Z (+4) relative to camera position when building the transform. 80048100 and related routines write coordinates and ordering links into model-owned GPU packet regions, e.g. swc2 at 800481A0/C0/C4 and ordering link at 80048208. Do not merely replay the same model pointer at three transforms: packet coordinates/order links would be shared.
- Group 1 hooks 8001D20C and 8001DA3C after native model loading, repeats the original attachment store, gates on event 0D and creates two additional native objects. Mat ID is inferred from the 51/153 vertex counts; corner ID is the native table entry at s2 (171–174). Both additional models load separately via the normal loader, or the existing V1 trampoline 80048DE0 for enlarged presets. The ring-canvas override at 8008B338 is still active during ring construction. Each clone has its own model/texture ownership, normal shared light/camera pointers, RGB96; mat uses render flag 3, as original. The stock ring and four stock corner pointers are unchanged.
- Additional models require approximately 48–69 KB of original model-file bytes alone (depending on LOD), plus loader/texture/allocator overhead. A full three-ring scene adds 10 type-1 objects and, optionally, 24 type-6 objects; allocator headroom/VRAM texture caching and native object list occupancy have not been measured. A low-memory failure may trap at the original allocator's break instruction. No claim of safe runtime capacity follows merely from the nominal pointer-list size.

### World extension and stage

Group 2 hooks post-loader attachments 8001D2D0 (crowd), 8001D6F8 (floor), and 8001D98C (fence). It only changes WW3 event 0D and accepts the exact relevant vertex counts 84/180/186/342, magic 0163, one native group, offset/count/next-section bounds. Cage model (120 vertices) is not transformed. At matching enlarged presets it operates **after** the V5/V6 scaling. For every accepted vertex, retain Y and all other bytes; if X > 600 × scale, add A to X; if Z < 0, subtract 2P from Z. This preserves the entrance opening width while extending the positive X side and far end of the main enclosure. The matching crowd, floor and barricades receive a consistent transform. This is a coarse piecewise mesh stretch, not a rebuilt arena with repeated crowd sections; elongated texture spans, discontinuities at independently modeled seams and visual clipping require live checking.

Because Ring 1 and the entrance end remain at their original coordinates, the stage/ramp/TitanTron stay on the +Z end (the existing V6 world scale continues to resize them at non-stock sizes). There is deliberately no extra stage translation or widening of the entrance ramp; original WW3 high stage Z=2036..4482, low Z=2036..4464, FX Z=3194..3951. Moving stage independently would break its ramp/rail alignment. The world gets enough length for 3 logical aprons and two gaps instead of multiplying every mesh and wrestler coordinate by three. Stage FX, TitanTron video placement, far crowd, camera clipping, ring steps and entrance routing have not been independently verified.

### Static rope experiment

The native constructor 8001F244 creates 12 ropes, and 8001F3EC..8001F528 generates nine centerline points per rope. The call 8001F530 -> 8001EE14 builds ribbon points; native renderer 80046228 projects 18 vertices at entity +308 and reads the per-rope packet buffer pointer +492. It ignores the entity's ordinary X/Z translation during the ribbon projection.

Group 3 hooks the 8001F530 call, invokes the original ribbon builder first, then allocates two independent 500-byte objects per original rope, copies only the first 488 bytes, and calls native 8004F9E0 to allocate/initialize a separate 1072-byte double-buffered packet region and assign the shared light pointer. The native +496 index/orientation word is copied; all nine centerline and 18 ribbon X/Z positions are translated to the new rings while Y stays intact. The stock pointer table remains untouched. The duplicates have no dynamic bounce callback or collision; they may not receive normal visibility/state changes. A live test must establish appearance, rope colour, packet lifetime and cleanup. Estimated additional rope allocations: 24 × (500 + 1072) = 37,728 bytes before overhead.

## Exact code and verification

| Group | Retail hook word(s) | Candidate reclaimed range (inclusive written words) | Halfword writes |
|---|---|---|---:|
| Ring instances | 8001D20C, 8001DA3C = 0C0111D6 | 8004E6F4–8004E7F8 | 136 |
| World extension | 8001D2D0, 8001D6F8, 8001D98C = 0C0111D6 | 8005E2A8–8005E390 | 124 |
| Static ropes | 8001F530 = 0C007B85 | 80068BD4–80068CEC | 144 |

The three reclaimed original routines are candidate-unused native code, not guaranteed free space. Static scanning of all three retail binaries found no external direct jumps, branches, aligned pointer literals or nearby LUI+ADDIU/ORI references into the complete candidate functions. Indirect/computed targets and runtime hooks cannot be ruled out. Existing V1–V7 address audits showed no overlaps. Avoid other patches that occupy these candidate areas. Only GameShark address/value writes, original halfword audit, authored assembly and geometry summaries are distributed; no PPF, original executable or models.

[Exact halfword audit including original instructions](Address_Audit.csv) · [Geometry bounds](Geometry_Audit.csv) · [Verification](Verification.txt)

## Next stage: independent collision and gameplay

Rings 2/3 are not playable. The game has one logical ring, four corner anchors, 12 rope state objects, existing apron/ringside rectangles and one camera focus system. No collision regions, run/whip/rebound, climbing/diving, exits/re-entry, weapon spawns, cage logic, or AI changes are made for WW3. The V1–V7 gameplay codes still describe one ring around the origin. The outer arena limits are not expanded yet. After the user confirms the visual instance and reload tests, trace a ring-ID selector and per-ring transforms for the collision/interaction calculations, with independent rope state, turnbuckle anchors and ring-to-ring transitions. The later 60-wrestler goal requires separate roster, object/memory, renderer, AI and match-rule capacity work. Do not conflate 3 rendered rings with a playable World War III match.
