## 2027-01-02 — World War 3/III Gameplay V20 (memory and immediate match-exit diagnostic)

**Owner-confirmed V19 result:** Ernest Miller, Juventud Guerrera, Lex Luger and Sgt. Buddy Lee Parker render with the three rings, then return instantly to the main menu before movement or timer countdown. This differs from the previous pre-entrance crashes. They rank highest in the offline model + shared-animation memory estimate; the actual runtime failure remains unconfirmed.

V20 retains V19 Tight Complete, all existing gameplay fixes and intentional memory-saving exclusions. It does not disable further features or force a match to continue. It records main-heap free bytes, largest contiguous block, native termination reason and exit flag at pre-gameplay, first failed allocation and pre-cleanup. No CAM HUD. The retail code contains a native exit path if task 22 is missing; this is a candidate, not an established cause.

| Code | Link |
|---|---|
| V20 Complete (recommended diagnostic) | [Complete](research/world-war-iii-gameplay-v20/GS_100_Complete_WW3_V20_Memory_Diagnostic.txt) |
| V20 additional only (with V19 Tight Complete) | [Additional](research/world-war-iii-gameplay-v20/GS_V20_Memory_Diagnostic.txt) |
| Rollback to V19 | [Rollback](research/world-war-iii-gameplay-v20/GS_Rollback_WW3_V20_to_V19.txt) |
| Restore stock | [Restore](research/world-war-iii-gameplay-v20/GS_Restore_Stock_WW3_V20.txt) |

Cold boot and test the same lineup, one Complete only. On immediate menu return or crash, export raw DuckStation RAM before starting another match. New records: 8006365C–800636BB; previous failure log: 80059C60–80059C87. 612 isolated hook/event/heap fixtures plus 12 corruption/latch/success fixtures and two private RAM heap replays passed; gameplay not yet tested. [Native trace, field map and verification](research/world-war-iii-gameplay-v20/README.md).

## 2027-01-02 — World War 3/III Gameplay V19 (partial four-wrestler loading; lineup-dependent)

**Owner correction (latest gameplay test):** V19 Tight Complete works with some four-wrestler combinations at 100%, but still crashes with others. The earlier successful test is valid for that lineup only, not a general four-wrestler fix. Different wrestler models, costumes, texture allocations and associated asset residency are plausible contributors; they have not yet been traced or measured by lineup. A simpler visible costume does not necessarily use less memory (texture dimensions, bit depth, palettes and native allocation layout matter). Capture failed and successful lineup details, RAM dumps and CPU PC/EPC to identify the next failure.

**Runtime crash-dump evidence:** V18 music suppression and entrance skipping work, but four distinct wrestlers still crash. The native diagnostic captured a 10,744-byte main-heap allocation named `speech` at 80034FA8. The dump has eight valid free blocks totalling 17,432 bytes, largest 4,216 bytes. This confirms the contiguous allocation cannot fit despite sufficient total free memory; a specific CPU exception PC is not available. The speech initializer executes before the previous entrance-skip gate.

V19 bypasses the failed bulk speech allocation and subsequent per-wrestler name loads, keeping the native cleanup, existing V18 Tight C setup, the shared audio workspace, event.dat and all three rings. Voice playback relying on the omitted speech banks is intentionally unavailable. Four-wrestler loading is only partially user-confirmed; other combinations still crash. General sound and comprehensive match regressions remain to be tested.

| GameShark 100% | Code |
|---|---|
| V19 Tight Complete (partial success / experimental) | [Complete](research/world-war-iii-gameplay-v19/GS_100_Complete_WW3_V19_Tight_No_Preloaded_Speech.txt) |
| V19 additional only (with V18 Tight C) | [Additional](research/world-war-iii-gameplay-v19/GS_V19_No_Preloaded_Speech.txt) |
| Rollback to V18 | [Rollback](research/world-war-iii-gameplay-v19/GS_Rollback_WW3_V19_to_V18.txt) |
| Restore original retail | [Restore](research/world-war-iii-gameplay-v19/GS_Restore_Stock_WW3_V19.txt) |

160 native initializer/no-load fixtures and two stale-name cleanup cases passed offline. Prior guards and addresses retained. [Detailed runtime evidence, native trace and verification](research/world-war-iii-gameplay-v19/README.md). Use only one Complete on a cold boot; if failure persists, capture the next RAM dump.

## 2027-01-02 — World War 3/III Gameplay V18 (entrance music and sequence diagnostics)

**Owner test:** V17 Tight with weapons and backstage disabled still crashes with four different wrestlers. Native playback stops the previous stream before loading the next; entrance themes and speech use the same persistent stream workspace. The earlier two-wrestler capture identifies 59,776 requested bytes for that workspace, retained even when no song is active. V18 does not free it, since speech uses it too.

| 100% GameShark test | Additional with V17 Tight | Complete (includes V17 Tight) |
|---|---|---|
| A — Disable entrance music | [Code](research/world-war-iii-gameplay-v18/GS_V18_A_No_Entrance_Music.txt) | [Complete](research/world-war-iii-gameplay-v18/GS_100_Complete_WW3_V18_Tight_A_No_Entrance_Music.txt) |
| B — Skip entrances via native bypass | [Code](research/world-war-iii-gameplay-v18/GS_V18_B_Skip_Entrances.txt) | [Complete](research/world-war-iii-gameplay-v18/GS_100_Complete_WW3_V18_Tight_B_Skip_Entrances.txt) |
| C — Both | [Code](research/world-war-iii-gameplay-v18/GS_V18_C_Both.txt) | [Complete](research/world-war-iii-gameplay-v18/GS_100_Complete_WW3_V18_Tight_C_Both.txt) |

[Rollback V17](research/world-war-iii-gameplay-v18/GS_Rollback_WW3_V18_to_V17.txt) · [Stock restoration](research/world-war-iii-gameplay-v18/GS_Restore_Stock_WW3_V18.txt) · [Technical research, individual restores and RAM diagnostic](research/world-war-iii-gameplay-v18/README.md).

Offline validated (162 music callsite tests, 512 native skip branch pairs and four stop-state tests), not gameplay-confirmed. Test A and B separately on cold boot with the same four wrestlers; if failure persists, capture raw RAM and CPU PC/EPC. No actual RAM savings or successful four-wrestler match claimed. Both keep the V14 allocator diagnostic. The native setup precedes the skip gate, so a pre-entrance failure can occur before either correction takes effect.

## 2027-01-01 — World War 3/III Gameplay V17 (optional weapons and backstage allocation removal)

**Owner-confirmed V16:** Triangle matches load and all three ring canvases/aprons, ropes and turnbuckles render correctly. Four wrestlers still crash before entrances; precise capacity preset(s) tested were not unambiguously specified. V17 uses the original native no-weapon path and an existing absent-backstage constructor path, plus an entry gate to prevent accessing the unloaded room. The earlier RAM capture proves that a hidden backstage room already consumes 22,229 requested payload bytes; four weapon objects use 7,204 bytes. Combined estimated additional saving is **29,433 system RAM bytes** (room/prop dependent). No change to three-ring layout, ramp/stage, wrestler textures, music, animations, or movement speeds.

| 100% GameShark preset | Code | Restore |
|---|---|---|
| A — No Weapons (add to V16) | [Code](research/world-war-iii-gameplay-v17/GS_V17_A_No_Weapons.txt) | [Restore](research/world-war-iii-gameplay-v17/GS_Restore_V17_A_No_Weapons.txt) |
| B — No Backstage (add to V16) | [Code](research/world-war-iii-gameplay-v17/GS_V17_B_No_Backstage.txt) | [Restore](research/world-war-iii-gameplay-v17/GS_Restore_V17_B_No_Backstage.txt) |
| C — Both (add to V16) | [Code](research/world-war-iii-gameplay-v17/GS_V17_C_No_Weapons_or_Backstage.txt) | [Restore](research/world-war-iii-gameplay-v17/GS_Restore_V17_C_No_Weapons_or_Backstage.txt) |
| V17 Full Capacity Complete (includes C) | [Complete](research/world-war-iii-gameplay-v17/GS_100_Complete_WW3_V17_Full_Capacity.txt) | [Rollback to V16](research/world-war-iii-gameplay-v17/GS_Rollback_WW3_V17_to_V16.txt) |
| V17 Tight Capacity Complete (includes C) | [Complete](research/world-war-iii-gameplay-v17/GS_100_Complete_WW3_V17_Tight_Capacity.txt) | [Rollback to V16](research/world-war-iii-gameplay-v17/GS_Rollback_WW3_V17_to_V16.txt) |
| Stock | — | [Restore](research/world-war-iii-gameplay-v17/GS_Restore_Stock_WW3_V17.txt) |

**Offline validated, gameplay untested.** Full/Tight combined estimated savings vs V13: 63,883 / 69,067 bytes respectively; vs working V14 Reduced: 26,155 / 31,339 bytes. Only use one Complete per cold boot; or V16 Complete plus one A/B/C isolation entry. Weapon use and backstage access are intentionally unavailable when their respective code is enabled. Entrance ramp remains native. Start with Full and four distinct wrestlers, then Tight if needed. [Detailed research, exact addresses, tests and limitations](research/world-war-iii-gameplay-v17/README.md).

## 2027-01-01 — World War 3/III Gameplay V16 (shared ring and turnbuckle geometry, experimental)

V16 extends V15 shared rope geometry to the mats/aprons and turnbuckles. The earlier RAM capture verifies identical immutable model prefixes within all five triples and shared VRAM texture references. Each extra mat/post retains an independent scene object and two writable GPU packet banks, while sharing only its corresponding original geometry. Native cleanup releases each packet allocation and frees the shared source model once, rather than duplicating the entire model. The measured model-allocation payload saving is **11,602 bytes** beyond V15 (excluding metadata/alignment). All visible ropes, ring placement, V13 gameplay, V14 allocator diagnostics and no CAM HUD are retained.

| 100% GameShark preset | Estimated payload saving vs V13 | Code |
|---|---:|---|
| V16 Full Capacity (ten rope slots per bank) | 34,450 bytes | [Complete](research/world-war-iii-gameplay-v16/GS_100_Complete_WW3_V16_Full_Capacity.txt) |
| V16 Tight Capacity (eight rope slots) | 39,634 bytes | [Complete](research/world-war-iii-gameplay-v16/GS_100_Complete_WW3_V16_Tight_Capacity.txt) |
| Rollback to V15 Full | — | [Rollback](research/world-war-iii-gameplay-v16/GS_Rollback_WW3_V16_to_V15_Full.txt) |
| Rollback to V15 Tight | — | [Rollback](research/world-war-iii-gameplay-v16/GS_Rollback_WW3_V16_to_V15_Tight.txt) |
| Stock | — | [Restore](research/world-war-iii-gameplay-v16/GS_Restore_Stock_WW3_V16.txt) |

**Offline validated, not gameplay-confirmed.** Compared to the owner-confirmed V14 Reduced, V16 Full is estimated to add 3,278 payload bytes and Tight to save 1,906 bytes while retaining the extra ropes. Start with Full, then Tight if necessary, one Complete per cold boot; retest the same four distinct wrestlers. Actual allocator headroom, full GPU rendering and multiplayer entrances remain unverified. [Detailed research, tests and limitations](research/world-war-iii-gameplay-v16/README.md).

## 2027-01-01 — World War 3/III Gameplay V15 (compact shared rope renderer, experimental)

**Owner-confirmed V14 Reduced Memory:** the four-different-wrestler test loads with the 24 extra static rope objects omitted. The earlier RAM capture confirms the three corresponding mats and four turnbuckle sets reference identical VRAM texture-page/CLUT values in both GPU packet banks. Their separate model allocations consume system RAM instead. V15 restores all 36 visual ropes by rendering the 12 original rope objects at additional ring offsets with static geometry snapshots and independent persistent double-buffered packet ranges. The 352-byte unused rope packet prefix is removed; no duplicate persistent rope entities or per-clone allocations. Original colours, eight active segments, horizontal positions, rope heights and V13 gameplay are preserved.

| 100% preset | Rope payload bytes | Code |
|---|---:|---|
| V15 Full Capacity (ten packet slots per bank) | 33,744 | [Complete](research/world-war-iii-gameplay-v15/GS_100_Complete_WW3_V15_Full_Capacity.txt) |
| V15 Tight Capacity (eight slots; experimental) | 28,560 | [Complete](research/world-war-iii-gameplay-v15/GS_100_Complete_WW3_V15_Tight_Capacity.txt) |
| Restore V14 Reduced | — | [Rollback](research/world-war-iii-gameplay-v15/GS_Rollback_WW3_V15_to_V14_Reduced.txt) |
| Stock | — | [Restore](research/world-war-iii-gameplay-v15/GS_Restore_Stock_WW3_V15.txt) |

V13 rope payload was 56,592 bytes; V14 Reduced 18,864. V15 saves 40–50% versus V13, but still adds memory compared with the working reduced variant. Both retain V14 allocator diagnostics, no CAM HUD. **77,764 native packet byte/offset comparisons passed**, plus draw argument and geometry tests; full GPU rendering and multiplayer gameplay remain unverified. Use Full first, then Tight if needed, one complete cheat per cold boot. [Research and evidence](research/world-war-iii-gameplay-v15/README.md).

## 2027-01-01 — World War 3/III Gameplay V14 (multiplayer allocator diagnostic, experimental)

**Owner-confirmed V13 No CAM HUD:** singles and Ring 3 rope exits work. Practice difficulty intentionally suppresses CPU attacks; Easy, Medium and Hard do not. Handicap, Triangle, Four Way Dance, Battle Royal and Tag Team crash before entrances with distinct wrestlers. Four duplicated Goldbergs and Bam Bam Bigelows load, whereas four distinct wrestlers sharing native entrance theme #22 (Eddy Guerrero, Juventud Guerrera, La Parka, Psychosis) crash. This points toward asset memory pressure, not uniquely entrance music; allocation failure is not yet confirmed.

| 100% GameShark preset | Code |
|---|---|
| V13 Complete without CAM HUD (working singles) | [Code](research/world-war-iii-gameplay-v13/GS_100_Complete_WW3_V13_No_CAM_HUD.txt) |
| V14 complete allocator diagnostic | [Code](research/world-war-iii-gameplay-v14/GS_100_Complete_WW3_V14_Allocator_Diagnostic.txt) |
| V14 complete low-memory isolation (no extra static ropes) | [Code](research/world-war-iii-gameplay-v14/GS_100_Complete_WW3_V14_No_Extra_Ropes_Diagnostic.txt) |
| Stock restoration | [Restore](research/world-war-iii-gameplay-v14/GS_Restore_Stock_WW3_V14.txt) |

Use one complete preset at a time on a cold boot. Earlier successful two-person RAM dump: 65,800 free bytes, largest free block 42,112 bytes, 144/800 scene objects occupied. V14 logs the first failed WW3 allocator request at 80059C60–80059C87. The low-memory isolation preset omits the 24 extra static rope objects and packet buffers (37,728 requested payload bytes saved). **1,024 isolated branch/load cases passed; neither V14 preset is gameplay-confirmed.** [Research, field map and rollback](research/world-war-iii-gameplay-v14/README.md).

## 2027-01-01 — World War 3/III Gameplay V13 (100% — ring 3 rope exit and CPU floor routing, experimental)

**Owner V12 test:** long-distance CPU pursuit still loops, sometimes walking instead of running and following inefficient routes. CPU still fails to resume normal attacks. Ring 3 left/right rope exits can incorrectly trigger turnbuckle climbing. The optional V12 diagnostic was not enabled. V13 extends the V11 corner correction to ring 3, fixes target-relative CPU apron/canvas approach and adds a coarse route table covering all three apron obstacles. It preserves native movement speeds and camera. Global attack idle remains under investigation; no forced attack or aggression change.

| GameShark preset | Writes | Code |
|---|---:|---|
| Complete V13 | 3,639 | [Code](research/world-war-iii-gameplay-v13/GS_100_Complete_WW3_V13.txt) |
| Complete V13 Corner Only (isolation) | 3,115 | [Code](research/world-war-iii-gameplay-v13/GS_100_Complete_WW3_V13_Corner_Only.txt) |
| Complete V13 Diagnostic (includes V12 RAM trace) | 3,849 | [Code](research/world-war-iii-gameplay-v13/GS_100_Complete_WW3_V13_Diagnostic.txt) |
| Stock restoration | 3,919 | [Restore](research/world-war-iii-gameplay-v13/GS_Restore_Stock_WW3_V13.txt) |
| V13 rollback to V12 | 526 | [Restore](research/world-war-iii-gameplay-v13/GS_Rollback_WW3_V13_to_V12.txt) |

Use only one complete preset, fresh boot, USA retail 100%, World War III singles. The two V11/V12 corner halfwords are intentional replacements, not additive duplicates. **17,097 isolated MIPS assertions passed** including reproduction of false climb (state 43) and corrected rope exit (state 45), translated target approach and all 400 floor-cell pair routing decisions. Prior suites rerun; full gameplay remains untested. If idle persists, use Diagnostic and capture RAM 80048F00–80048F77. [Research, independent codes, diagnostic instructions](research/world-war-iii-gameplay-v13/README.md) · [Exact address audit](research/world-war-iii-gameplay-v13/Address_Audit.csv).

## 2027-01-01 — World War 3/III Gameplay V12 (100% — CPU apron routing and attack-idle diagnostics, experimental)

**Gameplay confirmed:** V11 fixes ring 2's rope-midpoint exit. The owner reports the CPU occasionally loops entering/exiting ring 2 until the human approaches, and sometimes stops attacking after following the human in **all three rings**. V12 localizes CPU apron-side eligibility and facing, distinguishes two wrestlers in different rings for pursuit, and routes additional native transition-facing calls through the existing ring-local helpers. It preserves the exact V11 Complete stack, including V8 camera and V9 exits. The all-ring attack-idle cause remains unproven; the separate diagnostic captures native attack decisions and input dispatch without changing aggression.

| 100% GameShark preset | Code | Restoration |
|---|---|---|
| Complete V12 (3,115 writes; use alone) | [Complete](research/world-war-iii-gameplay-v12/GS_100_Complete_WW3_V12.txt) | [Stock](research/world-war-iii-gameplay-v12/GS_Restore_Stock_WW3_V12.txt) |
| Additional only (230 writes; add to V11 Complete instead) | [Additional](research/world-war-iii-gameplay-v12/GS_100_WW3_V12_Additional.txt) | [Rollback V11](research/world-war-iii-gameplay-v12/GS_Rollback_WW3_V12_to_V11.txt) |
| Apron Routing (220 writes) | [Code](research/world-war-iii-gameplay-v12/GS_100_WW3_V12_Apron_Routing.txt) | [Undo](research/world-war-iii-gameplay-v12/GS_Restore_WW3_V12_Apron_Routing.txt) |
| Transition Facing (10 writes) | [Code](research/world-war-iii-gameplay-v12/GS_100_WW3_V12_Transition_Facing.txt) | [Undo](research/world-war-iii-gameplay-v12/GS_Restore_WW3_V12_Transition_Facing.txt) |
| Optional AI memory diagnostics (210 writes, NOT in Complete) | [Code](research/world-war-iii-gameplay-v12/GS_100_WW3_V12_AI_Diagnostic.txt) | [Undo](research/world-war-iii-gameplay-v12/GS_Restore_WW3_V12_AI_Diagnostic.txt) |

**20,441 isolated MIPS assertions passed**, plus prior V11 (42,707) and V10 (10,005). No full match or CPU behavior has been gameplay-tested with V12. Start with only V12 Complete on a cold boot, at 100% in World War III singles. If CPU idle persists, use the separate diagnostic and inspect RAM 80048F00–80048F77. [Native trace, test instructions, and diagnostic field map](research/world-war-iii-gameplay-v12/README.md) · [Exact halfword audit](research/world-war-iii-gameplay-v12/Address_Audit.csv).

**Subsequent owner V12 test:** long-distance pursuit looping and attack-idle persist; ring 3 left/right rope exits can falsely trigger climbs. See V13 above.

## 2027-01-01 — World War 3/III Gameplay V11 (100% — ring 2 rope-exit correction, experimental)

The owner reported that trying to leave ring 2 from the middle of the ropes instead warped the wrestler into a turnbuckle climb. This symptom was confirmed for **ring 2 only**. Native investigation reproduced state 43 (turnbuckle climb) instead of state 45 (normal rope exit): the corner flag was being set from world instead of ring-local coordinates, and the corner gate takes priority over the rope exit. V11 corrects the ring 2 flag producer and rejects stale corner flags at dispatch. V10 Complete is retained verbatim; no camera or other ring exit changes.

| 100% GameShark preset | Code | Restoration |
|---|---|---|
| Complete V11 (2,885 writes; use alone) | [Complete](research/world-war-iii-gameplay-v11/GS_100_Complete_WW3_V11.txt) | [Stock](research/world-war-iii-gameplay-v11/GS_Restore_Stock_WW3_V11.txt) |
| Additional only (110 writes; add to V10 Complete instead) | [Additional](research/world-war-iii-gameplay-v11/GS_100_WW3_V11_Additional.txt) | [Rollback to V10](research/world-war-iii-gameplay-v11/GS_Rollback_WW3_V11_to_V10.txt) |
| Corner Flag (36 writes) | [Code](research/world-war-iii-gameplay-v11/GS_100_WW3_V11_Corner_Flag.txt) | [Undo](research/world-war-iii-gameplay-v11/GS_Restore_WW3_V11_Corner_Flag.txt) |
| Corner Dispatch (74 writes) | [Code](research/world-war-iii-gameplay-v11/GS_100_WW3_V11_Corner_Dispatch.txt) | [Undo](research/world-war-iii-gameplay-v11/GS_Restore_WW3_V11_Corner_Dispatch.txt) |

**42,707 new isolated MIPS assertions passed**; prior V10 suite (10,005) rerun. All four sampled rope midpoints now select state 45, genuine corners remain state 43. Subsequent owner test confirms the ring 2 rope-midpoint exit now works. Diving and landing sequences remain untested. Use fresh boot and only one Complete preset. See [V11 research](research/world-war-iii-gameplay-v11/README.md) and [address audit](research/world-war-iii-gameplay-v11/Address_Audit.csv).

## 2027-01-01 — World War 3/III Gameplay V10 (100% — turnbuckle and paired animation corrections, experimental)

**Gameplay confirmed by the owner:** V8 camera works and V9 now allows proper ring 3 exits. Turnbuckle moves still have problems in rings 2 and 3. V10 preserves the working V9 code verbatim and adds six independent ring-local corrections to paired anchors/facing, skeletal proximity, corner-approach direction, predicted landing, paired motion and paired landing classification. No new camera or exit changes. **10,005 isolated MIPS assertions passed; V10 full gameplay remains untested.** USA retail SLUS_009.63, 100% only.

| GameShark preset | Code | Restoration |
|---|---|---|
| Complete V10 (2,775 writes; use alone) | [Complete](research/world-war-iii-gameplay-v10/GS_100_Complete_WW3_V10.txt) | [Stock](research/world-war-iii-gameplay-v10/GS_Restore_Stock_WW3_V10.txt) |
| Additional only (504 writes; add to V9 Complete instead) | [Additional](research/world-war-iii-gameplay-v10/GS_100_WW3_V10_Additional.txt) | [Rollback to V9](research/world-war-iii-gameplay-v10/GS_Rollback_WW3_V10_to_V9.txt) |
| Paired anchor (78) | [Code](research/world-war-iii-gameplay-v10/GS_100_WW3_V10_Paired_Anchor.txt) | [Undo](research/world-war-iii-gameplay-v10/GS_Restore_WW3_V10_Paired_Anchor.txt) |
| Bone proximity (42) | [Code](research/world-war-iii-gameplay-v10/GS_100_WW3_V10_Bone_Proximity.txt) | [Undo](research/world-war-iii-gameplay-v10/GS_Restore_WW3_V10_Bone_Proximity.txt) |
| Approach gate (100) | [Code](research/world-war-iii-gameplay-v10/GS_100_WW3_V10_Approach_Gate.txt) | [Undo](research/world-war-iii-gameplay-v10/GS_Restore_WW3_V10_Approach_Gate.txt) |
| Predicted landing (42) | [Code](research/world-war-iii-gameplay-v10/GS_100_WW3_V10_Predicted_Landing.txt) | [Undo](research/world-war-iii-gameplay-v10/GS_Restore_WW3_V10_Predicted_Landing.txt) |
| Paired motion (168) | [Code](research/world-war-iii-gameplay-v10/GS_100_WW3_V10_Paired_Motion.txt) | [Undo](research/world-war-iii-gameplay-v10/GS_Restore_WW3_V10_Paired_Motion.txt) |
| Paired landing (74) | [Code](research/world-war-iii-gameplay-v10/GS_100_WW3_V10_Paired_Landing.txt) | [Undo](research/world-war-iii-gameplay-v10/GS_Restore_WW3_V10_Paired_Landing.txt) |

Use a fresh boot, disable other WW3 codes including optional landing, and use only one complete preset. See [V10 research and test instructions](research/world-war-iii-gameplay-v10/README.md) and [exact retail/V10 halfword audit](research/world-war-iii-gameplay-v10/Address_Audit.csv). Actual climbing, corner grapples, diving/landing trajectories, CPU behavior and camera/exit regression still require runtime testing.

## 2027-01-01 — World War 3/III Gameplay V9 (100% — apron exit and corner/dive corrections, experimental)

**Owner confirmed V8 camera works.** Remaining gameplay problems include turnbuckle moves in rings 2/3 and exiting ring 3, including standing on the apron edge. V9 retains the exact V8 complete code, and corrects native apron outward checks to compare ring-local coordinates rather than world coordinates. It additionally localizes previously omitted corner nudges, facing, rope distance and indirect input paths. No new camera writes. **5,882 isolated MIPS assertions passed. Subsequent owner gameplay test: ring 3 exit now works properly; turnbuckle moves in rings 2 and 3 remain problematic.**

| 100% GameShark code | Code | Restoration |
|---|---|---|
| Complete V9 (2,271 halfword writes; use alone) | [Complete](research/world-war-iii-gameplay-v9/GS_100_Complete_WW3_V9.txt) | [Stock](research/world-war-iii-gameplay-v9/GS_Restore_Stock_WW3_V9.txt) |
| Additional only (130 writes; add to V8 complete instead) | [Additional](research/world-war-iii-gameplay-v9/GS_100_WW3_V9_Additional.txt) | [Rollback to V8](research/world-war-iii-gameplay-v9/GS_Rollback_WW3_V9_to_V8.txt) |
| Apron exit / indirect input (34 writes) | [Apron Exit](research/world-war-iii-gameplay-v9/GS_100_WW3_V9_Apron_Exit.txt) | [Undo](research/world-war-iii-gameplay-v9/GS_Restore_WW3_V9_Apron_Exit.txt) |
| Corner / dive helpers (96 writes) | [Corner Dive](research/world-war-iii-gameplay-v9/GS_100_WW3_V9_Corner_Dive.txt) | [Undo](research/world-war-iii-gameplay-v9/GS_Restore_WW3_V9_Corner_Dive.txt) |
| Optional landing clamp (10 writes; not in Complete) | [Optional](research/world-war-iii-gameplay-v9/GS_100_WW3_V9_Optional_Landing.txt) | [Undo](research/world-war-iii-gameplay-v9/GS_Restore_WW3_V9_Optional_Landing.txt) |

Use 100%, fresh boot, ordinary World War III singles. No other WW3 code alongside Complete. Full animation trajectories, running/rope exits, paired corner grapples, rebounds, and all ring 2/3 gameplay remain unverified. See [V9 research, exact address audit and regression details](research/world-war-iii-gameplay-v9/README.md). No original binaries or PPF patches distributed.

## 2027-01-01 — World War 3/III Gameplay V8 (correct actor-table address and ordinary camera; experimental)

V7's live camera HUD is owner-confirmed working. The ring 3 crowd-view capture shows P2/S73 mode 00C0, while correctly framed grapple/Gorilla Press views show P2/S7 or P2/S56 mode 01C1. Native trace found a concrete 64 KiB actor-table address error in V5/V6 camera eligibility and V7 HUD: signed ADDIU resolves the true table at **800F99A8**, not 801099A8. The corrected HUD displays both physical roots and native per-wrestler camera targets. The experimental camera restores the intended native focus-relative policy for ordinary P2/P42 only, preserving cinematic modes. **9,571 isolated checks passed; V8 gameplay not yet tested.**

| Complete 100% code (one at a time) | GameShark code | Stock restoration |
|---|---|---|
| V8 Camera + corrected HUD (2141 writes) | [Complete](research/world-war-iii-gameplay-v8/GS_100_Complete_WW3_V8_Camera.txt) | [Restore](research/world-war-iii-gameplay-v8/GS_Restore_Stock_From_100_Complete_WW3_V8_Camera.txt) |
| V8 corrected HUD only (1875 writes) | [Complete](research/world-war-iii-gameplay-v8/GS_100_Complete_WW3_V8_HUD_Only.txt) | [Restore](research/world-war-iii-gameplay-v8/GS_Restore_Stock_From_100_Complete_WW3_V8_HUD_Only.txt) |

Both replace the complete V7 entry; use clean retail and cold boot with only one complete code. They preserve visual V3 and Gameplay V1–V4 Complete, and exclude V5, V6, V7 preset lock and DBGMNU. The optional separate [V8 Camera supplement](research/world-war-iii-gameplay-v8/GS_WW3_V8_Camera.txt) / [restore](research/world-war-iii-gameplay-v8/GS_Restore_WW3_V8_Camera.txt) is for the corrected HUD-only stack. Do not use the old V7 HUD simultaneously. [Full research, captures transcribed and testing instructions](research/world-war-iii-gameplay-v8/README.md) · [Address audit](research/world-war-iii-gameplay-v8/Address_Audit.csv) · [Verification](research/world-war-iii-gameplay-v8/Verification.txt).

## 2027-01-01 — World War 3/III Gameplay V7 (standalone camera diagnostics; experimental)

V6 remained unstable in ring 3 at 100%; Gorilla Press and Powerbomb temporarily returned the view to normal. DBGMNU R4 is user-confirmed incompatible (extra rings disappear). V7 is a separate GameShark-only live camera HUD and optional manual preset lock, with no PPF or additional heap allocation. **3,129 isolated assertions/halfword comparisons passed; the HUD is now owner-confirmed to render alongside the three rings.** Subsequent V8 retail trace identified an incorrect V7 actor-table address; see V8 above. The V7 camera remains unstable.

**Single complete 100% diagnostic entry:** [GameShark (1783 writes, 197 conditional guards)](research/world-war-iii-gameplay-v7/GS_100_Complete_WW3_V7_Diagnostic.txt) · [Restore stock](research/world-war-iii-gameplay-v7/GS_Restore_Stock_From_100_Complete_WW3_V7_Diagnostic.txt) · [Consolidation and exact audit](research/world-war-iii-gameplay-v7/Complete_100_Diagnostic.md). Includes final placement V3, Gameplay V1–V4 Complete (including V4 optional ropes), and V7 HUD; replaces all separate WW3 codes. Excludes V5, V6, optional V5 landing and the V7 preset lock. Static restoration and guard checks passed; combined gameplay remains untested.

| Module | Additional code | Original restoration |
|---|---|---|
| Read-only live HUD (232 writes) | [V7 HUD](research/world-war-iii-gameplay-v7/GS_WW3_V7_HUD.txt) | [Undo HUD](research/world-war-iii-gameplay-v7/GS_Restore_WW3_V7_HUD.txt) |
| Optional preset lock (38 writes) | [Lock P02](research/world-war-iii-gameplay-v7/GS_WW3_V7_Lock_P02.txt) | [Undo lock](research/world-war-iii-gameplay-v7/GS_Restore_WW3_V7_Lock_P02.txt) |

Use clean retail at 100% with final visual V3 + Gameplay V1–V4. Disable V5/V6 experimental camera/landing codes and cold boot. Add HUD first; note native preset IDs, XYZ, rotation/lens and P1/P2 root coordinates in ring 1 and during the unstable ring 3 view, including Gorilla Press/Powerbomb if practical. Only then optionally enable the lock; manually edit the selector line for P00–P75 (FFFF = Auto). Do not add a second overlapping selector cheat. No new collision fix is claimed.

[Detailed instructions and research](research/world-war-iii-gameplay-v7/README.md) · [All preset values](research/world-war-iii-gameplay-v7/Preset_Selector.csv) · [Exact addresses](research/world-war-iii-gameplay-v7/Address_Audit.csv) · [Offline verification](research/world-war-iii-gameplay-v7/Verification.txt).

## 2027-01-01 — World War 3/III Gameplay V6 (ordinary camera framing; experimental)

Owner-confirmed V5 gameplay failure at 100%: ring 3 camera zooms above the wrestlers' heads, temporarily normal during Gorilla Press or when somebody exits; split-ring tracking appears to prioritise the opponent. V6 focuses the ordinary camera relative to the active ring's live target and prioritises Player 1 when the wrestlers are in different rings. Move-camera buffers remain native. **18,160 isolated offline assertions passed; the subsequent 100% gameplay test remained unstable.** Powerbomb likewise temporarily restored the camera. See V7 diagnostics above.

| Ring size | V6 Camera | Restoration |
|---|---|---|
| 100% | [266 additional writes](research/world-war-iii-gameplay-v6/GS_100_WW3_V6_Camera.txt) | [Restore V6 only](research/world-war-iii-gameplay-v6/GS_Restore_WW3_V6_Camera.txt) |

**Disable V5 Camera and V5 Complete, then reboot before adding V6.** V5 Dive/Corners may be retained separately. Leave optional V5 Landing disabled initially. Keep the matching visual V3 and Gameplay V1–V4 stack. V6 is not the full WW3 stack and intentionally replaces V5's camera hook. No collision changes and no PPF.

[Research and testing](research/world-war-iii-gameplay-v6/README.md) · [Exact addresses](research/world-war-iii-gameplay-v6/Address_Audit.csv) · [Offline verification](research/world-war-iii-gameplay-v6/Verification.txt).

## 2027-01-01 — World War 3/III Gameplay V5 (camera and turnbuckle/diving; experimental)

V4 owner feedback: gameplay improved, but all ring 2 turnbuckle moves remain buggy (diving worst), and the ring 3 camera becomes extremely unstable when both wrestlers are inside. V5 recentres five fixed gameplay camera presets for two wrestlers in the same extra ring, localises remaining corner-angle/input and rope-distance helpers, and includes a separate optional apron/landing experiment. **10,316 isolated offline assertions passed; subsequent 100% gameplay test did not resolve the ring 3 camera or optional landing issues (see V6).** Visual V3 and Gameplay V1–V4 are preserved.

| Ring size | Camera (154 writes) | Dive/corners (74 writes) | Complete V5 (228 writes) | Optional landing (26 writes) |
|---|---|---|---|---|
| 100% | [Add](research/world-war-iii-gameplay-v5/GS_100_WW3_V5_Camera.txt) | [Add](research/world-war-iii-gameplay-v5/GS_100_WW3_V5_Dive_Corners.txt) | [Add](research/world-war-iii-gameplay-v5/GS_100_WW3_V5_Complete.txt) | [Add](research/world-war-iii-gameplay-v5/GS_100_WW3_V5_Landing.txt) |
| 125% | [Add](research/world-war-iii-gameplay-v5/GS_125_WW3_V5_Camera.txt) | [Add](research/world-war-iii-gameplay-v5/GS_125_WW3_V5_Dive_Corners.txt) | [Add](research/world-war-iii-gameplay-v5/GS_125_WW3_V5_Complete.txt) | [Add](research/world-war-iii-gameplay-v5/GS_125_WW3_V5_Landing.txt) |
| 150% | [Add](research/world-war-iii-gameplay-v5/GS_150_WW3_V5_Camera.txt) | [Add](research/world-war-iii-gameplay-v5/GS_150_WW3_V5_Dive_Corners.txt) | [Add](research/world-war-iii-gameplay-v5/GS_150_WW3_V5_Complete.txt) | [Add](research/world-war-iii-gameplay-v5/GS_150_WW3_V5_Landing.txt) |
| 200% | [Add](research/world-war-iii-gameplay-v5/GS_200_WW3_V5_Camera.txt) | [Add](research/world-war-iii-gameplay-v5/GS_200_WW3_V5_Dive_Corners.txt) | [Add](research/world-war-iii-gameplay-v5/GS_200_WW3_V5_Complete.txt) | [Add](research/world-war-iii-gameplay-v5/GS_200_WW3_V5_Landing.txt) |

[Restore camera](research/world-war-iii-gameplay-v5/GS_Restore_WW3_V5_Camera.txt) · [Restore dive/corners](research/world-war-iii-gameplay-v5/GS_Restore_WW3_V5_Dive_Corners.txt) · [Restore complete V5](research/world-war-iii-gameplay-v5/GS_Restore_WW3_V5_Complete.txt) · [Restore optional landing](research/world-war-iii-gameplay-v5/GS_Restore_WW3_V5_Landing.txt) · [Research and test procedure](research/world-war-iii-gameplay-v5/README.md) · [Exact address audit](research/world-war-iii-gameplay-v5/Address_Audit.csv). Start at 100% with the matching previous stack. Add Camera first, then Dive/Corners. Complete is their union, not the full WW3 stack; optional Landing is excluded and should initially be tested only at 100%. No PPF.

## 2027-01-01 — World War 3/III Gameplay V4 (ring-local exit, turnbuckles, camera and optional rebounds; experimental)

Gameplay V3 is now user-confirmed for manual climbing and running entry into rings 2/3 and human-player camera tracking. V4 addresses an additional origin-centred landing test, corner input/anchors, saved positions, and the camera branch that drops a ringside opponent. Includes a separate experimental rebound module; special paired rope interactions in extra rings are intentionally excluded pending a safe two-actor implementation. **2,036 isolated offline assertions passed. Subsequent owner test reported improvement, but ring 2 corner/diving moves and ring 3 camera remain buggy (see V5).** The final visual V3 and Gameplay V1–V3 are preserved.

| Size | Exit/corners (356 writes) | Camera (24 writes) | Optional ropes (42 writes) | Complete V4 supplement (422 writes) |
|---|---|---|---|---|
| 100% | [Add](research/world-war-iii-gameplay-v4/GS_100_WW3_V4_Exit_Corners.txt) | [Add](research/world-war-iii-gameplay-v4/GS_100_WW3_V4_Camera.txt) | [Add](research/world-war-iii-gameplay-v4/GS_100_WW3_V4_Ropes.txt) | [All three](research/world-war-iii-gameplay-v4/GS_100_WW3_V4_Complete.txt) |
| 125% | [Add](research/world-war-iii-gameplay-v4/GS_125_WW3_V4_Exit_Corners.txt) | [Add](research/world-war-iii-gameplay-v4/GS_125_WW3_V4_Camera.txt) | [Add](research/world-war-iii-gameplay-v4/GS_125_WW3_V4_Ropes.txt) | [All three](research/world-war-iii-gameplay-v4/GS_125_WW3_V4_Complete.txt) |
| 150% | [Add](research/world-war-iii-gameplay-v4/GS_150_WW3_V4_Exit_Corners.txt) | [Add](research/world-war-iii-gameplay-v4/GS_150_WW3_V4_Camera.txt) | [Add](research/world-war-iii-gameplay-v4/GS_150_WW3_V4_Ropes.txt) | [All three](research/world-war-iii-gameplay-v4/GS_150_WW3_V4_Complete.txt) |
| 200% | [Add](research/world-war-iii-gameplay-v4/GS_200_WW3_V4_Exit_Corners.txt) | [Add](research/world-war-iii-gameplay-v4/GS_200_WW3_V4_Camera.txt) | [Add](research/world-war-iii-gameplay-v4/GS_200_WW3_V4_Ropes.txt) | [All three](research/world-war-iii-gameplay-v4/GS_200_WW3_V4_Complete.txt) |

[Restore V4 only](research/world-war-iii-gameplay-v4/GS_Restore_WW3_V4_Complete.txt) · [Research, individual restorations and test plan](research/world-war-iii-gameplay-v4/README.md) · [Exact address audit](research/world-war-iii-gameplay-v4/Address_Audit.csv) · [Offline verification](research/world-war-iii-gameplay-v4/Verification.txt). Start at 100% and add one module at a time to the existing matching stack; do not add the complete V4 supplement as well as separate modules. No PPF patches.

## 2027-01-01 — World War 3/III Gameplay V3 (independent ring entry, partially user-confirmed)

V2 apron collision is owner-confirmed for rings 2 and 3. V3 adds per-wrestler geometric ring selection, local manual entry/exit gates and animation-facing destinations, projected/actual region classification, native apron/canvas height and running contact. **User-confirmed: manual apron climbing and running entry into rings 2 and 3 work; the camera follows the human player between the three rings.** Opponent exit from ring 1 can cause camera tracking trouble; exit from rings 2/3 and turnbuckle interactions remain buggy. The original 1,040 isolated MIPS tests passed; the owner did not explicitly identify the tested scale. Preserve the working visual V3 and Gameplay V1–V3 codes.

| Ring size | Additional V3 code (522 writes) |
|---|---|
| 100% | [GameShark](research/world-war-iii-gameplay-v3/GS_100_WW3_Ring_Entry.txt) |
| 125% | [GameShark](research/world-war-iii-gameplay-v3/GS_125_WW3_Ring_Entry.txt) |
| 150% | [GameShark](research/world-war-iii-gameplay-v3/GS_150_WW3_Ring_Entry.txt) |
| 200% | [GameShark](research/world-war-iii-gameplay-v3/GS_200_WW3_Ring_Entry.txt) |

[Restore V3 only](research/world-war-iii-gameplay-v3/GS_Restore_WW3_Ring_Entry.txt) · [Research and gameplay test procedure](research/world-war-iii-gameplay-v3/README.md) · [Exact address audit](research/world-war-iii-gameplay-v3/Address_Audit.csv). Start at 100% on fresh boot and add only the matching supplement.

## 2027-01-01 — World War 3/III Gameplay V2 (extra-ring apron collision, user-confirmed)

This independent supplement uses the original ringside apron collision logic in the local coordinate space of rings 2 and 3, per wrestler. It retains the owner-confirmed V3 placement and V1 perimeter travel. **User-confirmed:** rings 2 and 3 now have an outside apron boundary, but neither manual climbing nor running entry works yet. In addition, 1,536 isolated MIPS tests across all four sizes passed; the scale of the owner's V2 test was not explicitly specified. Full independent ring entry, exit, canvas/apron height, ropes, turnbuckles and rebounds are not implemented by this supplement.

| Ring size | Additional V2 code (158 writes) |
|---|---|
| 100% | [GameShark](research/world-war-iii-gameplay-v2/GS_100_WW3_Apron_Collision.txt) |
| 125% | [GameShark](research/world-war-iii-gameplay-v2/GS_125_WW3_Apron_Collision.txt) |
| 150% | [GameShark](research/world-war-iii-gameplay-v2/GS_150_WW3_Apron_Collision.txt) |
| 200% | [GameShark](research/world-war-iii-gameplay-v2/GS_200_WW3_Apron_Collision.txt) |

[Restore V2 only](research/world-war-iii-gameplay-v2/GS_Restore_WW3_Apron_Collision.txt) · [Research, test procedure and unresolved transitions](research/world-war-iii-gameplay-v2/README.md) · [Exact address audit](research/world-war-iii-gameplay-v2/Address_Audit.csv). Start at 100%, keep existing matching V3 + Travel codes enabled, and add only the matching supplement. Restart rather than changing code during play.

## 2027-01-01 — World War 3/III Gameplay Travel V1 (perimeter travel user-confirmed)

The final user-confirmed V3 three-ring placement remains unchanged. The first gameplay supplement expands the outer ringside collision and running limits asymmetrically to follow the three-ring barricades. **User-confirmed:** wrestlers can walk around all three rings up to the guardrails. However, they pass through rings 2 and 3 and cannot climb into them. Native instructions and restoration were also verified offline. Other movement modes and larger presets remain unconfirmed.

| Ring size | Travel supplement | Complete matching V3 + travel | Restore from complete entry |
|---|---|---|---|
| 100% | [45 writes](research/world-war-iii-gameplay-v1/GS_100_WW3_Outer_Travel.txt) | [Complete](research/world-war-iii-gameplay-v1/GS_100_Complete_WW3_V3_Travel.txt) | [Stock](research/world-war-iii-gameplay-v1/GS_Restore_Stock_From_100_Complete.txt) |
| 125% | [45 writes](research/world-war-iii-gameplay-v1/GS_125_WW3_Outer_Travel.txt) | [Complete](research/world-war-iii-gameplay-v1/GS_125_Complete_WW3_V3_Travel.txt) | [Stock](research/world-war-iii-gameplay-v1/GS_Restore_Stock_From_125_Complete.txt) |
| 150% | [45 writes](research/world-war-iii-gameplay-v1/GS_150_WW3_Outer_Travel.txt) | [Complete](research/world-war-iii-gameplay-v1/GS_150_Complete_WW3_V3_Travel.txt) | [Stock](research/world-war-iii-gameplay-v1/GS_Restore_Stock_From_150_Complete.txt) |
| 200% | [45 writes](research/world-war-iii-gameplay-v1/GS_200_WW3_Outer_Travel.txt) | [Complete](research/world-war-iii-gameplay-v1/GS_200_Complete_WW3_V3_Travel.txt) | [Stock](research/world-war-iii-gameplay-v1/GS_Restore_Stock_From_200_Complete.txt) |

Start at 100% with V3 and the travel supplement; for larger sizes use the complete merged entry instead of existing separate single-ring and V3 groups, because 13 V5 addresses are intentionally overridden. 1,024 isolated native instruction checks passed. [Full research, matching travel-only restoration and test plan](research/world-war-iii-gameplay-v1/README.md) · [Exact audit](research/world-war-iii-gameplay-v1/Address_Audit.csv) · [Offline verification](research/world-war-iii-gameplay-v1/Verification.txt).

## 2027-01-01 — Wrestler Size Modifier V1 (GameShark, experimental)

Independent horizontal X/Z wrestler scaling: broaden and deepen the entire posed body around its root, without directly modifying world Y height, ring dimensions, actor-root coordinates, movement-speed constants or animation timing. A native skeletal root matrix hook scales both joint placement and rendered body-part matrices; it is not a completed gameplay collision or grapple correction.

| Wrestler width and depth | Complete GameShark entry | Status |
|---|---|---|
| 125% | [125% code](research/wrestler-size-v1/GS_125_Wrestler_XZ.txt) | Offline tested; recommended first gameplay test |
| 150% | [150% code](research/wrestler-size-v1/GS_150_Wrestler_XZ.txt) | Offline tested; gameplay unconfirmed |
| 200% | [200% code](research/wrestler-size-v1/GS_200_Wrestler_XZ.txt) | Offline tested; diagnostic |
| 100% original | [Restoration](research/wrestler-size-v1/GS_Restore_100_Wrestler_XZ.txt) | Byte-exact offline restoration |

38 halfword writes per entry; use only one wrestler preset, start a fresh match and disable scaled entries before restoration. Zero overlapping writes with the consolidated V1–V7 single-ring presets; the owner independently confirmed the consolidated 125% ring preset works, but combined wrestler/ring gameplay is not yet tested. CPU and CAW coverage, fixed collision/strike reach, paired grapples, weapons and turnbuckle/rope interactions require gameplay checks. The borrowed resident helper is statically unreferenced in the inspected retail modules, not proven unused in every overlay. No PPF.

[Native research and test plan](research/wrestler-size-v1/README.md) · [Exact address audit](research/wrestler-size-v1/Address_Audit.csv) · [Offline verification](research/wrestler-size-v1/Verification.txt)

## 2027-01-01 — World War 3/III: Final Three-Ring Placement GameShark Codes (V3)

**Final placement confirmed by the project owner (2027-01-01):** “Great now the layout is correct :-)”. Five supplied gameplay screenshots document the final full-width diagonal three-ring placement. The exact active percentage was not stated; this confirms the visual arrangement in the reported match, not all four scale presets or every gameplay interaction. V3 is the final **placement** version, not a completed World War 3/III match mode.

**Complete standalone WW3 V3 entries (no previous WW3 V1/V2 needed):** [100%](research/world-war-iii-v3/GS_100_Complete_V3.txt) · [125%](research/world-war-iii-v3/GS_125_Complete_V3.txt) · [150%](research/world-war-iii-v3/GS_150_Complete_V3.txt) · [200%](research/world-war-iii-v3/GS_200_Complete_V3.txt) · [Restore all WW3 groups](research/world-war-iii-v3/GS_Restore_Complete_WW3.txt). For the initial visual-only test without experimental static ropes, see the [ring + world bundles](research/world-war-iii-v3/README.md). Larger presets still require matching underlying single-ring scale entries.

The project owner corrected the earlier half-width arrangement after reviewing a photograph of the 1995 World War III setup. Rings 1 and 3 align longitudinally; ring 2 is offset by a **full apron width** to the entrance-relative right. The adjacent apron corners almost meet diagonally, replacing the former 384-unit gaps. V3 uses zero nominal gap; original ring.p3o and ringhigh.p3o extents leave only 5 lateral / 7 longitudinal units of actual clearance at 100%.

V3 updates the mat/post and static rope translations, doubles the lateral arena floor/crowd/barricade extension and reduces the longitudinal extension by 768 units, preserving ring height, original ring position, wrestler size, motion/animation speeds and entrance-side ramp/TitanTron geometry. All four presets retain compatibility with matching Ring Size Modifier V1–V7 groups.

| Size | Ring instances | World extension | Static ropes (experimental) | Edit existing WW3 V2 |
|---|---|---|---|---|
| 100% | [Ring](research/world-war-iii-v3/GS_100_Ring_Instances_Experimental.txt) | [World](research/world-war-iii-v3/GS_100_World_Extension_Experimental.txt) | [Ropes](research/world-war-iii-v3/GS_100_Static_Ropes_Experimental.txt) | [Upgrade](research/world-war-iii-v3/GS_100_Upgrade_From_V2.txt) |
| 125% | [Ring](research/world-war-iii-v3/GS_125_Ring_Instances_Experimental.txt) | [World](research/world-war-iii-v3/GS_125_World_Extension_Experimental.txt) | [Ropes](research/world-war-iii-v3/GS_125_Static_Ropes_Experimental.txt) | [Upgrade](research/world-war-iii-v3/GS_125_Upgrade_From_V2.txt) |
| 150% | [Ring](research/world-war-iii-v3/GS_150_Ring_Instances_Experimental.txt) | [World](research/world-war-iii-v3/GS_150_World_Extension_Experimental.txt) | [Ropes](research/world-war-iii-v3/GS_150_Static_Ropes_Experimental.txt) | [Upgrade](research/world-war-iii-v3/GS_150_Upgrade_From_V2.txt) |
| 200% | [Ring](research/world-war-iii-v3/GS_200_Ring_Instances_Experimental.txt) | [World](research/world-war-iii-v3/GS_200_World_Extension_Experimental.txt) | [Ropes](research/world-war-iii-v3/GS_200_Static_Ropes_Experimental.txt) | [Upgrade](research/world-war-iii-v3/GS_200_Upgrade_From_V2.txt) |
| Restore retail | [Restore](research/world-war-iii-v3/GS_Restore_Ring_Instances.txt) | [Restore](research/world-war-iii-v3/GS_Restore_World_Extension.txt) | [Restore](research/world-war-iii-v3/GS_Restore_Static_Ropes.txt) | — |

Use matching groups and start a fresh WW3 match; do not enable V2 and V3 together. Six halfwords change per preset; original restoration groups are unchanged. **Offline instruction verification:** 8 mat/post coordinate blocks, 96 rope blocks, 16 original model world-loop executions, 108 signed edge cases. V1's earlier partial 100% gameplay result is preserved below. No PPF.

### Final V3 gameplay screenshots (user-supplied, 2027-01-01)

![WW3 V3 gameplay 070845: Wide elevated gameplay view of the three-ring arrangement, the entrance stage/TitanTron, surrounding crowd and barricades; the third ring is partly outside the frame.](research/world-war-iii-v3/evidence/Screenshot%202027-01-01%20070845.webp)

*Wide elevated gameplay view of the three-ring arrangement, the entrance stage/TitanTron, surrounding crowd and barricades; the third ring is partly outside the frame.*

![WW3 V3 gameplay 070804: Entrance-level view looking from the ramp toward the rings and extended ringside enclosure.](research/world-war-iii-v3/evidence/Screenshot%202027-01-01%20070804.webp)

*Entrance-level view looking from the ramp toward the rings and extended ringside enclosure.*

![WW3 V3 gameplay 070651: Second elevated view showing the longitudinal alignment of rings 1 and 3, the diagonally offset middle ring, and the entrance-stage geometry.](research/world-war-iii-v3/evidence/Screenshot%202027-01-01%20070651.webp)

*Second elevated view showing the longitudinal alignment of rings 1 and 3, the diagonally offset middle ring, and the entrance-stage geometry.*

![WW3 V3 gameplay 070559: Close angle of the adjacent apron corners and turnbuckle posts; Goldberg intersects an additional ring's mat, illustrating the remaining collision limitation.](research/world-war-iii-v3/evidence/Screenshot%202027-01-01%20070559.webp)

*Close angle of the adjacent apron corners and turnbuckle posts; Goldberg intersects an additional ring's mat, illustrating the remaining collision limitation.*

![WW3 V3 gameplay 070543: Overhead close-up of the nearly touching apron corners and ropes; the additional ring's canvas does not yet support normal wrestler collision.](research/world-war-iii-v3/evidence/Screenshot%202027-01-01%20070543.webp)

*Overhead close-up of the nearly touching apron corners and ropes; the additional ring's canvas does not yet support normal wrestler collision.*

### Remaining gameplay and collision limitations (WIP)

The visual placement is final. Additional rings are still decorative model instances; the original gameplay collision remains centred on ring 1. The close-up screenshots show Goldberg intersecting the extra canvas, rather than reliably standing on it. Independent ring collision, rope rebounds, Irish whips, turnbuckle climbing, ring entry/exit, ring-to-ring jumps and diving attacks, AI and camera behaviour need separate research. Native memory/VRAM headroom, reload/cleanup, cage compatibility, and runtime behaviour at other percentages remain unverified. Do not interpret this visual success as a complete three-ring match implementation.

[Full V3 research and exact code values](research/world-war-iii-v3/README.md) · [Original/native apron clearance](research/world-war-iii-v3/Apron_Clearance.csv) · [Address audit](research/world-war-iii-v3/Address_Audit.csv) · [Geometry audit](research/world-war-iii-v3/Geometry_Audit.csv) · [Verification](research/world-war-iii-v3/Verification.txt)

## 2027-01-01 — World War III Three Ring Modifier V2 (middle-ring alignment; WIP)

**Historical update:** the later V3 full-width layout supersedes this half-width geometry; see the V3 section above. The original V2 research is retained below.

**User-confirmed V1 at 100%:** the owner reported that the visual prototype partially works, but the middle ring is offset to the left rather than the intended right relative to the entrance. V2 reverses the lateral translation of the middle mat, turnbuckles and static ropes, and mirrors the crowd, floor and barricade side extension. Rings 1 and 3 remain X=0, the longitudinal apron gaps remain 384 units, and the entrance ramp/TitanTron stay at the original entrance end with the existing same-scale V6 world geometry.

![WW3 V1 100% user gameplay screenshot showing partial rendering](research/world-war-iii-v2/evidence/ww3-v1-100-percent.webp)

*V1 partial gameplay evidence (supplied 2027-01-01), not a V2 test. Two ring mats/post/rope sets are visible; independent collision and a complete three-ring view are not established.*

| Size | Ring instances | World extension | Static ropes (experimental) | Edit existing WW3 V1 |
|---|---|---|---|---|
| 100% | [Ring](research/world-war-iii-v2/GS_100_Ring_Instances_Experimental.txt) | [World](research/world-war-iii-v2/GS_100_World_Extension_Experimental.txt) | [Ropes](research/world-war-iii-v2/GS_100_Static_Ropes_Experimental.txt) | [Five-write upgrade](research/world-war-iii-v2/GS_100_Upgrade_From_V1.txt) |
| 125% | [Ring](research/world-war-iii-v2/GS_125_Ring_Instances_Experimental.txt) | [World](research/world-war-iii-v2/GS_125_World_Extension_Experimental.txt) | [Ropes](research/world-war-iii-v2/GS_125_Static_Ropes_Experimental.txt) | [Five-write upgrade](research/world-war-iii-v2/GS_125_Upgrade_From_V1.txt) |
| 150% | [Ring](research/world-war-iii-v2/GS_150_Ring_Instances_Experimental.txt) | [World](research/world-war-iii-v2/GS_150_World_Extension_Experimental.txt) | [Ropes](research/world-war-iii-v2/GS_150_Static_Ropes_Experimental.txt) | [Five-write upgrade](research/world-war-iii-v2/GS_150_Upgrade_From_V1.txt) |
| 200% | [Ring](research/world-war-iii-v2/GS_200_Ring_Instances_Experimental.txt) | [World](research/world-war-iii-v2/GS_200_World_Extension_Experimental.txt) | [Ropes](research/world-war-iii-v2/GS_200_Static_Ropes_Experimental.txt) | [Five-write upgrade](research/world-war-iii-v2/GS_200_Upgrade_From_V1.txt) |
| Restore retail | [Restore](research/world-war-iii-v2/GS_Restore_Ring_Instances.txt) | [Restore](research/world-war-iii-v2/GS_Restore_World_Extension.txt) | [Restore](research/world-war-iii-v2/GS_Restore_Static_Ropes.txt) | — |

Replace the V1 WW3 groups, not the underlying Ring Size Modifier V1–V7. Use matching percentages, enable before a fresh WW3 match, test ring/world first and ropes separately. At 100% use stock ring scaling. V2 changes only five halfwords per preset and preserves the original restoration groups. **Offline-tested only; V2 awaits gameplay confirmation.** Additional rings remain decorative, single-ring collision/AI and camera remain unmodified. No PPF.

[Native trace, exact codes, restoration/reversal and limitations](research/world-war-iii-v2/README.md) · [Address audit](research/world-war-iii-v2/Address_Audit.csv) · [Geometry audit](research/world-war-iii-v2/Geometry_Audit.csv) · [Verification](research/world-war-iii-v2/Verification.txt)

## 2027-01-01 — World War III Three Ring Modifier V1 (visual experiment; WIP)

**Historical update:** see the V2 section above for the subsequent user-confirmed partial 100% V1 result and correction. The original pre-gameplay-test V1 section is preserved below.

Following the user-confirmed 125% Ring Size Modifier V7, this separate experimental mod investigates three longitudinal rings in the World War III arena. Rings 1 and 3 align on X=0; Ring 2 is shifted positively by half the apron width, with 384-unit longitudinal apron gaps. Ring 1 stays at the original origin near the entrance. The candidate code separately allocates mats/posts, extends floor/crowd/barricade geometry behind the original ring and offers independent static rope instances. The entrance ramp and TitanTron stay at the entrance end, retaining V6's same-scale geometry. Wrestler size, ring height and movement/animation speed are unchanged.

| Size | Ring 2 X / Z | Ring 3 X / Z | Ring instances | World extension | Static ropes (experimental) |
|---|---|---|---|---|---|
| 100% | 952 / −2288 | 0 / −4576 | [Code](research/world-war-iii-v1/GS_100_Ring_Instances_Experimental.txt) | [Code](research/world-war-iii-v1/GS_100_World_Extension_Experimental.txt) | [Code](research/world-war-iii-v1/GS_100_Static_Ropes_Experimental.txt) |
| 125% | 1190 / −2764 | 0 / −5528 | [Code](research/world-war-iii-v1/GS_125_Ring_Instances_Experimental.txt) | [Code](research/world-war-iii-v1/GS_125_World_Extension_Experimental.txt) | [Code](research/world-war-iii-v1/GS_125_Static_Ropes_Experimental.txt) |
| 150% | 1428 / −3240 | 0 / −6480 | [Code](research/world-war-iii-v1/GS_150_Ring_Instances_Experimental.txt) | [Code](research/world-war-iii-v1/GS_150_World_Extension_Experimental.txt) | [Code](research/world-war-iii-v1/GS_150_Static_Ropes_Experimental.txt) |
| 200% | 1904 / −4192 | 0 / −8384 | [Code](research/world-war-iii-v1/GS_200_Ring_Instances_Experimental.txt) | [Code](research/world-war-iii-v1/GS_200_World_Extension_Experimental.txt) | [Code](research/world-war-iii-v1/GS_200_Static_Ropes_Experimental.txt) |
| Restore | — | — | [Restore](research/world-war-iii-v1/GS_Restore_Ring_Instances.txt) | [Restore](research/world-war-iii-v1/GS_Restore_World_Extension.txt) | [Restore](research/world-war-iii-v1/GS_Restore_Static_Ropes.txt) |

**First test:** stock USA retail, select World War III, enable the 100% Ring Instances + World Extension before a fresh normal match; add Static Ropes separately on a new match if stable. For larger presets retain matching V1–V7 entries (in particular V1 Visual, V5 Fence Visual and V6 World Visual). Never mix percentages or use a previously constructed match save state. These are **offline instruction-tested experimental GameShark codes**, not a confirmed running three-ring match. The native allocator/loader, GPU packets, visual seams, camera, texture memory and match reload have not been runtime tested; rings 2 and 3 are decorative only pending separate collision/AI research. Restore each group independently and cold boot. No PPF.

[Full native trace, installation and limitations](research/world-war-iii-v1/README.md) · [Exact original/replacement halfwords](research/world-war-iii-v1/Address_Audit.csv) · [Geometry audit](research/world-war-iii-v1/Geometry_Audit.csv) · [Offline verification](research/world-war-iii-v1/Verification.txt)

## 2027-01-01 — Complete Single-Ring Size Modifier V1–V7 (GameShark)

The recommended core single-ring modifications are consolidated into **one complete GameShark entry per percentage**. Separate V1–V7 entries are no longer required. The project owner subsequently confirmed the complete consolidated 125% preset works in gameplay (“That worked.”, 2027-01-01). Earlier arena/weapon tests also support this preset; exact historical optional groups were not stated. The 150% and 200% presets remain offline-tested only.

| Width and length | Complete GameShark code | Status |
|---|---|---|
| 125% | [Complete V1–V7](research/single-ring-complete/GS_125_Complete_Single_Ring.txt) | Recommended; consolidated 125% gameplay confirmed |
| 150% | [Complete V1–V7](research/single-ring-complete/GS_150_Complete_Single_Ring.txt) | Offline verified |
| 200% | [Complete V1–V7](research/single-ring-complete/GS_200_Complete_Single_Ring.txt) | Offline verified; diagnostic |
| 100% original | [Restore default stack](research/single-ring-complete/GS_Restore_Complete_Single_Ring.txt) | Byte-exact offline restoration |
| 100% original including optional experiments | [Restore all known V1–V7 entries](research/single-ring-complete/GS_Restore_All_V1_V7_Including_Optional.txt) | Byte-exact offline restoration |

Includes the V1 visual/gameplay, V2 body/apron, V3 running/turnbuckle, V4 re-entry, V5 ringside/fences, V6 arena visual and V7 ringside weapon spawn groups. Preserves ring height, wrestler size, running and animation speeds. Experimental cage, extra entry/exit/side-selection, corner/paired/linked running, stage/route and optional weapon groups remain separate. The corrected 200% V5 fence wrapper is retained. No PPF.

Each default contains 686 unique halfword writes and 372 overlay guards (1,058 lines); original retail executable and both overlays were freshly retrieved from private Drive, hashed, and checked directly. All three default patch/restoration round trips passed; FLUFF remained unchanged. No default address overlaps. The comprehensive optional restore contains 832 stock writes. Enable only one matching percentage before a fresh match; disable all existing component cheats before enabling the consolidated entry, and cold boot before/after restoration. If a cheat device has line limits use original groups or split only between complete guard/write pairs.

[Full consolidated research](research/single-ring-complete/README.md) · [Exact address audit](research/single-ring-complete/Address_Audit.csv) · [Overlap audit](research/single-ring-complete/Overlap_Audit.csv) · [Group manifest](research/single-ring-complete/Group_Manifest.csv) · [Verification](research/single-ring-complete/Verification.txt)

## 2027-01-01 — Ring Size Modifier V7: weapon placement (125% user-confirmed; WIP)

**User-confirmed V7 result (2027-01-01):** following the recommended 125% Ringside Weapon Spawn test, the project owner reported: "Works." Weapon placement is confirmed working in the reported gameplay setup. V6 was previously user-confirmed at 125%, with weapon placement the remaining reported issue. The exact optional entries enabled and individual gameplay scenarios were not stated. V7 corrects a separate stock weapon spawn routine that uses fixed world coordinates independent of the enlarged ring, apron and barricades. The primary code moves the ringside anchor from ±1392 to ±1740 at 125%, and scales the randomized transverse placement range while preserving Y=0. The original three distinct spawn edges and four RNG selector outcomes are preserved.

The pickup routine already tests the weapon's actual position with a fixed ±160-unit reach. No changes to weapon models, pickup reach, held-object animation, impact detection, damage, ring height, wrestler size or movement/animation speed are included. All V1–V6 codes remain unchanged.

| Width/length | Ringside Weapon Spawn (125% user-confirmed) | Weapon Drop Boundaries (optional) | Alternate on-mat spawn (experimental) | Ramp (experimental) |
|---|---|---|---|---|
| 125% | [Code](research/ring-boundary-v7/GS_125_Ringside_Weapon_Spawn.txt) | [Code](research/ring-boundary-v7/GS_125_Weapon_Drop_Boundaries.txt) | [Code](research/ring-boundary-v7/GS_125_In_Ring_Weapon_Spawn_Experimental.txt) | [Code](research/ring-boundary-v7/GS_125_Weapon_Ramp_Experimental.txt) |
| 150% | [Code](research/ring-boundary-v7/GS_150_Ringside_Weapon_Spawn.txt) | [Code](research/ring-boundary-v7/GS_150_Weapon_Drop_Boundaries.txt) | [Code](research/ring-boundary-v7/GS_150_In_Ring_Weapon_Spawn_Experimental.txt) | [Code](research/ring-boundary-v7/GS_150_Weapon_Ramp_Experimental.txt) |
| 200% | [Code](research/ring-boundary-v7/GS_200_Ringside_Weapon_Spawn.txt) | [Code](research/ring-boundary-v7/GS_200_Weapon_Drop_Boundaries.txt) | [Code](research/ring-boundary-v7/GS_200_In_Ring_Weapon_Spawn_Experimental.txt) | [Code](research/ring-boundary-v7/GS_200_Weapon_Ramp_Experimental.txt) |
| 100% restoration | [Restore](research/ring-boundary-v7/GS_100_Ringside_Weapon_Spawn.txt) | [Restore](research/ring-boundary-v7/GS_100_Weapon_Drop_Boundaries.txt) | [Restore](research/ring-boundary-v7/GS_100_In_Ring_Weapon_Spawn_Experimental.txt) | [Restore](research/ring-boundary-v7/GS_100_Weapon_Ramp_Experimental.txt) |

**Recommended playable preset:** retain matching V1–V6 at 125%, add Ringside Weapon Spawn alone, and cold boot into a new Souled Out singles match. Test pickup and placement, then try the independent Drop Boundaries entry only if required. On-mat and ramp entries are experimental; backstage placement is deliberately unchanged. No PPF.

[Detailed native trace and installation](research/ring-boundary-v7/README.md) · [Exact addresses, original/replacement values and instructions](research/ring-boundary-v7/Address_Audit.csv) · [Offline verification](research/ring-boundary-v7/Verification.txt)

**Offline verification (separate from the user gameplay confirmation):** 10,608 ordinary spawn executions, 2,652 alternate spawn executions, 5,616 boundary-nudge cases, 840 landing-height selection cases, 980 ring-drop checks and 400 pickup checks passed. All 122 distinct halfword writes are guarded, restore byte-exactly and do not overlap earlier code addresses. The 125% Ringside Weapon Spawn entry is user-confirmed in gameplay; the independent Weapon Drop Boundaries, alternate on-mat spawn and ramp entries remain offline-tested only, with no separate gameplay confirmation. Full gameplay coverage including pickup edge cases, weapon throws, all match modes, weapon contact and the 150%/200% presets remains unverified. Disable changed entries before applying restoration; cold boot after restoring. Full 100% requires restoring V1–V6 too.

## 2027-01-01 — Ring Size Modifier V6: arena, crowd and entrance alignment (WIP)

**User-confirmed V6 result (2027-01-01):** following the recommended 125% visual test, the project owner reported: "Works. The only thing I can possibly see wrong now is weapon placement." The remaining weapon-placement issue is addressed by [V7](research/ring-boundary-v7/README.md); this is not confirmation of every arena, optional code or percentage.

The Souled Out screenshots supplied by the project owner compare 100% and 125%. The 125% cases are identified by the guardrails overlapping the entrance ramp. The widened ringside boundary also lets Goldberg intersect the stock crowd geometry. The ring and barricades were enlarged in V1–V5; the other models remained at their original scale.

V6 is an additional horizontal scaler for the main crowd mesh, entrance stage/ramp and arena floor, using seven original loader call sites. It does not change wrestler size, ring height, movement speed or animation speed. **Test the visual entry first at 125%, with matching V1–V5 active before arena construction.** The separate stage effects and entrance-route entries are experimental and should not be enabled in the first test.

| Size | Arena World Visual | Optional Stage FX | Optional Entrance Route |
|---|---|---|---|
| 125% | [Code](research/ring-boundary-v6/GS_125_Arena_World_Visual.txt) | [Code](research/ring-boundary-v6/GS_125_Stage_FX_Experimental.txt) | [Code](research/ring-boundary-v6/GS_125_Entrance_Route_Experimental.txt) |
| 150% | [Code](research/ring-boundary-v6/GS_150_Arena_World_Visual.txt) | [Code](research/ring-boundary-v6/GS_150_Stage_FX_Experimental.txt) | [Code](research/ring-boundary-v6/GS_150_Entrance_Route_Experimental.txt) |
| 200% | [Code](research/ring-boundary-v6/GS_200_Arena_World_Visual.txt) | [Code](research/ring-boundary-v6/GS_200_Stage_FX_Experimental.txt) | [Code](research/ring-boundary-v6/GS_200_Entrance_Route_Experimental.txt) |
| 100% restoration | [Restore](research/ring-boundary-v6/GS_100_Arena_World_Visual.txt) | [Restore](research/ring-boundary-v6/GS_100_Stage_FX_Experimental.txt) | [Restore](research/ring-boundary-v6/GS_100_Entrance_Route_Experimental.txt) |

![Guardrail and ramp overlap before V6](research/ring-boundary-v6/evidence/souled-out-023850.webp)

*125% mismatch before V6: guardrails extend across the original-size entrance ramp.*

![Goldberg intersecting the spectator geometry before V6](research/ring-boundary-v6/evidence/souled-out-023538.webp)

*Before V6: enlarged ringside extends into the original spectator mesh.*

[All four comparison screenshots and detailed research](research/ring-boundary-v6/README.md) · [Original and replacement halfwords](research/ring-boundary-v6/Address_Audit.csv) · [Model bounds](research/ring-boundary-v6/Geometry_Audit.csv) · [Verification](research/ring-boundary-v6/Verification.txt)

**Earlier offline verification:** 222 wrapper executions across 74 original models, 48 rejection tests, 228 isolated entrance instruction tests, 93 distinct V6 halfword addresses and byte-exact restoration. The individual camera clipping, ring steps, far crowd meshes, stage effects, entrance transitions, cage, Irish whips and diving attacks still lack independent runtime verification. Disable modified codes before restoring; restore optional FX before its shared V6 visual wrapper. Restore V1–V5 as well and cold boot for full 100% stock.

## 2027-01-01 — Ring Size Modifier V5: ringside collision and barricades (WIP)

**User-confirmed V4 result:** climbing/running back into the enlarged ring now works ("That works"). The precise scale and optional code groups enabled were not stated. Keep the working V1–V4 configuration intact.

V5 identifies two independent native rectangle tables, plus a separate outer-boundary clamp at ±1704 world units. The new ringside collision entry scales these limits and preserves the original wrestler clearance, movement/animation speeds and ring height. A separate visual entry extends the existing V1 horizontal scaler to the original low- and high-detail barricade meshes. Both V5 entries are required for the intended ringside test; the visual entry depends on the same-percentage V1 Visual code already being active.

| Width/length | Ringside collision | Barricade visual |
| --- | --- | --- |
| 125% | [Code](research/ring-boundary-v5/GS_125_Ringside_Collision.txt) | [Code](research/ring-boundary-v5/GS_125_Fence_Visual.txt) |
| 150% | [Code](research/ring-boundary-v5/GS_150_Ringside_Collision.txt) | [Code](research/ring-boundary-v5/GS_150_Fence_Visual.txt) |
| 200% | [Code](research/ring-boundary-v5/GS_200_Ringside_Collision.txt) | [Code](research/ring-boundary-v5/GS_200_Fence_Visual.txt) |
| 100% restoration | [Restore](research/ring-boundary-v5/GS_100_Ringside_Collision.txt) | [Restore](research/ring-boundary-v5/GS_100_Fence_Visual.txt) |

| Size | Logical apron | Outer floor limit |
| --- | ---: | ---: |
| 100% | ±952 | ±1704 |
| 125% | ±1190 | ±2130 |
| 150% | ±1428 | ±2556 |
| 200% | ±1904 | ±3408 |

[Detailed V5 research and installation](research/ring-boundary-v5/README.md) · [Exact original and replacement values](research/ring-boundary-v5/Address_Audit.csv) · [Offline verification](research/ring-boundary-v5/Verification.txt)

**Start with 125% in a fresh normal singles match.** V5 passed 9,996 original MIPS rectangle-selector executions, 252 hard-clamp tests, 196 four-corner occupancy tests and 12 fence/cage wrapper tests with original asset bytes and a stub loader. All V5 halfword writes restore to their original retail values. These are offline tests only, not in-game confirmation. Do not enable the optional V1 Cage Visual entry concurrently with V5 Fence Visual (same two loader hooks). V5 does not change earlier working V1–V4 collision values.

**V6 follow-up:** the 200% fence guard branches have been corrected offline; 125% and 150% are unchanged. See the V6 section above for the user-supplied world-alignment evidence.

**Still work in progress:** the remainder of the rendered 3D world (floor, arena/stage, steps, entrance placement), entrance-route limits, camera clipping, cage physics, Irish whips, rebounds and diving attacks require further testing or additional fixes. At 200% the resized playable floor can exceed the stock rendered floor, so 150% and 200% are diagnostic presets. The enlarged barricade and collision limits do not establish full arena compatibility. Disable the V5 entries before applying their restoration code and restart; restoring the entire game to 100% also requires restoring V1–V4. No PPF.

## 2027-01-01 — Ring Size Modifier V4: ring re-entry (WIP)

**User-confirmed V3 result:** the running/turnbuckle corrections work and it is now possible to exit the enlarged ring. However, climbing or running back into the ring fails. Exact enabled optional groups and scale were not reported.

The USA retail entry gate uses separate floor and apron reach distances and a transverse strip. At 125%, the stock floor entry limit of 1192 extends only 2 units beyond the new apron (1190); the original clearance is 240 units. The stock apron movement clamp can also push the wrestler inside the enlarged ring. V4 isolates the six entry-only instructions from the previously optional V2 experimental Entry/Exit group and verifies the actual directional checks, manual/running input states and region transitions offline. It does **not** change the four exit-only instructions or any working V1–V3 values.

Keep the working same-percentage V1–V3 codes. Add V4 entry-only first if the V2 full Entry/Exit group was not active; if it was already active these six writes are identical and will not provide a new correction. Verify that the V2 Apron supplement is also active; it is needed for consistent movement on the enlarged apron. Do not mix percentages or enable duplicate groups.

| Size | Re-entry eligibility | V2 apron (if not already enabled) |
| --- | --- | --- |
| 125% | [Code](research/ring-boundary-v4/GS_125_01_Reentry_Eligibility.txt) | [Code](research/ring-boundary-v2/GS_125_02_Apron.txt) |
| 150% | [Code](research/ring-boundary-v4/GS_150_01_Reentry_Eligibility.txt) | [Code](research/ring-boundary-v2/GS_150_02_Apron.txt) |
| 200% | [Code](research/ring-boundary-v4/GS_200_01_Reentry_Eligibility.txt) | [Code](research/ring-boundary-v2/GS_200_02_Apron.txt) |
| 100% restoration | [Restore](research/ring-boundary-v4/GS_100_01_Reentry_Eligibility.txt) | [Restore](research/ring-boundary-v2/GS_100_02_Apron.txt) |

[Detailed V4 research](research/ring-boundary-v4/README.md) · [Exact original instructions and replacement values](research/ring-boundary-v4/Address_Audit.csv) · [Verification results](research/ring-boundary-v4/Verification.txt)

2,844 isolated instruction-execution cases passed; all six writes per scale restore GAME exactly and reject FLUFF under the guard. **Subsequent user confirmation (2027-01-01):** re-entry now works after V4. Exact enabled groups and percentage were not reported; individual directions and all percentages are not independently runtime-verified. Full animation-driven landing positions, all four sides in-game, 200% outside-world boundaries, cage and camera remain WIP. Disable modified entries before restoration and reload/cold boot; full 100% restoration also requires V1–V3 restoration.

## 2027-01-01 — Ring Size Modifier V3: running and turnbuckle anchors (WIP)

**User-confirmed V2 result:** Goldberg can now walk all the way to the ropes. Running still stops short, and climbing a turnbuckle leaves the wrestler suspended in the air away from the enlarged turnbuckle pad. The earlier screenshots below document the previous boundary limitation, not successful V3 gameplay.

V3 traces different GAME.OVR routines for running/rope transitions and signed corner anchors. At 125%, the running trigger moves from 481 to 671 world units; the climb anchors move from 696/728 to 888/920 on all four corners. The original movement velocities, animation speed, wrestler size and ring height are not modified. A separate linked-wrestler travel limit is a possible Irish-whip correction. **These are offline-verified code candidates, not yet confirmed gameplay fixes.**

Start with matching V1 Visual and Gameplay and your working V2 codes. Add 125% Running / Rope Transition first, then test Turnbuckle Climb Anchor separately. Do not initially enable the experimental groups. Disable the modified group before restoring its original values; reload or cold boot after restoration. Full 100% restoration also requires the original V1 and V2 restoration entries below.

| Size | Running / rope transition | Turnbuckle climb anchor | Linked running / possible Irish whip | Experimental corners | Experimental paired movement |
| --- | --- | --- | --- | --- | --- |
| 125% | [Code](research/ring-boundary-v3/GS_125_01_Running_Rope_Transition.txt) | [Code](research/ring-boundary-v3/GS_125_02_Turnbuckle_Climb_Anchor.txt) | [Code](research/ring-boundary-v3/GS_125_05_Linked_Running_Travel.txt) | [Code](research/ring-boundary-v3/GS_125_03_Corner_Interactions_Experimental.txt) | [Code](research/ring-boundary-v3/GS_125_04_Paired_Movement_Experimental.txt) |
| 150% | [Code](research/ring-boundary-v3/GS_150_01_Running_Rope_Transition.txt) | [Code](research/ring-boundary-v3/GS_150_02_Turnbuckle_Climb_Anchor.txt) | [Code](research/ring-boundary-v3/GS_150_05_Linked_Running_Travel.txt) | [Code](research/ring-boundary-v3/GS_150_03_Corner_Interactions_Experimental.txt) | [Code](research/ring-boundary-v3/GS_150_04_Paired_Movement_Experimental.txt) |
| 200% | [Code](research/ring-boundary-v3/GS_200_01_Running_Rope_Transition.txt) | [Code](research/ring-boundary-v3/GS_200_02_Turnbuckle_Climb_Anchor.txt) | [Code](research/ring-boundary-v3/GS_200_05_Linked_Running_Travel.txt) | [Code](research/ring-boundary-v3/GS_200_03_Corner_Interactions_Experimental.txt) | [Code](research/ring-boundary-v3/GS_200_04_Paired_Movement_Experimental.txt) |
| 100% restoration | [Code](research/ring-boundary-v3/GS_100_01_Running_Rope_Transition.txt) | [Code](research/ring-boundary-v3/GS_100_02_Turnbuckle_Climb_Anchor.txt) | [Code](research/ring-boundary-v3/GS_100_05_Linked_Running_Travel.txt) | [Code](research/ring-boundary-v3/GS_100_03_Corner_Interactions_Experimental.txt) | [Code](research/ring-boundary-v3/GS_100_04_Paired_Movement_Experimental.txt) |

[Detailed V3 trace and test instructions](research/ring-boundary-v3/README.md) · [Exact addresses and original instructions](research/ring-boundary-v3/Address_Audit.csv) · [Offline verification](research/ring-boundary-v3/Verification.txt)

628 isolated instruction-execution cases passed, including running thresholds, rebound setup, all four corner quadrants and the linked-running distance limit. All 52 added halfword writes per preset restore the original GAME.OVR exactly, do not overlap V1/V2, and reject the supplied FLUFF.OVR under the overlay guard. Full PS1 gameplay, rope contact and rebound animations, Irish whips, climbing/standing/diving/dismount, cage, ringside alignment and camera remain WIP. 200% is a diagnostic preset and can conflict with stock outer geometry.

## 2026-12-31 — 125% Width & Length Ring Size (GameShark)

The original WCW Mayhem ring feels slightly too small during gameplay. When an opponent is lying on the canvas, there is sometimes not enough room between **you, the grounded opponent and the ring ropes** to move past them comfortably. This can cause your wrestler to trip over the grounded opponent when you are trying to walk or run around them.

This experimental GameShark modification attempts to make gameplay more practical and enjoyable by increasing the ring's width and length to **125% of the original size**, creating more room to manoeuvre without changing the height of the ring or the scale of the wrestlers. It does not disable the original tripping mechanic. The intention is to give players more space in which to avoid grounded opponents. Optional 150% and 200% versions are also provided for further testing.

Unlike the preview-only Ring Size Scaler in the Asset Browser, this is an in-game RAM modification. It resizes the native ring meshes, separate turnbuckles and procedural ropes, and adjusts the identified horizontal gameplay boundaries, rope contact positions and corner movement targets.

> **Work in progress (WIP) — Ring Size Modifier:** This GameShark code/hack is an experimental RAM patch, not a finished gameplay fix. Although the ring, ropes and several identified collision boundaries are resized, the overall game-world boundaries and the rest of the rendered 3D arena do not yet fully match the new scale. Additional work is needed to align wrestler movement and collision limits, the ringside floor and surrounding geometry (including barricades, steps, entrances and other arena objects) with the enlarged ring. Camera framing and remaining gameplay transitions also need further investigation. The mismatch may cause clipping, overlapping geometry or incorrect movement, especially at 150% and 200%. The 125% preset is recommended for initial testing, but all three are still WIP.

### 2027-01-01 — Boundary correction follow-up (WIP)

The two screenshots below supplied by the project owner show Goldberg stopping short of the visible ropes in the enlarged ring. The rendered ring and the playable movement area do not yet match. The screenshots do not independently establish the selected scaling percentage or enabled cheat entries.

![Goldberg stopped short of the ropes — right side](research/images/ring-boundary-goldberg-235724.webp)

![Goldberg stopped short of the ropes — left side](research/images/ring-boundary-goldberg-235747.webp)

A second retail GAME.OVR investigation identified an independent wrestler bounding-box clamp at `800CD79C` (called at `800C62A8`), previously left at ±772 on both horizontal axes. The new body-boundary supplement preserves the original 12-unit margin beyond the logical ring boundary and leaves ring height and wrestler scale unchanged. An additional apron correction addresses the separate region-3 movement clamp at `800B7B9C`.

**Start with 125%:** enable the original Visual and Gameplay entries below and the matching Body Bounds supplement. Test it before adding Apron. Entry/Exit and Side Selection are separate experimental candidates, not verified gameplay fixes.

| Size | Body bounds (offline tested) | Apron (offline tested) | Experimental entry/exit | Experimental side selection |
| --- | --- | --- | --- | --- |
| 125% | [Code](research/ring-boundary-v2/GS_125_01_Body_Bounds.txt) | [Code](research/ring-boundary-v2/GS_125_02_Apron.txt) | [Code](research/ring-boundary-v2/GS_125_03_Entry_Exit_Experimental.txt) | [Code](research/ring-boundary-v2/GS_125_04_Side_Selection_Experimental.txt) |
| 150% | [Code](research/ring-boundary-v2/GS_150_01_Body_Bounds.txt) | [Code](research/ring-boundary-v2/GS_150_02_Apron.txt) | [Code](research/ring-boundary-v2/GS_150_03_Entry_Exit_Experimental.txt) | [Code](research/ring-boundary-v2/GS_150_04_Side_Selection_Experimental.txt) |
| 200% | [Code](research/ring-boundary-v2/GS_200_01_Body_Bounds.txt) | [Code](research/ring-boundary-v2/GS_200_02_Apron.txt) | [Code](research/ring-boundary-v2/GS_200_03_Entry_Exit_Experimental.txt) | [Code](research/ring-boundary-v2/GS_200_04_Side_Selection_Experimental.txt) |
| 100% restoration | [Code](research/ring-boundary-v2/GS_100_01_Body_Bounds.txt) | [Code](research/ring-boundary-v2/GS_100_02_Apron.txt) | [Code](research/ring-boundary-v2/GS_100_03_Entry_Exit_Experimental.txt) | [Code](research/ring-boundary-v2/GS_100_04_Side_Selection_Experimental.txt) |

[Complete research, instructions and limitations](research/ring-boundary-v2/README.md) · [Exact address and original-value audit](research/ring-boundary-v2/Address_Audit.csv) · [Offline verification results](research/ring-boundary-v2/Verification.txt)

The new writes were verified against the original retail binaries; 92 body-clamp and 44 apron instruction-execution cases passed offline. All 54 added halfword writes per preset restore exactly to stock and are guarded against the front-end overlay. **No full in-game verification of these supplements has yet been performed.** Rope rebound behavior, remaining turnbuckle and entry/exit animations, cage collision and camera clipping remain WIP. At 200%, the new apron boundary (±1904) exceeds the original ringside collision square (±1704), so 200% is not recommended for normal play. Disable all scaled entries before using the corresponding 100% restoration codes, including the original Visual and Gameplay restorations, then cold boot/reload the match.

**Compatibility:** PlayStation USA retail (`SLUS-00963`) only. No PPF patch is required.

| Ring size | Width | Length | Height | Relative canvas area | Logical ring boundary (X/Z) | Apron boundary (X/Z) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Original | 100% | 100% | 100% | 100% | ±760 | ±952 |
| Recommended first test | 125% | 125% | 100% | 156.25% | ±950 | ±1190 |
| Optional | 150% | 150% | 100% | 225% | ±1140 | ±1428 |
| Optional | 200% | 200% | 100% | 400% | ±1520 | ±1904 |

### Extended GameShark codes

Each size contains a complete **Visual** code and **Gameplay** code. Both parts of the same percentage must be enabled together for a gameplay test; visual-only scaling does not resize the gameplay boundaries. The codes use standard 16-bit GameShark writes and guarded overlay writes where applicable. Expand the desired size below and copy each part into a separate cheat entry.

<details>
<summary><strong>125% Width & Length Ring Size (recommended first test)</strong> — Visual and Gameplay codes (both required)</summary>

**Visual code**

```text
80048DE0 FFD8
80048DE2 27BD
80048DE4 0038
80048DE6 8FA8
80048DE8 0024
80048DEA AFBF
80048DEC 0010
80048DEE AFA8
80048DF0 0020
80048DF2 AFA5
80048DF4 2F70
80048DF6 0C01
80048DF8 0000
80048DFA 0000
80048DFC 0020
80048DFE 8FA8
80048E00 0000
80048E02 0000
80048E04 003D
80048E06 1040
80048E08 0000
80048E0A 0000
80048E0C FF55
80048E0E 2509
80048E10 0007
80048E12 2D2A
80048E14 0039
80048E16 1140
80048E18 0000
80048E1A 0000
80048E1C 0000
80048E1E 944A
80048E20 0163
80048E22 240B
80048E24 0035
80048E26 154B
80048E28 0000
80048E2A 0000
80048E2C 0002
80048E2E 944A
80048E30 0001
80048E32 240B
80048E34 0031
80048E36 154B
80048E38 0000
80048E3A 0000
80048E3C 0006
80048E3E 944A
80048E40 0008
80048E42 8C4B
80048E44 0004
80048E46 2D2C
80048E48 0005
80048E4A 1180
80048E4C 0000
80048E4E 0000
80048E50 0039
80048E52 240D
80048E54 0048
80048E56 240E
80048E58 000B
80048E5A 1000
80048E5C 0000
80048E5E 0000
80048E60 0078
80048E62 240D
80048E64 003C
80048E66 240E
80048E68 0004
80048E6A 240C
80048E6C 0006
80048E6E 112C
80048E70 0000
80048E72 0000
80048E74 0099
80048E76 240D
80048E78 0005
80048E7A 240C
80048E7C 0002
80048E7E 112C
80048E80 0000
80048E82 0000
80048E84 0033
80048E86 240D
80048E88 001C
80048E8A 154D
80048E8C 0000
80048E8E 0000
80048E90 001A
80048E92 156E
80048E94 0000
80048E96 0000
80048E98 0024
80048E9A 8C4C
80048E9C 0028
80048E9E 8C4D
80048EA0 0016
80048EA2 158A
80048EA4 0000
80048EA6 0000
80048EA8 0014
80048EAA 15AB
80048EAC 0000
80048EAE 0000
80048EB0 000C
80048EB2 8C4C
80048EB4 68C0
80048EB6 000A
80048EB8 6821
80048EBA 01AB
80048EBC 702B
80048EBE 018D
80048EC0 000E
80048EC2 15C0
80048EC4 0000
80048EC6 0000
80048EC8 5821
80048ECA 004B
80048ECC 0000
80048ECE 8568
80048ED0 0004
80048ED2 8569
80048ED4 6083
80048ED6 0008
80048ED8 6883
80048EDA 0009
80048EDC 4021
80048EDE 010C
80048EE0 4821
80048EE2 012D
80048EE4 0000
80048EE6 A568
80048EE8 0004
80048EEA A569
80048EEC FFFF
80048EEE 254A
80048EF0 0008
80048EF2 256B
80048EF4 FFF5
80048EF6 1540
80048EF8 0000
80048EFA 0000
80048EFC 0024
80048EFE 8FBF
80048F00 0028
80048F02 27BD
80048F04 0008
80048F06 03E0
80048F08 0000
80048F0A 0000
80089D28 03C0
80089D2C 0398
80089D30 03C0
80089D34 0398
80089D38 FC40
80089D3C FC68
80089D40 FC40
80089D44 FC68
8001D200 2378
8001D202 0C01
8001DA30 2378
8001DA32 0C01
8001E510 2378
8001E512 0C01
8001E780 2378
8001E782 0C01
```

**Gameplay code**

```text
D00B08E0 0006
800CC3CC 03B6
D00B08E0 0006
800CC3D0 076D
D00B08E0 0006
800CC3D8 FC4A
D00B08E0 0006
800CC3E0 04A6
D00B08E0 0006
800CC3E4 03B7
D00B08E0 0006
800CC3F0 04A6
D00B08E0 0006
800CC3F4 094D
D00B08E0 0006
800CC3FC FB5A
D00B08E0 0006
800CC408 04A7
D00B08E0 0006
800CC440 04A7
D00B08E0 0006
800CC458 04A7
D00B08E0 0006
800CCA58 04A7
D00B08E0 0006
800CCA78 04A7
D00B08E0 0006
800CCAE8 03B6
D00B08E0 0006
800CCAF0 076D
D00B08E0 0006
800CCB04 FC4A
D00B08E0 0006
800CCB0C 03B7
D00B08E0 0006
800CCB20 04A6
D00B08E0 0006
800CCB28 094D
D00B08E0 0006
800CCB3C FB5A
D00B08E0 0006
800CCB44 04A7
D00B08E0 0006
800CF888 03B6
D00B08E0 0006
800CF890 076D
D00B08E0 0006
800CF8A4 FC4A
D00B08E0 0006
800CF8AC 04A6
D00B08E0 0006
800CF8B0 03B7
D00B08E0 0006
800CF8BC 04A6
D00B08E0 0006
800CF8C4 094D
D00B08E0 0006
800CF8D4 FB5A
D00B08E0 0006
800CF8DC 04A7
D00B08E0 0006
800CFCF4 03B6
D00B08E0 0006
800CFD08 03B7
D00B08E0 0006
800CFD10 FC4A
D00B08E0 0006
800CFD2C FC4B
D00B08E0 0006
800CFD40 03B7
D00B08E0 0006
800CFD48 FC4A
D00B08E0 0006
800CFD64 03B6
D00B08E0 0006
800CFD78 03B7
D00B08E0 0006
800CFD80 FC4A
D00B08E0 0006
800CFD9C FC4B
D00B08E0 0006
800CFDB0 03B7
D00B08E0 0006
800CFDB8 FC4A
D00B08E0 0006
800B73E0 03B6
D00B08E0 0006
800B7408 03B6
D00B08E0 0006
800B7430 03B6
D00B08E0 0006
800B7454 03B6
D00B08E0 0006
800B7538 03B7
D00B08E0 0006
800B7558 03B7
D00B08E0 0006
800B860C 03B7
D00B08E0 0006
800B861C 03B7
D00B08E0 0006
800BA4A4 FC4B
D00B08E0 0006
800BA4B8 03B6
D00B08E0 0006
800BA4D4 FC4B
D00B08E0 0006
800BA4E8 03B6
D00B08E0 0006
800CBC24 03B6
D00B08E0 0006
800CBC30 FC4B
D00B08E0 0006
800CBC44 03B6
D00B08E0 0006
800CBC4C FC4B
D00B08E0 0006
800CFB78 03B7
D00B08E0 0006
800CFB8C FC4A
D00B08E0 0006
800CFBA0 FC4A
D00B08E0 0006
800CFBB4 03B7
D00B08E0 0006
800CFC0C FC4A
D00B08E0 0006
800CFC24 FC4A
D00B08E0 0006
800CFC60 03B6
D00B08E0 0006
800CFCD8 03B6
D00B08E0 0006
800D0AB4 03B6
D00B08E0 0006
800D0AC0 FC4B
D00B08E0 0006
800D0AD4 03B6
D00B08E0 0006
800D0ADC FC4B
D00B08E0 0006
800BDA9C 03B6
D00B08E0 0006
800BDAA4 FC4A
D00B08E0 0006
800D05EC FC9B
D00B08E0 0006
800D062C 0366
D00B08E0 0006
800D066C FC9B
D00B08E0 0006
800D0694 0366
D00B08E0 0006
800D0600 FC4A
D00B08E0 0006
800D0640 03B7
D00B08E0 0006
800D0680 FC4A
D00B08E0 0006
800D06A8 03B7
D00B08E0 0006
800B9E44 04A6
D00B08E0 0006
800BDB4C FB5A
D00B08E0 0006
800BDB5C 04A6
D00B08E0 0006
800C9B60 FB5A
D00B08E0 0006
800C9B8C FB5A
D00B08E0 0006
800CC05C 04A7
D00B08E0 0006
800CC07C 04A7
D00B08E0 0006
800CC190 04A7
D00B08E0 0006
800CC1B0 04A7
D00B08E0 0006
800CC1E8 04A7
D00B08E0 0006
800CC208 04A7
D00B08E0 0006
800CDD00 04A7
D00B08E0 0006
800CDD14 FB5A
D00B08E0 0006
800CDD28 FB5A
D00B08E0 0006
800CDD3C 04A7
D00B08E0 0006
800CDD94 FB5A
D00B08E0 0006
800CDDA8 FB5A
D00B08E0 0006
800CDDB4 FB5A
D00B08E0 0006
800CDDCC FB5A
D00B08E0 0006
800CDDFC FB5A
D00B08E0 0006
800CDE14 FB5A
D00B08E0 0006
800CDE54 FB5A
D00B08E0 0006
800CDE6C FB5A
D00B08E0 0006
800CDE9C 04A6
D00B08E0 0006
800CDEB0 04A6
D00B08E0 0006
800CDEC8 04A6
D00B08E0 0006
800CDEDC 04A6
D00B08E0 0006
800CE004 04A7
D00B08E0 0006
800CE018 FB5A
D00B08E0 0006
800CE02C FB5A
D00B08E0 0006
800CE040 04A7
D00B08E0 0006
800CE0A4 FB5A
D00B08E0 0006
800CE0B4 FB5A
D00B08E0 0006
800CE0E8 FB5A
D00B08E0 0006
800CE12C FB5A
D00B08E0 0006
800CE15C 04A6
D00B08E0 0006
800CE174 04A6
D00B08E0 0006
800CFF3C 04A7
D00B08E0 0006
800CFF50 FB5A
D00B08E0 0006
800CFF64 FB5A
D00B08E0 0006
800CFF78 04A7
D00B08E0 0006
800CFFD0 FB5A
D00B08E0 0006
800CFFE8 FB5A
D00B08E0 0006
800D0024 04A6
D00B08E0 0006
800D009C 04A6
D00B08E0 0006
800D0840 04A7
D00B08E0 0006
800D0854 04A7
D00B08E0 0006
800D0868 FB5A
D00B08E0 0006
800D087C FB5A
D00B08E0 0006
800D0890 04A7
D00B08E0 0006
800D08A4 04A7
D00B08E0 0006
800D08B8 FB5A
D00B08E0 0006
800D08CC FB5A
D00B08E0 0006
800D2980 04A7
D00B08E0 0006
800D29A0 04A7
D00B08E0 0006
800D00B8 FC7F
D00B08E0 0006
800D00CC FC7E
D00B08E0 0006
800D00E0 0382
D00B08E0 0006
800D00F4 0382
D00B08E0 0006
800D0108 FC7F
D00B08E0 0006
800D011C FC7E
D00B08E0 0006
800D0130 0382
D00B08E0 0006
800D0144 0382
D00B08E0 0006
800B8634 0566
D00B08E0 0006
800B8638 FA9A
D00B08E0 0006
800B8650 0566
D00B08E0 0006
800B8654 FA9A
D00B08E0 0006
800C5AAC 0566
D00B08E0 0006
800C5AB0 FA9A
D00B08E0 0006
800C5AD4 0566
D00B08E0 0006
800C5AD8 FA9A
D00B08E0 0006
800C5AC4 FC4A
D00B08E0 0006
800C5ACC 03B6
D00B08E0 0006
800C5AEC FC4A
D00B08E0 0006
800C5AF8 03B6
D00B08E0 0006
800D0808 0506
D00B08E0 0006
800D0810 0A0D
D00B08E0 0006
800D0824 FAFA
D00B08E0 0006
800D0830 0507
D00B08E0 0006
800BDEE4 037A
D00B08E0 0006
800BDEE8 FC86
D00B08E0 0006
800BDF04 FC86
D00B08E0 0006
800BDF08 037A
D00B08E0 0006
800CBC74 0330
D00B08E0 0006
800CBC7C FCD1
D00B08E0 0006
800CBC84 032F
D00B08E0 0006
800CBC8C FCD1
D00B08E0 0006
800CBCD8 0330
D00B08E0 0006
800CBCE0 FCD1
D00B08E0 0006
800CBCE8 032F
D00B08E0 0006
800CBCF0 FCD1
8001EBD0 FC68
8001EBD4 0398
8001EC28 FC68
8001EC2C 0398
8001EC74 FC68
8001EC78 0398
8001ECD4 FC68
8001ECD8 0398
8001ED2C FC68
8001ED30 0398
8001ED78 FC68
8001ED9C 0398
```

</details>

<details>
<summary><strong>150% Width & Length Ring Size (optional extra)</strong> — Visual and Gameplay codes (both required)</summary>

**Visual code**

```text
80048DE0 FFD8
80048DE2 27BD
80048DE4 0038
80048DE6 8FA8
80048DE8 0024
80048DEA AFBF
80048DEC 0010
80048DEE AFA8
80048DF0 0020
80048DF2 AFA5
80048DF4 2F70
80048DF6 0C01
80048DF8 0000
80048DFA 0000
80048DFC 0020
80048DFE 8FA8
80048E00 0000
80048E02 0000
80048E04 003D
80048E06 1040
80048E08 0000
80048E0A 0000
80048E0C FF55
80048E0E 2509
80048E10 0007
80048E12 2D2A
80048E14 0039
80048E16 1140
80048E18 0000
80048E1A 0000
80048E1C 0000
80048E1E 944A
80048E20 0163
80048E22 240B
80048E24 0035
80048E26 154B
80048E28 0000
80048E2A 0000
80048E2C 0002
80048E2E 944A
80048E30 0001
80048E32 240B
80048E34 0031
80048E36 154B
80048E38 0000
80048E3A 0000
80048E3C 0006
80048E3E 944A
80048E40 0008
80048E42 8C4B
80048E44 0004
80048E46 2D2C
80048E48 0005
80048E4A 1180
80048E4C 0000
80048E4E 0000
80048E50 0039
80048E52 240D
80048E54 0048
80048E56 240E
80048E58 000B
80048E5A 1000
80048E5C 0000
80048E5E 0000
80048E60 0078
80048E62 240D
80048E64 003C
80048E66 240E
80048E68 0004
80048E6A 240C
80048E6C 0006
80048E6E 112C
80048E70 0000
80048E72 0000
80048E74 0099
80048E76 240D
80048E78 0005
80048E7A 240C
80048E7C 0002
80048E7E 112C
80048E80 0000
80048E82 0000
80048E84 0033
80048E86 240D
80048E88 001C
80048E8A 154D
80048E8C 0000
80048E8E 0000
80048E90 001A
80048E92 156E
80048E94 0000
80048E96 0000
80048E98 0024
80048E9A 8C4C
80048E9C 0028
80048E9E 8C4D
80048EA0 0016
80048EA2 158A
80048EA4 0000
80048EA6 0000
80048EA8 0014
80048EAA 15AB
80048EAC 0000
80048EAE 0000
80048EB0 000C
80048EB2 8C4C
80048EB4 68C0
80048EB6 000A
80048EB8 6821
80048EBA 01AB
80048EBC 702B
80048EBE 018D
80048EC0 000E
80048EC2 15C0
80048EC4 0000
80048EC6 0000
80048EC8 5821
80048ECA 004B
80048ECC 0000
80048ECE 8568
80048ED0 0004
80048ED2 8569
80048ED4 6043
80048ED6 0008
80048ED8 6843
80048EDA 0009
80048EDC 4021
80048EDE 010C
80048EE0 4821
80048EE2 012D
80048EE4 0000
80048EE6 A568
80048EE8 0004
80048EEA A569
80048EEC FFFF
80048EEE 254A
80048EF0 0008
80048EF2 256B
80048EF4 FFF5
80048EF6 1540
80048EF8 0000
80048EFA 0000
80048EFC 0024
80048EFE 8FBF
80048F00 0028
80048F02 27BD
80048F04 0008
80048F06 03E0
80048F08 0000
80048F0A 0000
80089D28 0480
80089D2C 0450
80089D30 0480
80089D34 0450
80089D38 FB80
80089D3C FBB0
80089D40 FB80
80089D44 FBB0
8001D200 2378
8001D202 0C01
8001DA30 2378
8001DA32 0C01
8001E510 2378
8001E512 0C01
8001E780 2378
8001E782 0C01
```

**Gameplay code**

```text
D00B08E0 0006
800CC3CC 0474
D00B08E0 0006
800CC3D0 08E9
D00B08E0 0006
800CC3D8 FB8C
D00B08E0 0006
800CC3E0 0594
D00B08E0 0006
800CC3E4 0475
D00B08E0 0006
800CC3F0 0594
D00B08E0 0006
800CC3F4 0B29
D00B08E0 0006
800CC3FC FA6C
D00B08E0 0006
800CC408 0595
D00B08E0 0006
800CC440 0595
D00B08E0 0006
800CC458 0595
D00B08E0 0006
800CCA58 0595
D00B08E0 0006
800CCA78 0595
D00B08E0 0006
800CCAE8 0474
D00B08E0 0006
800CCAF0 08E9
D00B08E0 0006
800CCB04 FB8C
D00B08E0 0006
800CCB0C 0475
D00B08E0 0006
800CCB20 0594
D00B08E0 0006
800CCB28 0B29
D00B08E0 0006
800CCB3C FA6C
D00B08E0 0006
800CCB44 0595
D00B08E0 0006
800CF888 0474
D00B08E0 0006
800CF890 08E9
D00B08E0 0006
800CF8A4 FB8C
D00B08E0 0006
800CF8AC 0594
D00B08E0 0006
800CF8B0 0475
D00B08E0 0006
800CF8BC 0594
D00B08E0 0006
800CF8C4 0B29
D00B08E0 0006
800CF8D4 FA6C
D00B08E0 0006
800CF8DC 0595
D00B08E0 0006
800CFCF4 0474
D00B08E0 0006
800CFD08 0475
D00B08E0 0006
800CFD10 FB8C
D00B08E0 0006
800CFD2C FB8D
D00B08E0 0006
800CFD40 0475
D00B08E0 0006
800CFD48 FB8C
D00B08E0 0006
800CFD64 0474
D00B08E0 0006
800CFD78 0475
D00B08E0 0006
800CFD80 FB8C
D00B08E0 0006
800CFD9C FB8D
D00B08E0 0006
800CFDB0 0475
D00B08E0 0006
800CFDB8 FB8C
D00B08E0 0006
800B73E0 0474
D00B08E0 0006
800B7408 0474
D00B08E0 0006
800B7430 0474
D00B08E0 0006
800B7454 0474
D00B08E0 0006
800B7538 0475
D00B08E0 0006
800B7558 0475
D00B08E0 0006
800B860C 0475
D00B08E0 0006
800B861C 0475
D00B08E0 0006
800BA4A4 FB8D
D00B08E0 0006
800BA4B8 0474
D00B08E0 0006
800BA4D4 FB8D
D00B08E0 0006
800BA4E8 0474
D00B08E0 0006
800CBC24 0474
D00B08E0 0006
800CBC30 FB8D
D00B08E0 0006
800CBC44 0474
D00B08E0 0006
800CBC4C FB8D
D00B08E0 0006
800CFB78 0475
D00B08E0 0006
800CFB8C FB8C
D00B08E0 0006
800CFBA0 FB8C
D00B08E0 0006
800CFBB4 0475
D00B08E0 0006
800CFC0C FB8C
D00B08E0 0006
800CFC24 FB8C
D00B08E0 0006
800CFC60 0474
D00B08E0 0006
800CFCD8 0474
D00B08E0 0006
800D0AB4 0474
D00B08E0 0006
800D0AC0 FB8D
D00B08E0 0006
800D0AD4 0474
D00B08E0 0006
800D0ADC FB8D
D00B08E0 0006
800BDA9C 0474
D00B08E0 0006
800BDAA4 FB8C
D00B08E0 0006
800D05EC FBDD
D00B08E0 0006
800D062C 0424
D00B08E0 0006
800D066C FBDD
D00B08E0 0006
800D0694 0424
D00B08E0 0006
800D0600 FB8C
D00B08E0 0006
800D0640 0475
D00B08E0 0006
800D0680 FB8C
D00B08E0 0006
800D06A8 0475
D00B08E0 0006
800B9E44 0594
D00B08E0 0006
800BDB4C FA6C
D00B08E0 0006
800BDB5C 0594
D00B08E0 0006
800C9B60 FA6C
D00B08E0 0006
800C9B8C FA6C
D00B08E0 0006
800CC05C 0595
D00B08E0 0006
800CC07C 0595
D00B08E0 0006
800CC190 0595
D00B08E0 0006
800CC1B0 0595
D00B08E0 0006
800CC1E8 0595
D00B08E0 0006
800CC208 0595
D00B08E0 0006
800CDD00 0595
D00B08E0 0006
800CDD14 FA6C
D00B08E0 0006
800CDD28 FA6C
D00B08E0 0006
800CDD3C 0595
D00B08E0 0006
800CDD94 FA6C
D00B08E0 0006
800CDDA8 FA6C
D00B08E0 0006
800CDDB4 FA6C
D00B08E0 0006
800CDDCC FA6C
D00B08E0 0006
800CDDFC FA6C
D00B08E0 0006
800CDE14 FA6C
D00B08E0 0006
800CDE54 FA6C
D00B08E0 0006
800CDE6C FA6C
D00B08E0 0006
800CDE9C 0594
D00B08E0 0006
800CDEB0 0594
D00B08E0 0006
800CDEC8 0594
D00B08E0 0006
800CDEDC 0594
D00B08E0 0006
800CE004 0595
D00B08E0 0006
800CE018 FA6C
D00B08E0 0006
800CE02C FA6C
D00B08E0 0006
800CE040 0595
D00B08E0 0006
800CE0A4 FA6C
D00B08E0 0006
800CE0B4 FA6C
D00B08E0 0006
800CE0E8 FA6C
D00B08E0 0006
800CE12C FA6C
D00B08E0 0006
800CE15C 0594
D00B08E0 0006
800CE174 0594
D00B08E0 0006
800CFF3C 0595
D00B08E0 0006
800CFF50 FA6C
D00B08E0 0006
800CFF64 FA6C
D00B08E0 0006
800CFF78 0595
D00B08E0 0006
800CFFD0 FA6C
D00B08E0 0006
800CFFE8 FA6C
D00B08E0 0006
800D0024 0594
D00B08E0 0006
800D009C 0594
D00B08E0 0006
800D0840 0595
D00B08E0 0006
800D0854 0595
D00B08E0 0006
800D0868 FA6C
D00B08E0 0006
800D087C FA6C
D00B08E0 0006
800D0890 0595
D00B08E0 0006
800D08A4 0595
D00B08E0 0006
800D08B8 FA6C
D00B08E0 0006
800D08CC FA6C
D00B08E0 0006
800D2980 0595
D00B08E0 0006
800D29A0 0595
D00B08E0 0006
800D00B8 FBC1
D00B08E0 0006
800D00CC FBC0
D00B08E0 0006
800D00E0 0440
D00B08E0 0006
800D00F4 0440
D00B08E0 0006
800D0108 FBC1
D00B08E0 0006
800D011C FBC0
D00B08E0 0006
800D0130 0440
D00B08E0 0006
800D0144 0440
D00B08E0 0006
800B8634 0654
D00B08E0 0006
800B8638 F9AC
D00B08E0 0006
800B8650 0654
D00B08E0 0006
800B8654 F9AC
D00B08E0 0006
800C5AAC 0654
D00B08E0 0006
800C5AB0 F9AC
D00B08E0 0006
800C5AD4 0654
D00B08E0 0006
800C5AD8 F9AC
D00B08E0 0006
800C5AC4 FB8C
D00B08E0 0006
800C5ACC 0474
D00B08E0 0006
800C5AEC FB8C
D00B08E0 0006
800C5AF8 0474
D00B08E0 0006
800D0808 05F4
D00B08E0 0006
800D0810 0BE9
D00B08E0 0006
800D0824 FA0C
D00B08E0 0006
800D0830 05F5
D00B08E0 0006
800BDEE4 042C
D00B08E0 0006
800BDEE8 FBD4
D00B08E0 0006
800BDF04 FBD4
D00B08E0 0006
800BDF08 042C
D00B08E0 0006
800CBC74 03EE
D00B08E0 0006
800CBC7C FC13
D00B08E0 0006
800CBC84 03ED
D00B08E0 0006
800CBC8C FC13
D00B08E0 0006
800CBCD8 03EE
D00B08E0 0006
800CBCE0 FC13
D00B08E0 0006
800CBCE8 03ED
D00B08E0 0006
800CBCF0 FC13
8001EBD0 FBB0
8001EBD4 0450
8001EC28 FBB0
8001EC2C 0450
8001EC74 FBB0
8001EC78 0450
8001ECD4 FBB0
8001ECD8 0450
8001ED2C FBB0
8001ED30 0450
8001ED78 FBB0
8001ED9C 0450
```

</details>

<details>
<summary><strong>200% Width & Length Ring Size (optional extra)</strong> — Visual and Gameplay codes (both required)</summary>

**Visual code**

```text
80048DE0 FFD8
80048DE2 27BD
80048DE4 0038
80048DE6 8FA8
80048DE8 0024
80048DEA AFBF
80048DEC 0010
80048DEE AFA8
80048DF0 0020
80048DF2 AFA5
80048DF4 2F70
80048DF6 0C01
80048DF8 0000
80048DFA 0000
80048DFC 0020
80048DFE 8FA8
80048E00 0000
80048E02 0000
80048E04 003B
80048E06 1040
80048E08 0000
80048E0A 0000
80048E0C FF55
80048E0E 2509
80048E10 0007
80048E12 2D2A
80048E14 0037
80048E16 1140
80048E18 0000
80048E1A 0000
80048E1C 0000
80048E1E 944A
80048E20 0163
80048E22 240B
80048E24 0033
80048E26 154B
80048E28 0000
80048E2A 0000
80048E2C 0002
80048E2E 944A
80048E30 0001
80048E32 240B
80048E34 002F
80048E36 154B
80048E38 0000
80048E3A 0000
80048E3C 0006
80048E3E 944A
80048E40 0008
80048E42 8C4B
80048E44 0004
80048E46 2D2C
80048E48 0005
80048E4A 1180
80048E4C 0000
80048E4E 0000
80048E50 0039
80048E52 240D
80048E54 0048
80048E56 240E
80048E58 000B
80048E5A 1000
80048E5C 0000
80048E5E 0000
80048E60 0078
80048E62 240D
80048E64 003C
80048E66 240E
80048E68 0004
80048E6A 240C
80048E6C 0006
80048E6E 112C
80048E70 0000
80048E72 0000
80048E74 0099
80048E76 240D
80048E78 0005
80048E7A 240C
80048E7C 0002
80048E7E 112C
80048E80 0000
80048E82 0000
80048E84 0033
80048E86 240D
80048E88 001A
80048E8A 154D
80048E8C 0000
80048E8E 0000
80048E90 0018
80048E92 156E
80048E94 0000
80048E96 0000
80048E98 0024
80048E9A 8C4C
80048E9C 0028
80048E9E 8C4D
80048EA0 0014
80048EA2 158A
80048EA4 0000
80048EA6 0000
80048EA8 0012
80048EAA 15AB
80048EAC 0000
80048EAE 0000
80048EB0 000C
80048EB2 8C4C
80048EB4 68C0
80048EB6 000A
80048EB8 6821
80048EBA 01AB
80048EBC 702B
80048EBE 018D
80048EC0 000C
80048EC2 15C0
80048EC4 0000
80048EC6 0000
80048EC8 5821
80048ECA 004B
80048ECC 0000
80048ECE 8568
80048ED0 0004
80048ED2 8569
80048ED4 4021
80048ED6 0108
80048ED8 4821
80048EDA 0129
80048EDC 0000
80048EDE A568
80048EE0 0004
80048EE2 A569
80048EE4 FFFF
80048EE6 254A
80048EE8 0008
80048EEA 256B
80048EEC FFF7
80048EEE 1540
80048EF0 0000
80048EF2 0000
80048EF4 0024
80048EF6 8FBF
80048EF8 0028
80048EFA 27BD
80048EFC 0008
80048EFE 03E0
80048F00 0000
80048F02 0000
80048F04 0000
80048F06 0000
80048F08 0000
80048F0A 0000
80089D28 0600
80089D2C 05C0
80089D30 0600
80089D34 05C0
80089D38 FA00
80089D3C FA40
80089D40 FA00
80089D44 FA40
8001D200 2378
8001D202 0C01
8001DA30 2378
8001DA32 0C01
8001E510 2378
8001E512 0C01
8001E780 2378
8001E782 0C01
```

**Gameplay code**

```text
D00B08E0 0006
800CC3CC 05F0
D00B08E0 0006
800CC3D0 0BE1
D00B08E0 0006
800CC3D8 FA10
D00B08E0 0006
800CC3E0 0770
D00B08E0 0006
800CC3E4 05F1
D00B08E0 0006
800CC3F0 0770
D00B08E0 0006
800CC3F4 0EE1
D00B08E0 0006
800CC3FC F890
D00B08E0 0006
800CC408 0771
D00B08E0 0006
800CC440 0771
D00B08E0 0006
800CC458 0771
D00B08E0 0006
800CCA58 0771
D00B08E0 0006
800CCA78 0771
D00B08E0 0006
800CCAE8 05F0
D00B08E0 0006
800CCAF0 0BE1
D00B08E0 0006
800CCB04 FA10
D00B08E0 0006
800CCB0C 05F1
D00B08E0 0006
800CCB20 0770
D00B08E0 0006
800CCB28 0EE1
D00B08E0 0006
800CCB3C F890
D00B08E0 0006
800CCB44 0771
D00B08E0 0006
800CF888 05F0
D00B08E0 0006
800CF890 0BE1
D00B08E0 0006
800CF8A4 FA10
D00B08E0 0006
800CF8AC 0770
D00B08E0 0006
800CF8B0 05F1
D00B08E0 0006
800CF8BC 0770
D00B08E0 0006
800CF8C4 0EE1
D00B08E0 0006
800CF8D4 F890
D00B08E0 0006
800CF8DC 0771
D00B08E0 0006
800CFCF4 05F0
D00B08E0 0006
800CFD08 05F1
D00B08E0 0006
800CFD10 FA10
D00B08E0 0006
800CFD2C FA11
D00B08E0 0006
800CFD40 05F1
D00B08E0 0006
800CFD48 FA10
D00B08E0 0006
800CFD64 05F0
D00B08E0 0006
800CFD78 05F1
D00B08E0 0006
800CFD80 FA10
D00B08E0 0006
800CFD9C FA11
D00B08E0 0006
800CFDB0 05F1
D00B08E0 0006
800CFDB8 FA10
D00B08E0 0006
800B73E0 05F0
D00B08E0 0006
800B7408 05F0
D00B08E0 0006
800B7430 05F0
D00B08E0 0006
800B7454 05F0
D00B08E0 0006
800B7538 05F1
D00B08E0 0006
800B7558 05F1
D00B08E0 0006
800B860C 05F1
D00B08E0 0006
800B861C 05F1
D00B08E0 0006
800BA4A4 FA11
D00B08E0 0006
800BA4B8 05F0
D00B08E0 0006
800BA4D4 FA11
D00B08E0 0006
800BA4E8 05F0
D00B08E0 0006
800CBC24 05F0
D00B08E0 0006
800CBC30 FA11
D00B08E0 0006
800CBC44 05F0
D00B08E0 0006
800CBC4C FA11
D00B08E0 0006
800CFB78 05F1
D00B08E0 0006
800CFB8C FA10
D00B08E0 0006
800CFBA0 FA10
D00B08E0 0006
800CFBB4 05F1
D00B08E0 0006
800CFC0C FA10
D00B08E0 0006
800CFC24 FA10
D00B08E0 0006
800CFC60 05F0
D00B08E0 0006
800CFCD8 05F0
D00B08E0 0006
800D0AB4 05F0
D00B08E0 0006
800D0AC0 FA11
D00B08E0 0006
800D0AD4 05F0
D00B08E0 0006
800D0ADC FA11
D00B08E0 0006
800BDA9C 05F0
D00B08E0 0006
800BDAA4 FA10
D00B08E0 0006
800D05EC FA61
D00B08E0 0006
800D062C 05A0
D00B08E0 0006
800D066C FA61
D00B08E0 0006
800D0694 05A0
D00B08E0 0006
800D0600 FA10
D00B08E0 0006
800D0640 05F1
D00B08E0 0006
800D0680 FA10
D00B08E0 0006
800D06A8 05F1
D00B08E0 0006
800B9E44 0770
D00B08E0 0006
800BDB4C F890
D00B08E0 0006
800BDB5C 0770
D00B08E0 0006
800C9B60 F890
D00B08E0 0006
800C9B8C F890
D00B08E0 0006
800CC05C 0771
D00B08E0 0006
800CC07C 0771
D00B08E0 0006
800CC190 0771
D00B08E0 0006
800CC1B0 0771
D00B08E0 0006
800CC1E8 0771
D00B08E0 0006
800CC208 0771
D00B08E0 0006
800CDD00 0771
D00B08E0 0006
800CDD14 F890
D00B08E0 0006
800CDD28 F890
D00B08E0 0006
800CDD3C 0771
D00B08E0 0006
800CDD94 F890
D00B08E0 0006
800CDDA8 F890
D00B08E0 0006
800CDDB4 F890
D00B08E0 0006
800CDDCC F890
D00B08E0 0006
800CDDFC F890
D00B08E0 0006
800CDE14 F890
D00B08E0 0006
800CDE54 F890
D00B08E0 0006
800CDE6C F890
D00B08E0 0006
800CDE9C 0770
D00B08E0 0006
800CDEB0 0770
D00B08E0 0006
800CDEC8 0770
D00B08E0 0006
800CDEDC 0770
D00B08E0 0006
800CE004 0771
D00B08E0 0006
800CE018 F890
D00B08E0 0006
800CE02C F890
D00B08E0 0006
800CE040 0771
D00B08E0 0006
800CE0A4 F890
D00B08E0 0006
800CE0B4 F890
D00B08E0 0006
800CE0E8 F890
D00B08E0 0006
800CE12C F890
D00B08E0 0006
800CE15C 0770
D00B08E0 0006
800CE174 0770
D00B08E0 0006
800CFF3C 0771
D00B08E0 0006
800CFF50 F890
D00B08E0 0006
800CFF64 F890
D00B08E0 0006
800CFF78 0771
D00B08E0 0006
800CFFD0 F890
D00B08E0 0006
800CFFE8 F890
D00B08E0 0006
800D0024 0770
D00B08E0 0006
800D009C 0770
D00B08E0 0006
800D0840 0771
D00B08E0 0006
800D0854 0771
D00B08E0 0006
800D0868 F890
D00B08E0 0006
800D087C F890
D00B08E0 0006
800D0890 0771
D00B08E0 0006
800D08A4 0771
D00B08E0 0006
800D08B8 F890
D00B08E0 0006
800D08CC F890
D00B08E0 0006
800D2980 0771
D00B08E0 0006
800D29A0 0771
D00B08E0 0006
800D00B8 FA45
D00B08E0 0006
800D00CC FA44
D00B08E0 0006
800D00E0 05BC
D00B08E0 0006
800D00F4 05BC
D00B08E0 0006
800D0108 FA45
D00B08E0 0006
800D011C FA44
D00B08E0 0006
800D0130 05BC
D00B08E0 0006
800D0144 05BC
D00B08E0 0006
800B8634 0830
D00B08E0 0006
800B8638 F7D0
D00B08E0 0006
800B8650 0830
D00B08E0 0006
800B8654 F7D0
D00B08E0 0006
800C5AAC 0830
D00B08E0 0006
800C5AB0 F7D0
D00B08E0 0006
800C5AD4 0830
D00B08E0 0006
800C5AD8 F7D0
D00B08E0 0006
800C5AC4 FA10
D00B08E0 0006
800C5ACC 05F0
D00B08E0 0006
800C5AEC FA10
D00B08E0 0006
800C5AF8 05F0
D00B08E0 0006
800D0808 07D0
D00B08E0 0006
800D0810 0FA1
D00B08E0 0006
800D0824 F830
D00B08E0 0006
800D0830 07D1
D00B08E0 0006
800BDEE4 0590
D00B08E0 0006
800BDEE8 FA70
D00B08E0 0006
800BDF04 FA70
D00B08E0 0006
800BDF08 0590
D00B08E0 0006
800CBC74 056A
D00B08E0 0006
800CBC7C FA97
D00B08E0 0006
800CBC84 0569
D00B08E0 0006
800CBC8C FA97
D00B08E0 0006
800CBCD8 056A
D00B08E0 0006
800CBCE0 FA97
D00B08E0 0006
800CBCE8 0569
D00B08E0 0006
800CBCF0 FA97
8001EBD0 FA40
8001EBD4 05C0
8001EC28 FA40
8001EC2C 05C0
8001EC74 FA40
8001EC78 05C0
8001ECD4 FA40
8001ECD8 05C0
8001ED2C FA40
8001ED30 05C0
8001ED78 FA40
8001ED9C 05C0
```

</details>

### Restore original ring size (100%)

<details>
<summary><strong>100% original ring size — complete restoration codes</strong></summary>

Disable the active scaling codes first. Restore the original loader calls and then the original resident instructions in the order shown. The separate Gameplay restoration is guarded for the active gameplay overlay.

**Visual restoration**

```text
8001D200 2F70
8001D202 0C01
8001DA30 2F70
8001DA32 0C01
8001E510 2F70
8001E512 0C01
8001E780 2F70
8001E782 0C01
80048DE0 FFC8
80048DE2 27BD
80048DE4 002C
80048DE6 AFB7
80048DE8 B821
80048DEA 00A0
80048DEC 0020
80048DEE AFB4
80048DF0 A021
80048DF2 00C0
80048DF4 0024
80048DF6 AFB5
80048DF8 A821
80048DFA 00E0
80048DFC 2821
80048DFE 0000
80048E00 0030
80048E02 AFBF
80048E04 0028
80048E06 AFB6
80048E08 001C
80048E0A AFB3
80048E0C 0018
80048E0E AFB2
80048E10 0014
80048E12 AFB1
80048E14 CEBE
80048E16 0C01
80048E18 0010
80048E1A AFB0
80048E1C 9021
80048E1E 0040
80048E20 004A
80048E22 1240
80048E24 B021
80048E26 0240
80048E28 0004
80048E2A 2652
80048E2C 0000
80048E2E 8E42
80048E30 0004
80048E32 2652
80048E34 0003
80048E36 3043
80048E38 0008
80048E3A 3042
80048E3C 0021
80048E3E 1040
80048E40 0000
80048E42 AEE3
80048E44 0000
80048E46 8E50
80048E48 0000
80048E4A 0000
80048E4C 0002
80048E4E 0601
80048E50 0000
80048E52 0000
80048E54 0003
80048E56 2610
80048E58 8083
80048E5A 0010
80048E5C 8080
80048E5E 0010
80048E60 8021
80048E62 0250
80048E64 0008
80048E66 2652
80048E68 0000
80048E6A 9653
80048E6C 0002
80048E6E 8651
80048E70 0004
80048E72 2652
80048E74 2021
80048E76 0240
80048E78 FF1B
80048E7A 0C00
80048E7C 0100
80048E7E 2405
80048E80 800A
80048E82 3C02
80048E84 800A
80048E86 3C03
80048E88 1210
80048E8A 9442
80048E8C 1212
80048E8E 9463
80048E90 2021
80048E92 0000
80048E94 0000
80048E96 A682
80048E98 0002
80048E9A A683
80048E9C 0004
80048E9E A693
80048EA0 6527
80048EA2 0C01
80048EA4 0006
80048EA6 A691
80048EA8 2021
80048EAA 0280
80048EAC 65D2
80048EAE 0C01
80048EB0 2821
80048EB2 0240
80048EB4 6527
80048EB6 0C01
80048EB8 2021
80048EBA 0000
80048EBC 23B4
80048EBE 0801
80048EC0 9021
80048EC2 0200
80048EC4 2021
80048EC6 0280
80048EC8 7570
80048ECA 0C01
80048ECC 0008
80048ECE 2405
80048ED0 0008
80048ED2 2652
80048ED4 0010
80048ED6 2406
80048ED8 0000
80048EDA 9653
80048EDC 0002
80048EDE 8645
80048EE0 2400
80048EE2 0013
80048EE4 FC8E
80048EE6 0C00
80048EE8 2403
80048EEA 0004
80048EEC 0002
80048EEE 9443
80048EF0 0000
80048EF2 0000
80048EF4 0000
80048EF6 A6A3
80048EF8 0004
80048EFA 9443
80048EFC 0000
80048EFE 0000
80048F00 0002
80048F02 A6A3
80048F04 0006
80048F06 9443
80048F08 0004
80048F0A 2652
80089D28 0300
80089D2C 02E0
80089D30 0300
80089D34 02E0
80089D38 FD00
80089D3C FD20
80089D40 FD00
80089D44 FD20
```

**Gameplay restoration**

```text
D00B08E0 0006
800CC3CC 02F8
D00B08E0 0006
800CC3D0 05F1
D00B08E0 0006
800CC3D8 FD08
D00B08E0 0006
800CC3E0 03B8
D00B08E0 0006
800CC3E4 02F9
D00B08E0 0006
800CC3F0 03B8
D00B08E0 0006
800CC3F4 0771
D00B08E0 0006
800CC3FC FC48
D00B08E0 0006
800CC408 03B9
D00B08E0 0006
800CC440 03B9
D00B08E0 0006
800CC458 03B9
D00B08E0 0006
800CCA58 03B9
D00B08E0 0006
800CCA78 03B9
D00B08E0 0006
800CCAE8 02F8
D00B08E0 0006
800CCAF0 05F1
D00B08E0 0006
800CCB04 FD08
D00B08E0 0006
800CCB0C 02F9
D00B08E0 0006
800CCB20 03B8
D00B08E0 0006
800CCB28 0771
D00B08E0 0006
800CCB3C FC48
D00B08E0 0006
800CCB44 03B9
D00B08E0 0006
800CF888 02F8
D00B08E0 0006
800CF890 05F1
D00B08E0 0006
800CF8A4 FD08
D00B08E0 0006
800CF8AC 03B8
D00B08E0 0006
800CF8B0 02F9
D00B08E0 0006
800CF8BC 03B8
D00B08E0 0006
800CF8C4 0771
D00B08E0 0006
800CF8D4 FC48
D00B08E0 0006
800CF8DC 03B9
D00B08E0 0006
800CFCF4 02F8
D00B08E0 0006
800CFD08 02F9
D00B08E0 0006
800CFD10 FD08
D00B08E0 0006
800CFD2C FD09
D00B08E0 0006
800CFD40 02F9
D00B08E0 0006
800CFD48 FD08
D00B08E0 0006
800CFD64 02F8
D00B08E0 0006
800CFD78 02F9
D00B08E0 0006
800CFD80 FD08
D00B08E0 0006
800CFD9C FD09
D00B08E0 0006
800CFDB0 02F9
D00B08E0 0006
800CFDB8 FD08
D00B08E0 0006
800B73E0 02F8
D00B08E0 0006
800B7408 02F8
D00B08E0 0006
800B7430 02F8
D00B08E0 0006
800B7454 02F8
D00B08E0 0006
800B7538 02F9
D00B08E0 0006
800B7558 02F9
D00B08E0 0006
800B860C 02F9
D00B08E0 0006
800B861C 02F9
D00B08E0 0006
800BA4A4 FD09
D00B08E0 0006
800BA4B8 02F8
D00B08E0 0006
800BA4D4 FD09
D00B08E0 0006
800BA4E8 02F8
D00B08E0 0006
800CBC24 02F8
D00B08E0 0006
800CBC30 FD09
D00B08E0 0006
800CBC44 02F8
D00B08E0 0006
800CBC4C FD09
D00B08E0 0006
800CFB78 02F9
D00B08E0 0006
800CFB8C FD08
D00B08E0 0006
800CFBA0 FD08
D00B08E0 0006
800CFBB4 02F9
D00B08E0 0006
800CFC0C FD08
D00B08E0 0006
800CFC24 FD08
D00B08E0 0006
800CFC60 02F8
D00B08E0 0006
800CFCD8 02F8
D00B08E0 0006
800D0AB4 02F8
D00B08E0 0006
800D0AC0 FD09
D00B08E0 0006
800D0AD4 02F8
D00B08E0 0006
800D0ADC FD09
D00B08E0 0006
800BDA9C 02F8
D00B08E0 0006
800BDAA4 FD08
D00B08E0 0006
800D05EC FD59
D00B08E0 0006
800D062C 02A8
D00B08E0 0006
800D066C FD59
D00B08E0 0006
800D0694 02A8
D00B08E0 0006
800D0600 FD08
D00B08E0 0006
800D0640 02F9
D00B08E0 0006
800D0680 FD08
D00B08E0 0006
800D06A8 02F9
D00B08E0 0006
800B9E44 03B8
D00B08E0 0006
800BDB4C FC48
D00B08E0 0006
800BDB5C 03B8
D00B08E0 0006
800C9B60 FC48
D00B08E0 0006
800C9B8C FC48
D00B08E0 0006
800CC05C 03B9
D00B08E0 0006
800CC07C 03B9
D00B08E0 0006
800CC190 03B9
D00B08E0 0006
800CC1B0 03B9
D00B08E0 0006
800CC1E8 03B9
D00B08E0 0006
800CC208 03B9
D00B08E0 0006
800CDD00 03B9
D00B08E0 0006
800CDD14 FC48
D00B08E0 0006
800CDD28 FC48
D00B08E0 0006
800CDD3C 03B9
D00B08E0 0006
800CDD94 FC48
D00B08E0 0006
800CDDA8 FC48
D00B08E0 0006
800CDDB4 FC48
D00B08E0 0006
800CDDCC FC48
D00B08E0 0006
800CDDFC FC48
D00B08E0 0006
800CDE14 FC48
D00B08E0 0006
800CDE54 FC48
D00B08E0 0006
800CDE6C FC48
D00B08E0 0006
800CDE9C 03B8
D00B08E0 0006
800CDEB0 03B8
D00B08E0 0006
800CDEC8 03B8
D00B08E0 0006
800CDEDC 03B8
D00B08E0 0006
800CE004 03B9
D00B08E0 0006
800CE018 FC48
D00B08E0 0006
800CE02C FC48
D00B08E0 0006
800CE040 03B9
D00B08E0 0006
800CE0A4 FC48
D00B08E0 0006
800CE0B4 FC48
D00B08E0 0006
800CE0E8 FC48
D00B08E0 0006
800CE12C FC48
D00B08E0 0006
800CE15C 03B8
D00B08E0 0006
800CE174 03B8
D00B08E0 0006
800CFF3C 03B9
D00B08E0 0006
800CFF50 FC48
D00B08E0 0006
800CFF64 FC48
D00B08E0 0006
800CFF78 03B9
D00B08E0 0006
800CFFD0 FC48
D00B08E0 0006
800CFFE8 FC48
D00B08E0 0006
800D0024 03B8
D00B08E0 0006
800D009C 03B8
D00B08E0 0006
800D0840 03B9
D00B08E0 0006
800D0854 03B9
D00B08E0 0006
800D0868 FC48
D00B08E0 0006
800D087C FC48
D00B08E0 0006
800D0890 03B9
D00B08E0 0006
800D08A4 03B9
D00B08E0 0006
800D08B8 FC48
D00B08E0 0006
800D08CC FC48
D00B08E0 0006
800D2980 03B9
D00B08E0 0006
800D29A0 03B9
D00B08E0 0006
800D00B8 FD3D
D00B08E0 0006
800D00CC FD3C
D00B08E0 0006
800D00E0 02C4
D00B08E0 0006
800D00F4 02C4
D00B08E0 0006
800D0108 FD3D
D00B08E0 0006
800D011C FD3C
D00B08E0 0006
800D0130 02C4
D00B08E0 0006
800D0144 02C4
D00B08E0 0006
800B8634 0478
D00B08E0 0006
800B8638 FB88
D00B08E0 0006
800B8650 0478
D00B08E0 0006
800B8654 FB88
D00B08E0 0006
800C5AAC 0478
D00B08E0 0006
800C5AB0 FB88
D00B08E0 0006
800C5AD4 0478
D00B08E0 0006
800C5AD8 FB88
D00B08E0 0006
800C5AC4 FD08
D00B08E0 0006
800C5ACC 02F8
D00B08E0 0006
800C5AEC FD08
D00B08E0 0006
800C5AF8 02F8
D00B08E0 0006
800D0808 0418
D00B08E0 0006
800D0810 0831
D00B08E0 0006
800D0824 FBE8
D00B08E0 0006
800D0830 0419
D00B08E0 0006
800BDEE4 02C8
D00B08E0 0006
800BDEE8 FD38
D00B08E0 0006
800BDF04 FD38
D00B08E0 0006
800BDF08 02C8
D00B08E0 0006
800CBC74 0272
D00B08E0 0006
800CBC7C FD8F
D00B08E0 0006
800CBC84 0271
D00B08E0 0006
800CBC8C FD8F
D00B08E0 0006
800CBCD8 0272
D00B08E0 0006
800CBCE0 FD8F
D00B08E0 0006
800CBCE8 0271
D00B08E0 0006
800CBCF0 FD8F
8001EBD0 FD20
8001EBD4 02E0
8001EC28 FD20
8001EC2C 02E0
8001EC74 FD20
8001EC78 02E0
8001ECD4 FD20
8001ECD8 02E0
8001ED2C FD20
8001ED30 02E0
8001ED78 FD20
8001ED9C 02E0
```

</details>

### Installation and testing

- Start from a clean USA retail copy. Select just one scale and enable its two parts before starting a fresh singles match (Monday Nitro is a suggested first test). DuckStation CPU Interpreter mode is recommended initially. Do not load a running-match save state or change scale mid-match.
- The visual code must run before the arena models and ropes are constructed. The gameplay codes have `D00B08E0 0006` guards for gameplay-overlay writes, but the guards do not eliminate all overlay timing or code-cache risks. Disable the codes before returning to the front end or entering backstage.
- To restore the stock game, disable the codes and cold boot, or use the matching 100% restoration entries with the scaling entries disabled, then disable restoration and restart. Restoring instructions does not immediately resize already allocated ring/rope objects.
- Start with 125%. The larger variants may overlap the original ringside surroundings, particularly 200%. The camera, arena fences, stairs and entrance meshes are not resized. Do not combine with the older cage-height or measured-fit scaling patch, which uses the same experimental resident code space. Combined-cheat compatibility is not established.

### Technical notes and verification

The native arena loader at `0x8004BDC0` is called through a guarded model-specific wrapper installed at `0x80048DE0`. This scales signed X/Z vertex coordinates, leaving Y, UVs and other vertex data unchanged. The four turnbuckles and native ring models are handled separately from the procedurally generated ropes. The rope coordinate table at `0x80089D28`–`0x80089D44` and the rope-side tests at `0x8001EB5C` are adjusted horizontally, while the original rope heights (520, 648 and 776) are unchanged. The identified ring/apron region tests in `GAME.OVR`, including the main test at `0x800CC3CC`, use corresponding enlarged boundaries. Wrestler-to-wrestler proximity thresholds are not deliberately rescaled.

**Offline verification:** Original USA executable and gameplay-overlay hashes, original/restoration halfwords, seven real native model files at all three scales, preservation of Y and nonvertex data, wrapper register/stack preservation and rejection guards were checked. The original-byte round trips passed, as did 900 main region-classification boundary cases (225 each for 100%, 125%, 150% and 200%). The resident wrapper occupies an apparently unused routine, not a conclusively proven safe code cave.

**Runtime verification pending:** These are experimental, instruction-level verified codes, not confirmed fixes from live matches. Whether the additional space reduces accidental trips, and whether all rope rebounds, Irish whips, turnbuckle climbs/dives, AI routes, throws, count-outs and other match transitions remain correct, still requires in-game testing. Cage compatibility and larger arena clearance are also unverified.

## 2026-12-31 — Extended Standing Stunned Time Period (200%)

In the original, unmodified WCW Mayhem, performing rear (back) grapples such as Sting's **Scorpion Death Drop** can be extremely difficult. After stunning an opponent who is still standing, the normal recovery period often does not give the player enough time to walk around behind them and initiate the rear grapple before they fully recover.

This GameShark modification extends the standing groggy (DAZED) recovery period to approximately **200% of its original duration** (twice as long), providing a more practical opportunity to move behind a stunned opponent and execute rear grapples and rear finishers. It targets both normal and button-assisted standing recovery, rather than slowing the entire game or the wrestlers' animations.

**Compatibility:** PlayStation USA retail, SLUS-00963 only. Use the complete extended code below, not a combination with earlier standing-stun test codes.

### GameShark — Standing Stunned Time Period 200%

```text
800212C4 0060
800212C6 8CA3
800212C8 FFFE
800212CA 2442
800212CC 003D
800212CE 3863
800212D0 0001
800212D2 2C63
800212D4 1021
800212D6 0043
800212D8 F650
800212DA 0802
800212DC 00C0
800212DE A4A2
D00BD934 0100
800BD938 84B1
D00BD934 0100
800BD93A 0800
D00BD934 0100
800BD93C 0000
D00BD934 0100
800BD93E 0000
D00C8044 0025
800C8024 0000
```

### GameShark — Restore original standing stunned time period (100%)

Disable the 200% code before enabling the restoration code. Restore the guarded gameplay instructions before clearing the injected routine, as listed below. A cold reset with the cheats disabled also restores the original unmodified game; do not resume a save state containing the modified instructions.

```text
D00BD934 0100
800BD938 FFFE
D00BD934 0100
800BD93A 2442
D00BD934 0100
800BD93C 00C0
D00BD934 0100
800BD93E A4A2
D00C8044 0025
800C8024 FFFF
800212C4 0000
800212C6 0000
800212C8 0000
800212CA 0000
800212CC 0000
800212CE 0000
800212D0 0000
800212D2 0000
800212D4 0000
800212D6 0000
800212D8 0000
800212DA 0000
800212DC 0000
800212DE 0000
```

**Technical notes and verification:** The extended code uses a state-specific MIPS routine at `0x800212C4`–`0x800212DF` to reduce the extra button-assisted recovery decrement for standing DAZED state `0x3D` while retaining the stock decrement for other states. The guarded change at `0x800C8024` removes one of the two ordinary standing-groggy decrements (associated with animation `0x25`). The modification is designed to leave grounded recovery, normal strike reactions, automatic turning logic and animation speed unchanged. Original instruction values and timer arithmetic were verified offline; the preceding research reported approximately two seconds becoming four seconds in its timing model, and 1,953 non-groggy test fixtures matched the original logic. These are instruction-level results, not confirmation from a live match. In-game timing, compatibility and successful execution of Sting's Scorpion Death Drop still require gameplay testing. Enable the code before a fresh match and disable it before returning to the front end; the overlay guards reduce the chance of changing unrelated overlay data. No PPF patch is required.

## 2026-12-31 — Ring Size Scaler

Select **ring.p3o**, **ringhigh.p3o** or **ringpsx.p3o**, then choose **Graphics (F9) > Ring Size Scaler**. The modeless panel has independent width (X) and length (Z) sliders from **0%–400%**, in 1% increments, with live percentage readouts and a reset to 100% on both axes. External static P3O models with ring-prefixed filenames are supported too.

Scaling is calculated from the unscaled preview mesh about its horizontal centre, with no cumulative distortion or change to height (Y), UVs, texture slots or other arena models. The Ring Colour Editor remains independent: when its ring assembly is enabled, the composed corner models, pads and ropes resize together. The camera keeps its unscaled fit so the change in physical ring size is visible; zoom out to inspect large rings. Closing the panel retains the current size until another asset is selected or reloaded. A zero percentage deliberately collapses that axis; custom meshes that exceed the signed 16-bit preview coordinate range are rejected.

This is a preview-only geometry transform shared by the software, Vulkan, OpenGL and DirectX rendering paths. Full-render PNG export uses the resized preview; raw P3O and bind-pose OBJ exports remain original. It does not change the PS1 game's collision, ring dimensions or source files.
## 2026-12-31 — Legacy Saturday Night / Starrcade texture diagnostics

Both `sat.p3o` and `starrcade.p3o` have valid textured polygons (84 and 61, respectively), but neither has a corresponding texture library in the original retail or July prototype MOTEX.BIG archives. The same-name material scan found no credible full replacement. Their differently named H/L and intermediate stage models have distinct, fully mapped PTLs. The browser now distinguishes **unresolved textured** from **native untextured** faces in its preview and OBJ MTL comments; no speculative texture substitutions or changes to existing arena bindings are made. [Material slots, UVs, TIM findings and validation](research/2026-12-31-legacy-sat-starrcade-textures.md).

## 2026-12-31 — Ring Colour Editor and historical presets

Select **ring.p3o**, **ringhigh.p3o** or **ringpsx.p3o** in the Asset Browser, then open **Graphics / F9 > Ring Colour Editor**. Independently choose RGB colours for all **12 rope segments** (four sides × three heights) and **12 turnbuckle pads** (four corners × three heights). The modeless editor has colour swatches, bulk assignment, native-pad and original-model resets, and save/load of portable `.ringcolours` presets.

Historical-inspired presets include NWA/JCP red/white/blue, 1989 blue/white/yellow, early WCW blue/black/yellow, mixed blue/yellow pads, mid-1990s black ropes with yellow pads and late-1990s black ropes with red pads. All-white and all-red rope combinations are custom options, not claimed as verified pre-1999 configurations. Exact shades and corner assignments are illustrative.

The editor assembles the four original separate corner models for ring/ringhigh, retains the legacy ringpsx corners and adds independent procedural preview ropes between native pad anchors. Mat, apron, post, connecting hardware, original assets and native raw/OBJ exports are unchanged. PNG exports show the active preview. For the exact original externally imported ring/ringhigh, import all four matching tbuckle P3O/PTL pairs as well; arbitrary custom geometry is not automatically classified. Save a preset before changing assets to reuse the configuration.

Read-only archive tests passed for all three ring models on both USA retail and July prototype, including independently editing each of the 24 components. See the [ring colour editor research and validation details](research/2026-12-31-ring-colour-editor.md).

## 2026-12-31 — P3O material-table and texture-slot correction

The static P3O decoder now uses the material-name table offset stored in the model header instead of assuming it begins immediately after the polygon packets. This fixes the legacy `entrance.p3o` and `bg_psx.p3o` material names in both the USA retail and July prototype versions.

- **entrance.p3o:** resolves all 151 textured faces to the eight named textures in its original PTL, including sparse material slots 30–37. Previously 66 faces selected the incorrect `DELETE.tim` slot and the remaining 85 had no mapped texture.
- **bg_psx.p3o:** corrects the five material names; the existing numeric texture assignments for all 438 textured faces remain valid.
- The correction is shared by mounted-disc and external asset previews, CPU and GPU draw inputs, and OBJ/MTL exports. Original geometry, UVs, raw material IDs and ordinary arena texture overrides are preserved.

Read-only comparison of all 455 P3O entries across both original MOTEX archives found no decode failures or geometry/UV/raw-slot changes. Local C++ and Python regression tests passed. See the [material-table research and verification notes](research/2026-12-31-p3o-material-table-offset.md) for the exact offsets and mappings. This corrects the Asset Browser's interpretation, not the original game's assets or runtime renderer.

## 2026-12-31 — Separate Windows Asset Browser and developer downloads

Every successful [Windows native build](https://github.com/khant735/WCW-Mayhem-Save-Editor/actions/workflows/windows-native.yml) now produces two separate Windows x64 ZIP downloads in the run's **Artifacts** section:

- **WCW-Mayhem-Asset-Browser-Windows.zip** — `WCWMayhemAssetBrowser.exe` only. Use this for normal disc browsing, model/texture preview, PMC animation playback, external assets, CAW reconstruction, rendering and export.
- **WCW-Mayhem-Developer-Tools-Windows.zip** — the separately compiled Mayhem audit, diagnostic and regression-test executables. These are optional for ordinary users; their source code and automated CTest coverage are retained. The main application is not duplicated in this package.

Both downloads come from the same tested build. CI runs the existing complete regression suite and additionally runs the browser's synthetic GUI smoke test from the isolated application package, without the developer executables beside it. The `mayhem-spirv` artifact is an intermediate shader build input; users do not need to download it, because the shaders are embedded in the browser. Windows and supported graphics runtime/driver requirements remain unchanged.

The separate external media tools are **not** compiled or bundled by CI: install vgmstream and FFmpeg as described in the audio export section below. ASF playback and WAV export need `vgmstream-cli.exe` and its accompanying DLLs; MP3 export additionally needs FFmpeg with its built-in libmp3lame encoder (no separate `lame.exe` is required). Video preview uses `ffplay.exe`, and MP4 conversion and animated PNG/GIF export use `ffmpeg.exe`; for those media functions, place the tools beside the browser or put their directory on PATH. Keep these optional tools when replacing the main application with a newer build.

The [native release publishing workflow](https://github.com/khant735/WCW-Mayhem-Save-Editor/actions/workflows/publish-native-release.yml) can publish both verified ZIPs from a specified successful split-package Actions run under a new release tag. Previously published releases and build artifacts are not changed.

## 2026-12-31 — Full-track audio comparison and BPM in the Asset Viewer

The USA retail and July prototype ZZMUSIC.BIG archive entries and all 26 tracks of **WCW Mayhem: The Music** have been analyzed end-to-end, using **vgmstream r2168 exclusively for ASF decoding**. The viewer now displays estimated BPM (including half/double-time alternatives) in the ASF tree and detailed research pane, with tempo-window variation, decoded duration, audio evidence and internal archive relationships. The independent CD catalogue displays the same tempo fields for every CD entry. Use `bpm: 110` in either search field. Select the archive root for the complete measured ASF overview and CD catalogue. The two short speech interludes have unreliable rhythmic estimates rather than established musical BPM.

Of 676 cross-format comparisons, six native ASF slots show high-confidence shared recorded material across five CD tracks (Wolfpac, Sting, Randy Savage, Buff Daddy and Goldberg); DDP has partial shared material only; Faith has rhythmic/bass likeness but is **not** an identified song match. Goldberg's game playback is approximately 91.4% of the CD speed. The results distinguish edits, repetitions, changed endings, timing and level differences from exact PCM duplicates. Native selector assignments, historical theme families, original filenames, audio playback and export are preserved. Original ASF BPM results are applied only to a recognized original archive digest and executable; modified archives are not falsely assigned original tempo data. No music is bundled. [Full audit and methodology](research/2026-12-31-asf-cd-full-track-audit.md) · [All 78 source-entry tempo estimates](research/2026-12-31-music-tempo.csv).

## 2026-12-30 — Direct ASF / WAV / MP3 audio export

Select a single ASF in the Asset Viewer, then click **Export audio...**. Select the **ZZMUSIC.BIG** archive root to export every native ASF entry in one batch; **Extract tree** on a music selection opens the same audio options, with **Detailed archive tree (metadata + original.bin)** still available for the original recursive research extraction.

- **Original ASF:** exact archive payload with its native filename, e.g. `mayhemfe.asf`, not a percent-encoded directory containing `original.bin`.
- **WAV:** vgmstream r2168, shared with the playback path (`vgmstream-cli -i -o music.wav music.asf`), retaining native PCM (22,050 Hz, stereo, 16-bit for the audited USA retail and July prototype). No normalization, resampling, looping or mastering changes.
- **MP3:** vgmstream first decodes the ASF to PCM WAV; FFmpeg/libmp3lame then encodes that WAV at high-quality VBR (`-q:a 0`). MP3 is lossy; use ASF or WAV for archival comparisons. FFmpeg does **not** decode the game ASF.
- **ASF + WAV + MP3:** exports all three formats together, decoding each track only once. A full 26-entry archive yields 78 flat files, including the native duplicate entries. Search filters do not restrict the batch. Default separate folders `ZZMUSIC_audio` (retail) and `p-ZZMUSIC_audio` (prototype) preserve original basenames in both revisions.

Single-format single-file exports default to the original basename with the selected extension. Batch exports use a new folder; existing files are not overwritten. The original archive, playback and metadata are not modified. The status bar reports per-track progress; batch conversion is synchronous and may take time.

Windows Actions artifacts now exclude both optional audio tools. Download [vgmstream r2168 Windows x64](https://github.com/vgmstream/vgmstream/releases/download/r2168/vgmstream-win64.zip) and [FFmpeg 8.0.1 Essentials x64](https://github.com/GyanD/codexffmpeg/releases/download/8.0.1/ffmpeg-8.0.1-essentials_build.7z). Extract `vgmstream-cli.exe` and its DLLs into `vgmstream/` beside `WCWMayhemAssetBrowser.exe`; extract `ffmpeg.exe` from the FFmpeg archive's `bin/` directory into `ffmpeg/` beside the same application. Keep the tools' license files. Both tools may also be located beside the application or on PATH. Keep these folders when upgrading the editor. Original ASF export needs neither tool; playback and WAV require vgmstream; MP3 requires both. Standard CI retains structural and PCM fixture tests but skips the optional real MP3 encoding test; with FFmpeg installed, set `MAYHEM_REQUIRE_MP3_TEST=1` before running CTest. No proprietary music is included.

## 2026-12-30 — ASF viewer: commercial CD and historical music reference

The Asset Viewer now separates the 26 native ASF selectors from the 26 tracks of **WCW Mayhem: The Music** (Tommy Boy TBCD 1353). Select ZZMUSIC.BIG to browse the full CD reference, or select an ASF to see its original filename, native assignment, reported historical theme family, audit notes and related CD entries where supported. The independent CD reference search accepts titles, artists, wrestlers and factions without interrupting playback. At this stage seven CD-to-ASF **theme-family** relationships were shown, not recording matches; see the 2026-12-31 full-track audit above for subsequent audio evidence. Documented/report-based associations include Vampiro / Dead Pool / Dark Carnival, Air Raid / Creative Control, Terry Funk, Kimberly Page, Madusa, David Flair, and West Texas Rednecks. The Faith remix, George Michael original, possible Maestro/Blast associations and other unresolved entries remain explicitly qualified. Native `history:` search adds supported off-roster shared theme associations; original filenames, native selectors and pinned vgmstream decoding are unchanged. [Complete CD catalogue, evidence and confidence](research/2026-12-30-asf-cd-reference.md).

## 2026-12-30 — Corrected ASF decoding and archive verification

The user confirmed that Asset Viewer playback sounded correct but reported poor-quality WAV exports from the earlier FFmpeg conversion. All 52 original ASF entries (26 in each revision) have now been decoded using the same pinned **vgmstream r2168** release and `-i -o` options as Asset Viewer: native 22,050 Hz, stereo, 16-bit PCM, no post-processing. The previous FFmpeg PCM results are superseded. Both versions have 24 unique decoded tracks: Thunder #1/#25 and Nitro #2/#24 are exact PCM duplicates. Only Goldberg (#7) and nWo Black and White (#23) differ across revisions. The four corrected WAV exports are private; no music is committed. [Corrected research](research/2026-12-30-asf-real-life-history.md#original-archive-and-vgmstream-pcm-verification-2026-12-30) · [Full audio audit](research/asf-vgmstream-audit.json). This is a documentation correction; the working playback path and native selector metadata are unchanged.

## 2026-12-30 — Real-world WCW entrance music history

All 56 active native roster slots (55 people, including two Sting variants) have been reviewed independently of in-game faction assignments. The historical audit includes dated WCW entrance reports, individual names, faction changes, tag-team/shared music and cases where no personal theme was established. Examples: Hulk Hogan, Hall, Nash, Bret Hart, Hennig, Bagwell and others used Rockhouse; Benoit and Malenko shared Saturn's theme; Bigelow and Kanyon used Self High Five; Konnan, Guerrero and Kidman used Psycho. West Texas Rednecks, LWO, Filthy Animals, Revolution and the Jersey Triad are considered even when absent as selectable game factions.

Use `history: Hulk Hogan`, `history: Konnan`, or `history: Rockhouse` for reported real-world theme-family associations; `candidate: LWO` returns #22 (strongly corroborated by a PS1 guide and credits transcription, recording still unverified); `candidate: WCW Mayhem` returns the #19 guide description, not an identified recording. Rap Sheet remains a real-world Harlem Heat association, not a supported Mayhem ASF title. Neither title hypothesis renames a file or changes default/native assignments. Historical associations are sourced leads, not commercial recording fingerprint matches; both original ZZMUSIC.BIG archives have now been verified separately using vgmstream. The history table includes unresolved and non-matching themes, including Doug Dellinger (no reliable personal theme found). See [56-row historical research](research/2026-12-30-asf-real-life-history.md), [structured evidence](research/asf-real-life-history.json), and `python tools/generate_music_history.py --check` to validate the generated lookup.

## 2026-12-30 — Faction and team music selector audit

The native selector replay checks every one of the 56 active records, six faction values, three representative arena values, and every ordered roster pairing in both revisions. 29 singles assignments follow faction changes; 26 are fixed (including shared IDs); one is no music. Same-faction teams use their faction theme, overriding individual titles, while mixed-faction pairs select one member's singles music by a native comparison byte. Scott Hall can switch his solo theme to nWo Black and White (#23); Hogan retains #21 solo but a team with both members in faction 1 resolves to #23. An exhaustive arena-byte pass corrects the prior #25 override: only selector 1, not 16.

Search the music viewer normally for default associations, or use `switch: Scott Hall` for conditional singles choices, `team: Scott Hall` for possible default-faction team results in either player slot, or `common: Hollywood Hogan` for hypothetical equal-faction team themes. These paths were tested by bounded original-instruction replay, not by playing every possible match; both original archives have now been decoded, while historical recording and in-game match-by-match validation remain separate. See [faction/team selector research](research/2026-12-30-asf-faction-team-music.md) and [complete pair matrices](research/asf-faction-team-music.json).

## 2026-12-30 — Native ASF music assignments (retail and July prototype)

Both original executable revisions contain the same entrance-music selector and zero-based 26-entry ZZMUSIC.BIG directory-index map. The native roster audit resolves all 56 active PCH records, including shared faction themes and arena-dependent fallbacks. Examples: Goldberg = #7 INVASION, DDP = #6 SELF HIGH FIVE, Raven = #12 WHAT ABOUT ME?, and Sting = #16 STING. Bam Bam Bigelow has a native no-music assignment (-1), not a missing file. The browser adds a searchable Music / Entrance Themes view (native filename, wrestler, faction or in-game title) while preserving original filenames and playback.

The executable and PCH mapping is independently verified in both revisions. The actual ZZMUSIC.BIG archives were initially absent; the subsequent vgmstream pass verifies native filenames, stream hashes, durations and decoded duplicates in both originals. Commercial recording matches remain unverified. The viewer only applies native-index metadata to an original recognized executable plus a structurally matching 26-entry ASF archive, and explicitly marks the payload unverified. See [native music research](research/2026-12-30-asf-music-assignments.md) and the [machine-readable selector audit](research/asf-native-assignments.json).

## 2026-12-29 — EA SCHl ASF music playback (ZZMUSIC.BIG)

The native Windows asset browser now recognizes **.asf** music tracks from **ZZMUSIC.BIG**, checks their EA **SCHl** headers, and offers **Play ASF / Pause ASF / Stop ASF** controls. It extracts a selected track to a temporary file, uses [vgmstream](https://github.com/vgmstream/vgmstream) to decode EA blocked PlayStation 4-bit ADPCM to WAV, and plays it through the Windows waveaudio subsystem. It displays decoded sample rate, channel count, bit depth and track position; the original PlayStation music and archives remain unchanged. The reported Mayhem profile is 22,050 Hz, stereo; actual decoded properties are read from the WAV rather than assumed.

**Windows build:** vgmstream is an optional external decoder, no longer included in the Actions artifact. Follow the audio tool installation instructions in the direct ASF / WAV / MP3 export section above. Playback reports an error if the decoder is missing or cannot decode the file.

Audio decoding is performed on demand (it may briefly occupy the UI on the first play of a track), with a 60-second decoder timeout. Playback stops and temporary decoded files are removed when changing assets, changing archives or exiting. No proprietary music is committed, and vgmstream remains a separately distributed third-party tool. Source tests validate ASF header recognition and decoded WAV metadata. Actual ZZMUSIC.BIG audio playback requires a legally obtained disc image for end-to-end testing.

# WCW Mayhem Save Editor

Native C++ PlayStation (PS1) save-editor and disc asset research project for WCW Mayhem (1999).

**Status: disc decoding in progress.** The US disc root and 11 non-audio BIGF archive containers have been verified, including byte-exact reconstruction. The native editor and cross-game asset compatibility are not yet implemented or verified.

## 2026-12-29 — Build 174: Complete PMC representative visual review and animated prop evidence (WIP)

All 844 exact decoded/mode/eligible-response groups (11,106 records across both original revisions) now have manually inspected seven-phase contact sheets and descriptive names or explicitly uncertain pose descriptions: 144 high, 658 medium and 42 low confidence. Build 174 covers the remaining 690 groups including legacy and alternate banks, reversal, reaction, taunt, grapple, aerial, locomotion and weapon tracks. An additional 13 native-tick sequences were rendered (31 cumulative); 54 matching weapon/belt PMO contact sheets were rendered and inspected with the actual rigid preview geometry in both revisions. Descriptive search and F8 use the full fingerprint-gated catalogue; original labels, IDs, PCH assignments and playback logic remain unchanged. This completes representative visual coverage, not exact native gameplay/chain/prop-release verification. [Build 174 full catalogue and evidence](research/2026-12-29-pmc-visual-identification-pass-2.md).

## 2026-12-29 — Build 173: PMC visual identification and descriptive search (WIP)

Both original revisions were decoded into a complete 11,106-record crosswalk (67 banks each), deduplicated to 844 exact decoded/mode/eligible-response groups. All groups rendered two-angle contact sheets; 154 representatives were manually inspected, including every equipped finisher assignment (112 across both revisions), and 18 priority groups rendered every native 30 Hz tick. The 690 unreviewed groups are explicitly marked. Hogan’s equipped running powerslam and separate leg drop, Goldberg’s Jackhammer, Sting’s Scorpion Death Drop / Scorpion Death Lock versus Meltdown, Bret Hart’s Sharpshooter, Jericho’s Liontamer, Benoit’s Crossface and Flair’s Figure Four are distinguished from the original short labels and roster/CAW titles. Build 173 adds searchable descriptive names (only exact reviewed identity matches), confidence and evidence in F8, with all original IDs, labels, filters and playback retained. No original assets changed. [Full census, method, candidate identifications, and limitations](research/2026-12-29-pmc-visual-identification.md).

## 2026-12-29 — Build 172: Shared authored XYZ for paired animation preview (WIP)

Corrected the independent root origins and artificial automatic-opponent separation in eligible native attacker/response pairs. Both original executables verify Q12 absolute root sampling and X mirroring; the paired preview now uses one common authored origin and orientation at native 30 Hz. Character scene has a reversible **Align first paired response (authored XYZ)** option and F8 reports actual IDs, local ticks, XYZ and anchor status. Standalone and manual unrelated slots remain unchanged. Both revisions passed whole archive audits and 2,496 combined eligible pair audits; Sting LEGLOKI and LEGLOKS nearest-vertex distances at tick 50 improve from 497.08/373.64 to 3.00/4.90 native units respectively. Six portable suites and 1,792 bounded native root-mirror cases per revision passed. Dynamic world placement, exact reaction timing, submission loop boundaries and release transitions remain WIP; no original assets changed. [Native trace, regression measurements and limitations](research/2026-12-29-pmc-authored-pair-alignment.md).

## 2026-12-29 — Build 171: Nine abilities, CAW allocation and pin interruption (WIP)

Both original revisions verify the nine PCH ability bytes, packed CAW nibbles and new CAW 55-point budget (saved budget minus nine values). Built-in wrestler totals span 46–68; they are not capped at 55. GAME.OVR confirms metadata +10/+11 are signed ability selectors shared with the hold-entry gate; +12 supplies the initial calculation multiplier, subject to caller and later modifiers. F8 exposes verified ratings, conditional arithmetic and third-party hold interruption; the new native pin escape/interruption filter identifies KIKMAJO 58 and PINSPLT 63/64 in both banks. Six portable suites, both whole archive audits and 1,955 bounded instruction cases per revision passed. No original assets or existing playback changed; exact hold loop boundaries, voluntary release, all independent ability consumers and complete pin rope-break logic remain WIP. [Native addresses, tests and limits](research/2026-12-29-pmc-abilities-and-interrupts.md).

## 2026-12-29 — Linked holds, pin escapes and rope geometry (WIP)

Both original revisions verify the PCH +10/+11 transition gate into linked hold states 19/20. The native escape helper accepts fresh face-button presses only after all face buttons are released; ten accepted hold events reduce the linked hold counter by one. Goldberg's separate supine TOEHOLD and both Sting leg-lock assignments resolve in their own PMC banks. Native pin counting and referee/health gates, plus distinct July/retail rope tolerances (8/144 native units), are documented. Optional F8 diagnostics and two native filters expose 180/150 hold-entry records and two pin variants in each revision. Both full archive audits, six portable suites and 15,503 bounded instruction fixtures per revision passed. Exact loop frames, voluntary release, upstream ability and full third-party interruption behavior remain WIP; no game assets or existing playback modified. [Native trace and verification limits](research/2026-12-29-pmc-holds-and-pin-escapes.md).

## 2026-12-29 — Reversal sets, native bank selection and matching input (WIP)

Both originals verify wrestler.pch reversal-set byte +0x23 (22 roster entries use set 2, 34 use set 3) and the exact 4×11 reversal ID table. REV1 contains both sets' 16 pairs; REV2 contains set 2 and REV3 set 3 (11 pairs each, byte-identical subsets of REV1). The native loader chooses REV3 for four participants and forces set 3; otherwise it requests REV1. The regular human reversal check requires an accepted exact input mask and nonzero matching attacker/defender face-button bits, subject to timing, ability, chance, contact and alternate gates. F8 and the opt-in native reversal-table filter expose 76 matched records per revision. Both whole archive audits, 4,668 bounded instruction fixtures per revision and six portable suites passed. No original binaries or playback altered. [Native trace and verification limits](research/2026-12-29-pmc-reversals.md).

## 2026-12-29 — Running attacks and rope rebound routing (WIP)

Both GAME.OVR revisions verify a running helper which forwards a face-button request only with R1 released, subject to actor flags/state. Native context 3 routes the six assigned directional/face columns to state 13; all 336 wrestler assignments resolve in each revision. State 6 requests RUN_ORP (retail 89 / July 83); conditional state 73 requests RPRN (87 / 81) before a conditional return to state 6. F8 and the opt-in native running/rebound filter report the verified paths (86 records per revision). All six portable suites, both archive audits and 4,520 bounded instruction fixtures per revision passed. No playback or original game files changed; exact repeated bounce timing, reversals and submission/contact chains remain WIP. [Native addresses, controller gates and verification](research/2026-12-29-pmc-running-controls.md).

## 2026-12-29 — Loading-screen controls, L2 targeting and input fallbacks

All twelve original user-supplied prototype/retail loading-screen WEBPs were recovered and [archived unchanged with SHA-256](research/loading-controls-2026-12-29/). Across all six matched pairs, the control wording change is L2 “CHANGE ATTACKER” to “CHANGE OPPONENT”; original disassembly confirms both revisions cycle the target pointer, not the controlled wrestler. Both show Square finisher during grapple and R1 + direction Irish whip. The two identical fallback maps explain duplicate directional ground/standing/corner controls. Both revisions verify conditional R1 run-start latch (state 6). F8 now reports documented face labels, actual table remaps and L2/R1 evidence; two additional native filters separate directly/fallback-routed state-13 assignments from raw context slots. Both original archives, six portable tests and 231 fallback / 192 L2 / 72 run-start fixtures per revision passed. No game assets or playback changed; full running/reversal/contact chains remain WIP. [Detailed comparison, native addresses and evidence limits](research/2026-12-29-pmc-loading-controls.md).

## 2026-12-29 — Controller layout evidence and native contextual filters

Six original user-supplied controller layout screenshots are [archived unchanged with SHA-256 checksums](research/controller-layout-2026-12-29/). Both revisions verify default input masks, grounded face-down (context 5) / face-up (context 6), corner contexts 8/13, conditional R1 Irish whip and the separate weapon state selector (Square drop, Triangle overhead, Circle side swing, X stab). The F8 panel and six **Native controls** filters expose verified PCH assignment and shared-bank paths, with selection conditions and evidence limits. Both full original archive audits and six portable tests passed; no original binaries or animation playback modified. [Controller evidence, complete routing matrix, native IDs and unresolved conditions](research/2026-12-29-pmc-controller-layout.md).

## 2026-12-29 — Native move eligibility and apron routing (WIP)

Both original GAME.OVR revisions contain the same initialized 21-context / 11-input routing table. F8 now reads verified overlay masks and routing bytes and joins the selected animation to its exact 14×10 PCH move slot and required finisher context. All 3,640 contextual move assignments per revision resolve in their own wrestler banks; 28 assignments differ beyond the six-ID insertion. Both revisions directly test default Square for the equipped finisher. Contexts 12/17 have a dedicated shared apron selector; class-5 eligibility changes the inclusive coordinate component limit from 480 (July) to 320 (retail), class 12 uses 640 in both with an additional retail predicate. Six portable tests and both full archive audits pass. No playback or original assets changed; full ring/backstage state naming and runtime contact remain WIP. [Trace, test counts and limitations](research/2026-12-29-pmc-move-eligibility.md).

## 2026-12-29 — Native contextual and opponent taunt selection (WIP)

Both GAME.OVR revisions confirm a conditional opponent-taunt PCH lookup (default Select + R2; normalized masks 0x0800 + 0x1000). Each wrestler has 14 contextual slots and two equipped taunt slots; all 286 contextual and 74 equipped assignments per revision resolve to their own wrestler PMC bank and class 18. F8 lists both sources, selected-bank matches and the safe cyclic inspection lookup. The pending animation flag transfer to the executable mirror bit is now traced and tested. Full archive audits and six portable suites pass. Both main executables confirm the default physical controls, including the July direct Square finisher gate; the follow-up above resolves retail's upstream direct Square gate. No speculative automatic playback, ring restrictions, reversal or contact rules are introduced. [Native trace and limits](research/2026-12-29-pmc-contextual-taunts.md).

## 2026-12-29 — Native mirrored skeletal rotation preview (WIP)

Both executables select a second joint-descriptor map via actor +0x51 bit 0, then negate Y/Z angles after native Q12 interpolation. The Character scene now exposes independent primary and slot rotation mirroring when the executable map is available, with F8 diagnostics; normal playback and fingerprints remain unchanged. Both revisions passed 2,400 native mirror angle vectors each and 14,835 mirrored real-asset poses each, plus six portable regression suites. This is a rotation-only manual preview: native flag dispatch, contact placement, world root mirroring and move chaining remain unverified. [Native trace, controls and validation](research/2026-12-29-pmc-native-mirror.md).

## 2026-12-29 — Native front-end idle sequence correction (WIP)

The newly available original July FLUFF.OVR and retail FLUFF.OVR establish a real revision-specific playback difference: July initializes FEIDLE2 (ID 1), then alternates with FEIDLE1 (ID 0), whereas retail initializes and resets to FEIDLE1. The default 30 Hz July preview now follows the two local clips (165 + 175 = 340 ticks), including automatic idle scene actors; explicit clip selection still plays one record. F8 reports the actually sampled phase. Both original revisions passed the real-asset pose audit, with six portable suites passing. This verifies the front-end scheduler, not gameplay finishers, contact or emulator-rendered poses. [Native addresses, provenance and tests](research/2026-12-29-pmc-fe-idle-cycle.md).

## 2026-12-28 — PMC playback corrections and native parity audit (WIP)

Corrected a reproducible same-sign angle interpolation defect, automatic first-opponent controls and response-role filtering. Manual companion tracks can optionally delay and hold their first/final poses instead of looping; F8 reports actual animated scene tracks, local ticks, root flags and manual transforms. Both supplied original revisions passed full archive and pose audits, and the optional Root travel now applies the verified default-state native per-key Q12 scale/interpolation (still relative preview, not world positioning). Six portable suites pass. The same-sign angle defect has no occurrences in the original banks. No wrestler-specific overrides or original game changes. Native world placement, mirror/contact timing, stateful scaling, submission loops and chained moves remain unresolved; live emulator verification is still unavailable. [Evidence, regression tests and remaining verification](research/2026-12-28-pmc-playback-corrections.md).

## 2026-12-28 — Billy Kidman contextual aerial candidate (WIP)

Kidman and Rey share byte-identical equipped HURAA/HURAA_D records in each revision (61/61 ticks). Kidman's separate 72-tick TBKSHOT (July 315 / retail 321) is referenced in six roster halfwords and has two contextual candidates without victim-role flags. It is also present in four other active wrestler banks; it is not yet verified as the Shooting Star Press. F8 now shows raw contextual PCH offset matches and target action classes/response-role flags. The separate Hogan LEGDROP and both Sting leg-lock assignments were rechecked against the committed fingerprints. Native input dispatch, actual finisher identity and chained playback remain WIP. [Verified comparisons and diagnostic controls](research/2026-12-28-pmc-kidman-context.md).

## 2026-12-28 — Linked response countdown and contact inspection (WIP)

Both original GAME.OVR revisions initialize a context-dependent linked-response countdown (+0xCE = 5) and gate a subsequent pending-to-current action ID transfer. This is not yet verified as a five-frame visual reaction delay. The Character scene now has a per-slot manual response delay (0–255 native 30 Hz ticks), preserving each clip's root/rotation sampling and extending the scene without stretching or restarting the shorter response. Default zero preserves prior behaviour. Static contact calculations, orientation evidence, Hogan's separate LEGDROP and the 30/40 numbered namespace gaps are documented, not guessed into automatic gameplay rules. Both original archives passed the delayed audit (777,005 July and 774,310 retail inspection ticks); Build 135 passed its Windows workflow. [Trace, controls, evidence boundaries and validation](research/2026-12-28-pmc-contact-countdown.md).

## 2026-12-28 — PMC unequal-duration comparison and contextual response trace (WIP)

The optional side-by-side Compare pair preview now accepts a unique verified response record even if its duration differs, retaining both 30 Hz clocks and holding the shorter clip's final pose/root sample through the longer inspection span. The new full pair audit evaluates 1,330 prototype and 1,326 retail strict candidates (all 56 equipped pairs in each); six portable regression suites passed. Native contextual response selectors were verified in both original GAME.OVR files, including the distinct July overlay base. Hogan's equipped PWRSLAM and separate LEGDROP records remain unchanged; actual contact timing, native action chains and legacy ownership are still unresolved. [Trace, tested timing and numbered-slot gap inventory](research/2026-12-28-pmc-response-timing.md).

## 2026-12-28 — Retail / prototype PMC fingerprint census (verified)

Both supplied DATA.BIG files and their respective executables passed the full read-only native audit: **67 PMC banks in each revision, 5,550 prototype and 5,556 retail directory rows, zero rejected decodes**. All 56 equipped finishers and their 56 +14 response candidates have identical stored record bytes except for the native footer ID (+6 retail), and matching decoded fingerprints. Only 25 of the 56 pairs have equal durations. The alternate-bank walking pairs have exact root/timing fingerprints and at most 9 units of rotation difference. Six entire banks are byte-identical, including the five legacy/alternate banks. [Verified census and downloadable metadata crosswalks](research/2026-12-28-pmc-census.md).

## 2026-12-28 — PMC animation identification and comparison (WIP)

Select a PMC record, open **Animation Diagnostics (F8)** and choose **Find matching PMC records**. The editor reads the banks already indexed inside the mounted disc's `DATA.BIG` (including the legacy/alternate banks and imported external PMC files), compares duration, exact timing, rotation and root keys, and separates byte-exact, decoded-exact, near and metadata-only candidates. Bank/record CRC32 and SHA-256 plus versioned timing/rotation/root/decoded SHA-256 fingerprints are copyable from the snapshot. Different record IDs, directory layouts and modes do not prevent a decoded comparison. For full cross-revision inventories, use `MayhemPmcAudit --fingerprints` and `tools/compare_pmc_fingerprints.py`. No game data or playback behaviour is changed. The reported walking and finishing-move examples are candidate comparisons, not automatically assigned moves. [Method, examples and test scope](research/2026-12-28-pmc-identification.md).

## 2026-12-28 — PMC Animation Diagnostics (WIP)

Open **Animation Diagnostics (F8)** from the asset browser or Graphics menu. The optional modeless snapshot reports the selected and model-associated banks, equipped finisher ID, separate roster/CAW titles, record identity and byte range, duplicate IDs, metadata response candidates, 30-tick timing and decoder profile. Refresh manually while playing or paused; copy the read-only report for comparison. Existing preview behaviour and original game data are unchanged. Hogan's reported powerslam/leg-drop discrepancy and the remaining native state and legacy bank investigations are still open; original disc inputs were not available for a new verification run. [Research, diagnostic procedure and test scope](research/2026-12-28-pmc-diagnostics.md).

## 2026-12-27 — Arena Lighting Editor and environment lighting (WIP)

F9 → Graphics → Arena Lighting Editor opens a modeless dedicated window for any validated V16 lighting rig. Independently edit each fixture (or apply one property to all), static yaw/pitch/roll, independent / synchronized sweep, custom RGB, beam angle and length, intensity, haze, rotation and RGB speed (0–10,000%), presets and live preview. Fixture-only mode removes default lighting; total blackout overrides all sources including TitanTron emission and bloom, while the UI remains usable. Ambient colour, exposure and LDR bloom are adjustable. Shared CPU/GPU rendering; no shadow maps, physical volumetric lighting, reflections or PS1 compatibility claimed. [Controls and validation](research/2026-12-27-arena-lighting-editor.md).

**Build 132 — user-tested improved arena lighting:** Doomsday Cage V16 with blue dynamic surface illumination, visible stippled spotlight beams and haze against a darkened arena. This user-supplied PC Asset Viewer screenshot demonstrates the lighting appearance; it does not establish PS1 compatibility or physically accurate volumetric scattering.

![Build 132: blue dynamic lighting, visible spotlight beams and haze on Doomsday Cage V16](Screenshot%202026-12-27%20172419.webp)

**Real-life comparison — WCW Uncensored 1996:** User-supplied archival reference of the original Doomsday Cage, showing pink and white overhead lighting, haze, the three-tier cage, external scaffolding and the WCW target-logo ring canvas. This compares the historical lighting atmosphere and structure with the V16 Asset Viewer reconstruction above; it does not establish exact fixture positions or lighting choreography.

![Original WCW Uncensored 1996 Doomsday Cage with coloured arena lighting and haze](uncensored-doomsday-cage.webp)

## 2026-12-27 — Doomsday Cage V16 animated lighting (WIP)

External V16 P3O/PTL assets now have a validated same-stem .lights rig for six floor and four estimated scaffold fixtures. F9 → Arena lighting offers animated independent or synchronized heads, RGB presets, intensity, speed, haze and visible stippled beams, using shared CPU/GPU scene preparation. [Research and controls](research/2026-12-27-doomsday-cage-lighting-v16.md). PC preview only; the previous PS1 PPF remains unfixed. Windows runtime and 4K FPS require verification.

## Objectives

- Read-only inspection of user-supplied PS1 BIN/CUE and ISO disc images, starting with the USA release (SLUS-00963).
- Import and validate LBA filelists; inventory disc files, nested archives, compression and other encodings.
- Develop format decoders, recursive extraction and lossless round-trip verification where applicable.
- Investigate textures, palettes, meshes, UVs, atlas layout, skeletons, animation and moveset data.
- Build a standalone native C++ Windows editor with asset preview and, once verified, save editing.
- Cross-reference Mayhem assets with the [WCW Backstage Assault Save Editor](https://github.com/khant735/WCW-Backstage-Assault-Save-Editor/tree/native-cpp).

## Research roadmap

| Stage | Status |
| --- | --- |
| Create repository and research baseline | Complete |
| Obtain user-supplied disc image and LBA filelist | Complete |
| Verify disc identity, file boundaries and format inventory | 24/24 root entries matched |
| Decode archives and compression, validate round trips | 11/11 BIGF container rebuilds; payload decoding pending |
| Investigate texture, palette, model and animation formats | SHPP directories indexed; payload decoding pending |
| Build asset cross-reference database | Pending |
| Reverse-engineer Mayhem memory-card save layout and checksums | First options card inspected; field mapping pending |
| Implement Windows GUI and regression-tested editor | Pending |

## Disc inventory

The supplied 24-entry Mayhem PS1 filelist has been indexed. See the [source filelist](resources/disc-index/Mayhem_FileList.txt), [LBA-sorted CSV](resources/disc-index/disc_root.csv) and [initial comparison with Backstage Assault](docs/DISC_INVENTORY.md). The supplied BIN confirms all 24 root entries. See the [verified disc research](docs/DISC_VERIFICATION.md), [exact root inventory](resources/disc-index/root_verified.csv), [893 BIGF members](resources/disc-index/bigf_members.csv) and [1257 SHPP directory entries](resources/disc-index/shpp_entries.csv). A [read-only Python research tool](tools/inspect_disc.py) verifies the archive round trips; five synthetic tests passed. The older inventory is preserved as the pre-disc baseline.

## Rings, backstage areas and save research

Mayhem includes wrestling rings and backstage areas. Both asset classes will be independently indexed, including geometry, textures, collision, venue IDs and potential cross-game compatibility. The first supplied memory-card image contains one active 8 KiB options save with three icon frames. See [arena scope and memory-card baseline](docs/ARENAS_AND_SAVE_BASELINE.md). Game-specific field meanings and arena mappings remain unverified.

## PSXRecomp code research

The USA executable and both overlays have been translated to research C and analyzed as MIPS with upstream PSXRecomp. The [results and PAL comparison](docs/PSXRECOMP_USA.md) and [reproduction helper](tools/prepare_recomp.py) are available. Generated game code is kept local; overlay coverage and runtime behavior are not yet verified.

## Cage model research — 21 December 2026

Retail model ID 175 (`0xAF`) links `cage.p3o` and `cage.ptl`. The original cage and its textures have been restored visually through the native arena loader, and the measured apron-fit patch has been confirmed by the user in DuckStation. This is a visual restoration, **not yet a functional steel cage match**. See the [21 December restoration update](#2026-12-21--unused-steel-cage-restoration-wip) below for the working PPF, undo, dimensions, screenshots and research history. Prototype cage registration and geometry remain unverified.

## Experimental dotGrx P3O/3D rendering — 21 December 2026

*Historical research: these preview modes were superseded and removed from the interface on 22 December 2026.*

A new **opt-in** 3D compatibility path has been added to the native Mayhem asset browser, based on [dotGrx's 2021 WCW Mayhem P30-to-OBJ research](https://github.com/dotGrx/WCW-Mayhem-.P30-to-OBJ). The original coordinate point view, bounded candidate topology view, and read-only P3O audit are preserved. The new modes are **dotGrx quad wire** and **dotGrx textured (UV test)**. These are not yet verified as the game's correct geometry, transforms, pose or texture mapping.

The compatibility decoder reads the observed 0x0163 header, eight-byte signed 16-bit XYZ records, four-byte-based quad indices with dotGrx's C/A/B/D winding, and 52-byte face UV records with its -64 UV normalization. It has explicit file bounds, count limits, repeated-header limits, invalid index rejection and a bounded software rasterizer with depth testing. Model-to-PTL associations use the existing `FILESYS.BIG/linkinfo.pln` table (or same-stem PTL fallback). When `MOTEX.BIG` is selected, the model view now lists decodable TIM entries from the paired PTL; the chosen TIM can be previewed on the experimental quads. The selected texture is **not automatically the correct material for every face**: original PS1 texture pages, CLUTs, UV wrapping, multi-texture assignments, group/joint placement and animation remain to be resolved. Texture names remain individually selectable for inspection. No disc bytes are changed.

To test, load a retail or prototype disc, open `MOTEX.BIG`, select a `.p3o` model, then select **dotGrx quad wire** to check its silhouette or **dotGrx textured (UV test)** and change the TIM selection. Orbit with yaw/pitch and zoom controls, and click **Report** for decoded counts and caveats. Compare `ring.p3o`, `cage.p3o`, `mayhemh.p3o` and character models against the game and existing screenshots. Invalid/unsupported structures must report an error rather than invent triangles. See [P3O compatibility decoder](native-cpp/p3o_dotgrx.hpp), [synthetic regression tests](native-cpp/p3o_dotgrx_test.cpp), and [earlier P3O investigation](research/2026-12-21-p3o-viewer-probe.md). A Windows GitHub Actions build is required to confirm compilation; no claim of real-disc visual accuracy is made from synthetic tests.

## Cross-game compatibility

Mayhem and Backstage Assault will maintain independent wrestler, costume, part, move, arena and save mappings. Numerical IDs and filenames are not evidence of equality. Atlas construction, mesh formats, skeletons and animation formats must be verified independently.

Compare individual decoded texture layers before atlas assembly. Record exact hashes, palette-normalized or pixel comparisons, model topology and UV differences, and animation structure. Classify assets as exact matches, compatible after verification, requiring conversion, exclusive, incompatible, or unverified. Each mapping should include its source path, LBA, ID, hash, evidence and test status.

First investigation targets: Rick Steiner, Chris Jericho, Juventud Guerrera and Curt Hennig, based on the Backstage Assault experimental CAW research. Similarity alone is not proof of shared assets.

## Data and preservation

Keep original disc images, game binaries, copyrighted assets and personal save files out of the repository. Use locally supplied copies for research. Publish original tooling, metadata, documented findings and synthetic test fixtures. The disc inspector must be read-only. Save editing remains disabled until the game-specific layout is independently verified; preserve unrelated data and work on copies.

The Mayhem project is separate from Backstage Assault development to avoid regressions in the existing editor. Shared code will be considered only after its compatibility has been established.

## Debug Menu (DBGMNU) — 20 December 2026

![In-game DBGMNU camera editor](DBGMNU.png)

A new in-game debug menu, **DBGMNU** (short for Debug Menu), has been developed for the USA retail PlayStation release (SLUS-00963). Press **SELECT** during a match to open the menu instead of using the normal START pause menu. DBGMNU uses the game's existing pause system and reclaims code space previously occupied by the stamina and momentum diagnostic text displays, enabled by the `PRNTSTMN` and `PRNTMMNTM` passwords. The normal stamina and momentum meters are retained. No cheat password is required to open the patched debug menu.

The current R4 build supports selecting, locking and editing **all 76 native camera presets (P0–P75)**. All 76 were successfully locked and edited in gameplay by the project owner. The original automatic camera system remains available.

### Controller navigation

| PS1 button | Function |
| --- | --- |
| **SELECT** | Opens DBGMNU during gameplay; press again from either menu page to close it and resume the match. |
| **D-pad Up / Down** | Moves the highlighted selection between menu rows. |
| **D-pad Left / Right** | Changes the selected preset or parameter; also toggles HUD ON/OFF on the main page. |
| **Cross (X)** | Toggles the HUD, opens CamEdit, switches between AUT and LCK on the preset row, or activates a reset option. |
| **Triangle** | Returns from CamEdit to the main DBGMNU page. |
| **START** | Opens the original pause menu during normal gameplay. |

Single button presses are used; no button combinations or long presses are required. SELECT retains its original front-end behaviour, including going back one screen in the game's main menus.

### Menu colours

| Colour | Meaning |
| --- | --- |
| 🟣 Magenta | DBGMNU / menu title. |
| 🟡 Yellow | Current highlighted selection. |
| ⚪ White | Unselected menu options and ordinary parameter labels. |
| 🟢 Green | HUD enabled (ON). |
| 🔴 Red | HUD disabled (OFF). |
| 🔵 Cyan | Live camera HUD, positioned above the normal health/momentum bars. |

The yellow selection highlight takes priority over the red/green HUD status colour while that row is selected.

### Camera options

| Option | Description |
| --- | --- |
| **HUD ON/OFF** | Shows or hides the active preset number and live X, Y, Z camera coordinates above the normal gameplay HUD. |
| **CamEdit** | Opens the camera preset editor. |
| **AUT** | Automatic mode: the original game chooses presets according to location, tracking, moves and other events. |
| **LCK** | Preset Lock: forces the chosen preset rather than allowing the automatic selector to replace it. Native tracking and rotation can still occur. |
| **P0–P75** | Selects one of the 76 camera presets. Left/Right wraps through the list. |
| **X** | Horizontal X-axis position or offset (left/right). |
| **Y** | Vertical position or offset (height). |
| **Z** | Depth-axis position or offset (forward/backward). |
| **Yaw** | Horizontal rotation around the vertical axis; a full turn is 65,536 native angle units (360°). |
| **Ptch** | Pitch: upward/downward viewing angle, expressed in native angle units rather than degrees. |
| **Zoom** | Projection-distance parameter, controlling the apparent zoom rather than physically moving the camera. |
| **Reset P** | Restores all six editable parameters of the selected preset to their original defaults. |
| **Rst All** | Restores all edited presets to their original defaults. |

In CamEdit, Left/Right changes X/Y/Z by 64 native position units, yaw/pitch by 256 native angle units and Zoom by 8 projection units per press. Some presets use relative offsets and tracking rather than absolute world positions; the live HUD can therefore differ from the base values shown in the editor.

**To force a different camera:** open DBGMNU, select CamEdit, choose a preset on the first row using Left/Right, and press Cross to change AUT to LCK. Press SELECT to resume gameplay. Return to AUT with Cross on the same row to restore normal automatic camera selection. Resetting parameters does not disable Preset Lock.

Edits are retained in RAM across matches but are cleared by a cold boot. Preset Lock is not the same as Freeze Camera: the selected camera may continue to move, track wrestlers, rotate or zoom. Freeze Camera, Free Camera and memory-card saving/loading of edited presets are planned features, not part of the current R4 build.

### Observed camera presets

| Preset | Observed behaviour or location |
| --- | --- |
| P2 | Inside the wrestling ring. |
| P12, P19, P20, P41, P42, P50 | Ringside / outside the ring. |
| P38, P39 | Entrance ramp. |
| P14, P15, P17, P18 | Backstage areas. |
| P56 | Continuously rotates through 360° while locked. |

These are observations from gameplay, not a complete map of the engine's camera assignments. P56 appears to be an orbital, tracking-style camera; it may have been intended for an entrance, victory celebration or another cinematic sequence. Its original intended use has not been confirmed.

### Discovery of camera.dat and the original camera system

During the disc asset investigation, a plain-text file named `camera.dat` was discovered inside `DATA.BIG`, measuring 1,122 bytes. It contains 30 named camera configurations, including `Joys`, `Play`, `Game`, `Tur1`–`Tur4`, and numbered `M` and `P` entries.

Its header describes the intended data fields: camera name, X/Y/Z position, X/Y/Z facing, transition frames and distance. This suggests that the file was used for prototyping or tuning camera framing, movement and transitions during development.

Further research using the disassembled USA executable and gameplay RAM dumps revealed:

- The retail game contains **76 compressed built-in camera records**, each expanding to 156 bytes. They are separate from the 30 named text configurations in `camera.dat`.
- The retail executable contains a camera-loading message referring to the memory card, an internal save name of `WCWCAM` and the title `WCW Camera Note`.
- Native save/load code for a 2,048-byte camera-specific payload survives, including version and checksum validation. The identified retail menu callers do not activate that camera save type.

Together, these findings suggest that the developers may have been able to load and test camera configurations using a memory card during development. The original text parser, camera-note payload format and mapping between the 30 text entries and 76 retail presets have not been recovered. It is therefore not yet established whether the memory card stored `camera.dat` verbatim or a different compiled camera representation.

The planned DBGMNU memory-card feature will build on the surviving camera-note routines where possible, allowing edited presets to be saved and restored without replacing the original automatic camera system.

### Patch and further research

**Recommended for a clean USA retail disc:** the standalone R4 patch combines V8E, R1/R2, R3 and R4 into one installation. No previous patch or cheat password is needed.

- [DBGMNU R4 Standalone PPF](patches/Mayhem-USA-DBGMNU-R4-Standalone.ppf) — apply once with PPF-O-Matic to a backup of an unmodified USA SLUS-00963 MODE2/2352 BIN.
- [DBGMNU R4 Standalone Undo PPF](patches/Mayhem-USA-DBGMNU-R4-Standalone-Undo.ppf) — restores every byte changed by the standalone patch to its original retail value. Use only on the standalone-patched copy, not on a disc with additional overlapping modifications.
- [Standalone build and verification](research/dbgmnu-standalone-r4.md)

The standalone pair is byte-identical in its effect to the previously tested staged installation and passes offline round-trip verification against the original retail executable and overlay. It is an emulator-targeted, data-only PPF; raw sector EDC/ECC is not regenerated in the distributed files. A local full-BIN builder can generate a sector-repaired pair. A fresh emulator gameplay test of the combined PPF is still recommended.

For users already running V8E + R2 + R3, the older [incremental R4 patch](patches/Mayhem-USA-Camera-Resident-R4-Preset-Lock.ppf) and [incremental undo](patches/Mayhem-USA-Camera-Resident-R4-Preset-Lock-Undo.ppf) remain available. Its undo restores R3 only. See the [R4 technical research](research/camera-resident-r4.md).
- [R3 camera editor and parameter controls](research/camera-resident-r3.md)
- [Retail camera and HUD investigation](research/camera-debug-retail-trace.md)
- [Camera memory-card format research](research/camera-memory-card-format.md)
- [Camera parameter override prototype](research/camera-override-prototype.md)

Use a backup of the correct USA retail BIN and cold boot after patching. Disable the fixed-address Secret Areas GameShark code before loading a match; leaving it active can corrupt unrelated gameplay data and cause slowdown or freezes.

## Development updates (newest first)

### 2026-12-24 — External Asset Tester

**GUI correction after build 127:** use the visible **Import external files...** button beneath the main toolbar, choose the category in the adjacent dropdown, or right-click a category and choose **Import files here...**. Drag-and-drop now targets the category under the cursor (otherwise the dropdown category). Dedicated Reload, Remove selected asset and Clear external assets buttons work without a mounted disc. Import is a direct command; advanced options use a normal modal selector rather than a nested popup. The source files are never deleted. Windows CI now exercises the actual window, command routes and child-window drop handling using synthetic TIMs.


The **External Assets** menu and workspace accept loose .p3o, .ptl, .tim, .shpp, .psh, .pmc, .pmo and .pal files (case-insensitive). Import or drag files into Wrestlers, CAW Parts, Arenas, Backstage Areas and Weapons / Props; same-stem associations and explicit links, indexed CAW overlays, CLUT/material overrides, read-only reload and first-import/current comparison are supported. Uses existing renderer, animation, 67-slot scene and export paths where compatible. PMO requires a matching PMC timeline; arbitrary geometry and game injection are not supported. See [External Asset Tester workflow, format limits and tests](research/2026-12-24-external-asset-tester.md).

### 2026-12-24 — Reconstructed CAW Wrestlers: Damian and Super Calo

Under **MOTEX.BIG → Create a Wrestler → Composed CAW templates → Reconstructed CAW Wrestlers**, two new provisional CAW combinations use the original named parts from the mounted PSX archives: Damian (11 records) and Super Calo (3 records). These are editor-defined appearances, not recovered original presets or newly playable PS1 roster entries. Generic BARE 1 components fill the unassigned areas (Damian footwear; Super Calo torso, arms and footwear); Large/bald/CLUT 1 is provisional.

The new group supports three native bodies, hairstyle selection, six working skin CLUTs, manual PMC/roster idle animation, every scene slot, the existing optional CAW fill, and local bind-pose OBJ/MTL/PNG material export. Prototype mohawk remains unavailable because its decoded native replay differs. Existing fixed templates and original assets remain unchanged. See [native selector evidence and verification](research/2026-12-24-caw-reconstructed-wrestlers.md).

### 2026-12-24 — Selectable CAW template body types and hairstyles

Composed WASP, BIONIC, INVISIBLE, GRID, MAYHEM, SAMURAI, DEATH, DIABLO, HILLBILLY, NUKE, CICLOPE and REF previews now support independent Small (LU), Large (AT) and Powerful (PO) geometry and native hairstyle selection. Expand a preset under **MOTEX.BIG → Create a Wrestler → Composed CAW templates**, or choose CAW body and Hair in the 67-character scene dialog (including the primary CAW, all 59 opponents, four commentators and three referees). Large/bald remains the default. Fill opponents copies the chosen variant; Fill roster keeps CAWs optional.

The retail native hair setter and compositor were replayed for all eight styles, using the original supplied archives. Close-shaven hair changes the head plane without changing the mesh; numbered hair meshes bind the separate hair material where applicable. All **288 retail configurations** and **252 prototype retail-reference configurations** passed original-file composition and geometry/material checks. Prototype Mohawk is explicitly unavailable: its `hg17` plane is 64 × 96 instead of the required 32 × 64. Both revisions also passed a 67-distinct-CAW animation/scene assembly audit. No original game assets are committed; this is an editor preview, not new in-game functionality. Independent prototype hair-dispatcher verification and interactive visual validation remain WIP.

- [Body/hair selector, native replay, revision limits and verification](research/2026-12-24-caw-body-hair-variants.md)

### 2026-12-24 — Fully composed CAW template previews and REF scene support

All twelve fixed CAW appearances (WASP, BIONIC, INVISIBLE, GRID, MAYHEM, SAMURAI, DEATH, DIABLO, HILLBILLY, NUKE, CICLOPE and REF) can now be selected from **MOTEX.BIG → Create a Wrestler → Composed CAW templates (virtual previews)** and in any of the 66 additional scene slots. The three referee slots default to REF; enable their Visible checkboxes. The primary character may also be a composed CAW. CAWs remain optional in Fill roster, as do jobbers, developers and duplicates. NONE remains an inherited state rather than a fixed template.

The bounded native retail compositor replay verified ten indexed material planes per preset; all 120 resulting planes and their working CLUT match the prototype source archives byte-for-byte. The prototype is labelled a retail-reference composition until its native preset dispatch is traced independently. A verified palette pointer offset of +1 restores skin visibility in REF; the original Large/bald AT geometry is the editor's chosen default, not a fixed native body selection. Original geometry, UVs, archives and regular exports remain untouched. Virtual preview nodes are not disc files and have raw/OBJ exports disabled.

The original data audit exercised the three composed REF defaults, four actual commentators, weapons and native response playback through 67 total characters in both revisions. See [composed CAW research, material bindings and reproducible tests](research/2026-12-24-caw-composed-previews.md). Earlier research sections describe their historical checkpoint rather than the current availability.


### 2026-12-24 — Native CAW body and hair geometry / working palettes

Both original executables use the same CAW body/hair model selector: **Small (LU), Large (AT), Powerful (PO)**, each with a shared bald/close-shaven base and six distinct hair meshes. The 24 selector combinations map to 21 complete P3O models per revision, all checked against the original archives and the supplied LINKINFO table. The MOTEX browser displays these native body/hair names. Named presets such as REF, WASP and BIONIC use runtime texture composition, not separate preset-named geometry.

Both audited CAW_PSX texture previews now distinguish raw CLUTs from actual working palettes. Retail loads all.pal and prototype loads individual palN.tim files; both copy base palette 0 and replace only colours 2–33 from the selected raw CLUT. All seven derived palettes are byte-identical between the original revisions. This does not change raw palette inspection or export. The native indexed layer compositor uses index 1 as the skip/mask value. A complete, verified REF or other named preset preview still requires decoding the remaining layer-specific operations and palette assignment; the named assemblies are not falsely enabled. See [native geometry selector and palette research](research/2026-12-24-caw-native-model-selector.md).

### 2026-12-24 — 67-character renderer benchmark / World War III (WIP)

![Fully rendered 67-character roster benchmark before further roster additions](Screenshot%202026-12-24%20031937.png)

*The fully rendered roster before further character additions, with 67 character models displayed simultaneously in the WCW Mayhem 3D previewer.*

This experimental renderer stress test was developed as a benchmark for a future **60-wrestler World War III (WW3) match update**, inspired by WCW's three-ring, 60-man battle royal. Rendering 67 characters at once provides a test workload beyond the intended 60 competing wrestlers, allowing additional scene capacity for supporting characters such as commentators and referees.

The benchmark is intended to evaluate simultaneous model rendering, texture handling, animation processing and overall performance as development progresses. The target animation rate is 30 FPS; no measured frame rate is claimed from this screenshot alone. This is a work-in-progress PC previewer demonstration, not a functional 60-wrestler match or confirmation that the original PlayStation engine supports that capacity.

### 2026-12-24 — 67-character scene controls and CAW preset sources

The **Scene (67)** editor now reserves one primary wrestler, 59 independently selectable opponents, four commentary slots, and three referee slots. The commentary defaults are the original **Mean Gene Okerlund, Eric Bischoff, Jimmy Hart and Doug Dellinger** models. Support slots start hidden and in revision-specific roster-idle mode; enable Visible to activate them. Every slot can instead select any available compatible character, native response, manual PMC track or bind pose. The three referee slots reserve **CAW REF**, not Ric Flair or an invented replacement; REF is not renderable until native CAW assembly is verified. Any available wrestler may currently be selected in those slots.

**Fill roster** fills only the 59 opponent slots, includes Wolfpac Sting and Crow Sting as separate appearances, includes masked and unmasked Rey wherever the source revision has both, and includes the hidden Meng and Tokyo Magnum models by default. True aliases (GO/BG and SY/SR) are deduplicated, preferring the animated model. With Goldberg selected the prototype supplies 52 distinct opponents, retail 53. Four independent opt-in boxes are **Jobbers (test-case)** (SJ/TF; identities unconfirmed), **Developers** (Tom Angus, TA_psx.p3o; Nolan Nelson, nn_psx.p3o, both user-confirmed), **Include available CAWs** (existing wireframe model) and **Allow duplicates** (cycles to 59). All are off by default and affect automatic fill only; every available character remains manually selectable in every slot. Commentary/referee assignments are unaffected by Fill roster and Fill opponents.

CAW archive filtering now includes the twelve named fixed-preset source sets (WASP, BIONIC, INVISIBLE, GRID, MAYHEM, SAMURAI, DEATH, DIABLO, HILLBILLY, NUKE, CICLOPE, REF). The filters show the verified retail base package and scoped selector keys, or identical retail-reference candidates in the prototype, without claiming a composed character. NONE inherits the current base. All 12 fixed retail presets now have confirmed source coverage in the uploaded original CAW_PSX.BIG. REF resolves all 21 ordered texture-layer references; all 21 corresponding keys also have identical decoded content in prototype CAW_PSX.BIG (not proof of equivalent native preset dispatch). Full CAW geometry/material compositing, palette selection and prototype preset dispatch remain WIP; no missing textures are reconstructed or substituted. See [ordered preset audit and roster corrections](research/2026-12-24-roster-preset-source-audit.md).

Both original revisions passed 67-character scene stress checks including native weapon/response playback, the four actual commentary models playing their FE idle, and explicit regular wrestler selections in the referee slots. The real CAW REF body is **not** included in that stress test. See [67-character controls, source mappings and verification](research/2026-12-24-pmc-scene-67-caw.md). No actual PS1 match capacity or end-to-end 30 FPS GPU guarantee is implied.

### 2026-12-24 — 59 independently selectable opponents (60-wrestler preview)

Select a skeletal wrestler and open **Opponents (59)**. Each slot can independently select any compatible available wrestler/costume (including duplicates), automatic native response, manual PMC record, roster idle or bind pose, plus XYZ, yaw, visibility, prop attachment and root travel. Fill all, Fill roster, Auto-arrange, Clear all and Save scene support larger scenes. Unused slots are inactive; by default slot 1 gains an automatic same-wrestler partner only when a native response ID resolves. Select any other wrestler in slot 1 to replace it.

The 30 Hz scene clock preserves attacker and response durations (e.g. retail BATSWNG 149, 23 ticks → FRHDHIT 281, 30 ticks; prototype 143 → 275). Shorter reactions hold their last frame; native hit delay and contact alignment remain WIP. Rendering reuses shared texture sets, decoded clips and identical per-frame poses, and caches immutable filtered material data. Local audits exercised 2, 4, 8, 16, 32 and 60 wrestler scenes in both original revisions, plus duplicates, with attached weapons. This is a previewer scene, not a 60-player PS1 gameplay claim. See [scene research, usage and CPU timings](research/2026-12-24-pmc-multi-wrestler-scene.md). Full hardware instancing, culling and measured Windows GPU FPS remain future work.

### 2026-12-23 — Weapon and prop PMC / PMO previews

The original weapon motions are split between **wpn_pw.pmc** (wrestler motion) and **wpn1_pw.pmo** (rigid prop rotation). Retail and July prototype each have 26 matched weapon tracks, seven wrestler response-only records, and one additional PMO championship belt track matched to VICPOSE in base_pw.pmc. IDs shift by six; the motion data are unchanged.

Mount the disc and select **bat.p3o**, **bat2.p3o**, **chair.p3o** or **tt_belt.p3o** in Props / Weapons to preview standalone rotations. Select a wrestler and wpn_pw.pmc (or VICPOSE in base_pw.pmc for the belt) to preview the prop alongside the actor, synchronized at 30 ticks/s. Toggle **Show prop** to inspect the wrestler alone. The native PMO angular decoder, X–Z–Y fixed-point rotation and joint 7/17 midpoint rule inform the preview; the retail model slot is resolved through the disc's LINKINFO when available. Existing manual playback, renderers, filters and bind-pose OBJ export are retained.

Both original archives passed 27/27 PMO tracks, 2,048 synchronized pose checks each, and the scalar decoder matched all 65,536 inputs in each executable. All 18 prop model/texture pairs were audited; only belt geometry differs between revisions. See [the full weapon/prop research and animation comparison tables](research/2026-12-23-pmc-weapon-props.md). Attachment remains a model-space approximation; exact per-prop state dispatch, dropping/throwing, opponent contact and prototype overlay mapping remain unverified.

### 2026-12-23 — Revision-specific roster idles and native fixed-point PMC transforms

Skeletal wrestler previews now automatically select and play **FEIDLE1 (retail, local ID 0)** or **FEIDLE2 (July prototype, local ID 1)** from the mounted disc's identical fluff.pmc bank. The Goldberg reference recordings 223819 (retail) and 223622 (prototype) show the predominantly forward-facing retail stance and the prototype's sideways/down/up head motion; local textured renders reproduce these broad pose differences. Both animations remain manually selectable, and the wrestler's gameplay bank, bind pose, pause, stepping, filters, optional root travel and existing renderers remain available.

The preview now uses native Q12 angle interpolation, rounded integer sine/cosine, the separate root X–Z–Y and non-root X–Y–Z matrix paths, fixed-point hierarchy composition and integer anchor transforms. The elapsed-time playback clock targets 30 ticks/s; FEIDLE1 is 175 ticks (5.833 s) and FEIDLE2 is 165 ticks (5.500 s). The native matrix and interpolation routines in both executables matched 1,000 local matrices, 1,000 root matrices and 1,000 interpolation vectors each, with all sine/cosine entries verified. Both revisions passed 1,360 Goldberg idle pose checks and 29,670 wrestler-bank pose checks each.

See [the revision-specific idle and transform research](research/2026-12-23-pmc-roster-idle-transforms.md) and [the executable audit](tools/verify_pmc_matrices.py). In-game selector sequencing in the prototype, mirroring, transitions, exact root placement, paired-move contact alignment and pixel-perfect pose/timing parity remain unverified; the FEIDLE2 female-pose theory is not established. The older preview instructions below describe their historical behavior.

### 2026-12-23 — Prototype native PMC decoder verification

The uploaded July PSX.EXE confirms the native unpacker, normal/mirrored 20-channel lookup tables, 336 base rotation scale and 564-ID loader bound. Unlike retail, the July interpolation routines do not contain the four special move-ID scale overrides; only joint 1 uses 364. The viewer now selects the verified July profile by guarded native instruction checks rather than relying on the earlier experimental probe. Retail gameplay scaling and its 570-slot namespace remain intact.

All **5,550 prototype and 5,556 retail PMC records** now decode. Four legacy BA/LM/SR records retain their original IDs 571–573 without being assigned gameplay metadata; four numbered compact animfe records use the native unpacker's default shift 12, with their original loader path still unverified. The executable unpackers agreed with 13,800 angle-component comparisons per revision across ten actual clips, including all eight recovered records. All 56 prototype skeletal roster models passed 29,670 sampled pose checks again using the verified profile.

The six added retail base-bank records are FRSTHIT (68–70), FRHDHIT (71), BKHITV (72), and BKHDHIT (73), all class 0. Both native 56-entry wrestler prefix and model selectors match between revisions. The mirrored channel lookup is verified and retained in the profile; the existing preview still uses the normal permutation (original mirroring signs and interpolation remain WIP). See [native executable trace and recovered records](research/2026-12-23-prototype-pmc-native-verification.md) and [reproducible instruction-level audit](tools/verify_prototype_pmc.py).


### 2026-12-23 — July prototype PMC animation selection and playback (WIP)

The unavailable animation dropdown was caused by an explicit retail-only guard in the native browser, not missing animation assets. The July prototype now loads its own 67 PMC banks from DATA.BIG, including FEIDLE1/FEIDLE2, and exposes the same skeletal-model bank/record selector, 30 ticks/s playback, stepping, category/move-type/participant filters and candidate paired poses as retail. Its 564-slot PCH is distinct from retail's 570-slot table: DBLXHND is prototype ID 373, retail ID 379. The viewer retains native IDs and response assignments and translates only verified semantic-rule candidates.

The initial compatibility preview decoded 5,542 of 5,550 prototype records versus 5,548 of 5,556 retail. The subsequent executable verification above supersedes that limitation: all records now decode, with alternate/legacy playback explicitly labelled. All 56 prototype skeletal roster models passed 29,670 sampled-pose checks across 4,945 own-bank clips. The Goldberg group opens GO_psx.p3o (skeletal) by default and retains BG_psx.p3o as a clearly labelled static resource. The actual default idle is FEIDLE1 retail / FEIDLE2 prototype; filtering a bank retains its current playing clip when it remains visible. Masked Rey is not present in this prototype.

Open the prototype CCD/IMG or disc image, select a skeletal wrestler under MOTEX.BIG, choose a PMC record and click **Play PMC**. Bind pose was the initial view at this stage; the newer revision-specific idle update supersedes this. See [prototype PMC research and validation](research/2026-12-23-prototype-pmc-preview.md), [record audit](native-cpp/pmc_audit.cpp), [actual-model pose audit](native-cpp/pmc_pose_audit.cpp), [codec regressions](native-cpp/pmc_motion_test.cpp) and [catalogue regressions](native-cpp/pmc_catalog_test.cpp). Windows in-app visual verification remains outstanding.


### 2026-12-23 — Classic Nitro and Mayhem arena geometry comparison

The user's observation that `nitrob.p3o` looks almost identical to `mayhemb.p3o` is supported by the original USA retail assets. The two B models have the same outer bounds, lie entirely at Y = 0 and contain **no textured face packets or named materials**. Their planar surface footprints overlap by approximately **99.856%** at a 4096 × 4096 sampling grid, even though Mayhem uses significantly fewer polygons.

| Model component | Classic Nitro vertices / faces | Mayhem vertices / faces | Shared XYZ records | Identical polygon geometry |
|---|---:|---:|---:|---:|
| B | 93 / 86 | 39 / 32 | 34 | 3 |
| H | 429 / 262 | 495 / 290 | 156 | 49 |
| L | 171 / 84 | 192 / 99 | 142 | 54 |

![Colour-coded aggregate polygon and floor footprint comparison](research/images/arena-comparison-2026-12-23.png)

The B component has been substantially retessellated, whereas all 54 exact shared L polygons retain their original corner-associated UV coordinates with different material names. H retains 49 exact polygon records, 22 with matching UVs, and increases from two to ten geometry groups. Classic Nitro is uniquely similar among all 17 arena families tested; the other 15 non-Mayhem, non-Classic-Nitro arena H/L models share no exact polygon keys with Mayhem. The evidence strongly supports a shared design lineage with geometry edits and retexturing; the original direction of development is not proved.

The H/L PTL index records distinguish texture packages (7 → 9 entries for H, 7 → 7 for L). Both TitanTron PSHs contain ten 64 × 64 frames, but none of their encoded frame records match. Earlier prototype Mayhem H exports show 603 vertices and 417 polygons (retail: 495 and 290); all nine named decoded texture images match retail pixel-for-pixel. These earlier export-based observations have now been confirmed and substantially extended using the supplied raw prototype MOTEX.BIG (see below).

See [the detailed geometry, texture and prototype research](research/2026-12-23-classic-nitro-mayhem-arena-comparison.md), [aggregate data and hashes](research/arena-comparison-2026-12-23.json), [read-only comparison tool](tools/compare_arena_assets.py) and [six passing synthetic regression tests](tools/test_compare_arena_assets.py). The original game files, existing patches and renderer were not modified.

#### Raw prototype MOTEX.BIG follow-up — 23 December 2026

The supplied 13,305,573-byte prototype archive contains 452 members, of which 368 are SHA-256-identical to the USA retail index. All three Classic Nitro B/H/L models, both of its H/L texture packages, and the Mayhem B model and L texture package are unchanged across builds. Mayhem H geometry was significantly simplified from **603 vertices / 417 polygons to 495 vertices / 290 polygons** (127 fewer polygons, 30.46%). 272 exact face keys survive; 268 also retain the same corner UVs and material name. Prototype Mayhem H shares 91 exact polygon keys with Classic Nitro compared with 49 in retail, while B and L matching remains unchanged.

The two retail-exclusive MOTEX members, `mr_psx.p3o` and `mr_psx.ptl`, have been user-confirmed as Masked Rey Mysterio's model and texture package. Their absence from the prototype identifies them as late-development character asset additions, consistent with the missing or incorrect masked appearance in that build. This does not establish when the character code or password unlock logic was implemented.

![Prototype-to-retail Mayhem geometry reduction and Classic Nitro correspondence](research/images/arena-build-comparison-2026-12-23.png)

**Mayhem L is a material-slot change, not a geometry change:** all 192 vertices, 99 polygons and UV coordinates are unchanged. Exactly 66 bytes differ, exclusively primary texture slot IDs: 2 ↔ 3 and 4 ↔ 5. The same slot permutation appears in Mayhem H's retail exported texture directory order. All nine prototype H TIMs match the corresponding previous retail decoded RGBA images pixel-for-pixel. Mayhem H contains an animated-jumbo placeholder TIM identical to Classic Nitro H; the six other corresponding stage textures have different palettes, indices and rendered pixels.

A significant texture-link clue: Mayhem L's primary IDs agree with the H texture name order on all 85 textured polygons, but with the actual L PTL order on only 53/85 prototype and 19/85 retail. Native loader/link-registry confirmation is still required before altering preview binding logic. This strengthens the shared Classic Nitro design lineage and shows Mayhem-specific H optimization after the prototype, but does not prove which original model was authored first. Raw retail Mayhem H PTL and prototype DATA.BIG are still needed for complete cross-build TIM/palette and animated PSH comparisons.

[Raw prototype research and chronology](research/2026-12-23-prototype-nitro-mayhem-build-comparison.md) · [Aggregate hashes and results](research/arena-build-comparison-2026-12-23.json) · [Read-only cross-build comparator](tools/compare_arena_builds.py) · [Regression tests](tools/test_compare_arena_builds.py). Ten tests passed; game files, renderer and patches are unchanged.

### 2026-12-23 — Native high-resolution 3D rendering and diagnostics

The former GPU presenters rasterized the mesh into a fixed 512 × 512 colour/depth target and stretched that image even in fullscreen. This capped geometric detail independently of the monitor resolution. All four direct GPU paths now allocate the selected internal target, and the software renderer uses the same resolution planner. The application is per-monitor DPI-aware; a 4096 × 2160 DCI display at 300% scaling uses physical pixels for 3D rendering, not the virtualized desktop size. The UI continues to scale in logical pixels.

Open **Graphics (F9)** in the model preview or fullscreen:

- **Resolution:** auto physical viewport, 240p, 360p, 480p, 720p, 1080p, 1440p, 4K, 6K, 8K, 12K, 16K, or custom dimensions. Choose monitor, 4:3, 16:9 or DCI 256:135 aspect. Fixed presets use the selected aspect (e.g. 16K DCI is 16384 × 8640). Letterboxing preserves geometry.
- **SSAA:** off or 1.5×–4× per axis. 4K DCI with 2× supersampling is 8192 × 4320; 4× requests 16384 × 8640. The presentation pass integrates fractional pixel coverage when downsampling, using bounded stratified sampling for reductions above 7×.
- **Anti-aliasing:** independent 2×/4×/8× native MSAA on Vulkan, OpenGL, DX11 and DX12 when supported; optional FXAA-style directional post-filter on all five renderers. Software uses SSAA/FXAA rather than pretending to have hardware MSAA. You can combine them, but the cost multiplies.
- **Texture filtering:** Nearest, Bilinear, Bicubic and explicit Trilinear (bilinear plus mip-level blending). The existing anisotropic control and filtered wrestler UV regions remain in use. Original textures, geometry, static bind pose and PMC decoder are unchanged.
- **VSync:** Vulkan FIFO or immediate/mailbox when available, WGL swap interval, DXGI present interval. Software has no direct swap interval. Windows composition can still synchronize output.
- **Diagnostics (F10):** off, compact, detailed. Displays renderer/device, actual internal and displayed dimensions, measured present/update cadence, CPU frame duration, requested vs allocated MSAA and resolution, SSAA, FXAA, DPI, target memory estimate, DXGI process local-memory usage/budget where available, and optional Windows GPU-engine/dedicated-memory performance counters. Unavailable counters are labelled unavailable, not fabricated; CPU frame duration is not a GPU timestamp.
- **F12 / Export PNG:** renders a software reference of the displayed model pose at the actual internal dimensions, with the chosen texture filtering and optional FXAA. This is not GPU framebuffer readback and does not reproduce native MSAA. Large exports require sufficient free RAM and may take time.

PMC playback retains the independent 30 ticks/s elapsed-time clock. A slow renderer skips stale poses rather than slowing the animation. Camera drag updates are coalesced toward 30 FPS; static previews remain event-driven. The colour-wash timer targets approximately 30 FPS. The default is auto, SSAA 1×, MSAA off, FXAA off and VSync on; try DCI 4K with 2× MSAA or 1.5× SSAA before 16K on an RX 580. 16K capability is not a guarantee of 30 FPS.

Target allocations are checked against device dimension/sample capabilities and conservative memory budgets. DX/Vulkan use adapter/heap estimates (DXGI budget where available); OpenGL starts with a 2 GiB target budget. The software rasterizer is limited to 32 Mi pixels interactively. A single-sample 16384 × 8640 GPU colour + depth pair alone estimates 1.05 GiB, excluding driver, swapchain and texture allocations. If necessary the planner reduces MSAA and then resolution; the OSD reports the actual choice. A GPU failure falls back to software and reports the reason. The renderer is still WIP: physical GPU validation on the user's 4K screen is required.

Regression coverage: [resolution and downsample test](native-cpp/p3o_resolution_test.cpp), existing P3O geometry, seam/mip, PMC, and shader tests. Build artifacts are published by the [Windows native build workflow](https://github.com/khant735/WCW-Mayhem-Save-Editor/actions/workflows/windows-native.yml).

### 2026-12-23 — Wrestler PMC ownership and filtered texture seams

Retail wrestler models now select their own gameplay PMC bank by default, using the mounted disc's roster-code/model-selector join. Goldberg uses GO rather than BG, Stevie Ray uses SY rather than SR, both Rey Mysterio models use RM, and the two Sting models retain separate WS/ST banks. DATA.BIG groups wrestler PMC banks by roster identity and leaves shared/unassociated banks separate; BA, LM and SR remain unassigned by the native loader. All banks, including fluff.pmc with FEIDLE1/FEIDLE2, remain manually selectable. Bind pose was the initial view at this stage; superseded by the revision-specific idle update.

The two user screenshots showed bright centre-body joins with bilinear/bicubic filtering. The preview now isolates UV-connected wrestler texture regions, aligns filtered integer UVs to texel centres, clamps filter taps to the region, and builds mips from each region rather than neighbouring atlas art. The software, Vulkan, OpenGL and DirectX paths share the same region preparation. Nearest filtering, nonskeletal/static models, original TIM/PTL/P3O bytes, OBJ exports and PMC pose decoding are unchanged.

A mirrored-torso synthetic regression reproduces the previous bleed and verifies the fix, crop and GPU packing. Exact visual confirmation on the photographed wrestler is still needed. See [prefix and seam research](research/2026-12-23-pmc-prefix-texture-seams.md).

### 2026-12-22 — Native PMC finisher titles, roster idles and paired comparison (WIP)

The actual retail archive and overlays now identify all **56** equipped finisher animation IDs and **52** matching original Create-A-Wrestler title keys. Native taunt slots and response flags are used for the category filter, rather than speculative PCH text. For example, Goldberg's JACKHAMMER is PWRSLAM ID 222, Diamond Dallas Page's DIAMOND CUTTER is ID 202 and Bam Bam Bigelow's ASBURY PARK is PILDRVR ID 229. Roster biography/signature title linkage and BA/LM identities remain unverified.

For a wrestler model, select **fluff.pmc** (manually selectable; the 23 December update defaults to the wrestler bank), choose FEIDLE1 or FEIDLE2, and play or step the animation. Bind pose remains the initial static view. Select the wrestler's gameplay bank and Finisher or Taunts for native assignments. **Compare pair** is available for a unique native default opponent response with identical decoded timing, showing two copies of the selected model on a shared tick for comparison. Native grapple/contact alignment is not yet reproduced.

Audit: 67 banks, 5,556 rows, 5,548 decoded, eight explicitly rejected. 317 same-duration bank/row response pairs qualify. See [the native role, title and idle trace](research/2026-12-22-pmc-native-roles.md) for offsets, pose checks, limitations and reproduction commands. Corrected decoding and static rendering are preserved.

### 2026-12-22 — PMC animation category and opponent-response research (WIP)

The wrestler preview now offers an animation category filter, with separate finishing moves, signature moves, ordinary moves, taunts, idle, movement, reactions, general and unclassified entries. Candidate classifications are marked with a question mark; unknown records remain visible and the viewer preserves the original bank, label, ID and directory row. The corrected PMC decoder and V6 static rendering are unchanged.

The native wrestler-bank selector table does not include BA_pw.pmc or LM_pw.pmc, despite both files being present in DATA.BIG. Their identity is unresolved. The native front-end loads fluff.pmc independently, and its archive header confirms exactly two records (the roster idle animations observed by the user). The retail PCH animation metadata has 570 slots; gameplay chooses opponent-response IDs from several fields depending on actor state. The viewer attempts to read those records and the roster signature names directly from the mounted disc. Finisher assignments, the actual BA/LM/fluff records and native two-wrestler alignment still require validation; there is no automatic two-wrestler playback yet.

See the [catalogue and synchronized-response trace](research/2026-12-22-pmc-catalogue.md) for addresses, evidence levels, category counts and audit commands.

### 2026-12-22 — PMC rotation quantization correction (WIP)

The first user recording of Bam Bam Bigelow's `DBLXHND` (ID 379, likely Double Axe Handle) showed a raised-arm pose with only slight movement. The loop repeated every 20 recorded frames, matching the clip duration. A delay-slot-aware trace of the retail decoder identified the real cause: the initial mode `0xFE` and `0x00` quantization shifts were reversed. Bam Bam's bank uses mode FE throughout; the corrected decoder restores approximately four times the previous packed-angle delta magnitude.

Native CPU instruction execution on the supplied executable agreed with all **246,600 scalar angle components** across the 201 numbered records in BB_pw.pmc and base_pw.pmc. Local solid rendering of ID 379 now shows an initial stance, both arms lifting overhead, the strike and return to stance, instead of a nearly fixed raised-arm pose. All 17,849 ticks across the three banks still evaluate without geometry errors. The V6 bind pose, static mesh rendering and playback clock are unchanged.

The alternate anim01 mode 2 shift is also corrected using 26 matching source timelines and base vectors; the alternate format remains a research interpretation. See [the detailed correction report](research/2026-12-22-pmc-quantization-correction.md). User visual confirmation in the new Windows build is still needed.

### 2026-12-22 — Retail PMC wrestler animation preview (WIP)

The native 3D preview now has experimental Mayhem-specific skeletal animation playback directly from the mounted retail disc's DATA.BIG. The three supplied banks (base_pw.pmc, BB_pw.pmc and anim01.pmc) contain **297 decoded records and 5,512 keyframes**, with zero rejected records. The supplied USA executable confirmed the 20-channel identity map and initial scale of 336. The compact anim01 bank stores a timeline but no per-record animation ID; named banks retain labels and stored IDs.

**Try it:** Open the retail disc, select Bam Bam Bigelow's BB_psx.p3o within MOTEX.BIG, choose BB_pw.pmc (marked as the wrestler match), then choose an animation record and click **Play PMC**. Try the general base_pw.pmc and anim01.pmc banks as well. Previous/next buttons step one tick, and Bind pose (static) returns to the V6 pose. Root travel (WIP) is optional and off by default. Playback uses a provisional 30 ticks/s clock; the existing renderer, camera and texture options remain available.

All 17,849 ticks across the supplied banks produced bounded, changing poses on the supplied BB model, including optional root travel. The actual appearance, exact native transforms, root placement, paired wrestling moves, prototype and remaining banks still require verification. This is not a claim that all animations look correct yet. OBJ export remains static, and original disc data is unchanged.

See the [PMC decoder and research](research/2026-12-22-pmc-motion-preview.md), [synthetic regression tests](native-cpp/pmc_motion_test.cpp), and [Windows native build](https://github.com/khant735/WCW-Mayhem-Save-Editor/actions/workflows/windows-native.yml).

### 2026-12-22 — PMC submission and sleeper filters

The previewer now separates animation role (including equipped finisher, taunt and opponent response) from move type. Submission holds includes sleepers; Sleeper holds isolates that subset. Both filters can be combined. The retail metadata class byte influences native gameplay, but class 8 also contains the inverted DDT, so a submission is identified only by a corroborated PMC family, ID and response relationship. Unknown types stay unclassified.

Roster-screen titles are read from FE_MAIN.BIG/stats.psx independently of the CAW title table in FLUFF.OVR. The original literal texts are shown separately, with missing keys and differences identified. For example, Sting's equipped ID 223 (MLTDWN) has roster title SCORPION DEATH LOCK and CAW title MELTDOWN; the title difference is not itself a native move assignment.

Retail audit: 56 roster titles, 52 CAW titles, 16 exact matches and 36 differences; 124 submission and 18 sleeper bank records (including responses). The existing motion decoder and static geometry are preserved. Signature slots and hold/escape state remain unverified.

[Native class and title evidence, complete verified family list and reproduction instructions](research/2026-12-22-pmc-submission-types.md).

### 2026-12-22 — Participants and expanded PMC move types

The skeletal previewer now combines three independent dropdowns: animation role, move type, and participants. Filter for default opponent, conditional-only opponent, opponent response, no recorded partner, or unknown. All 51 class-18 taunt metadata rows have no recorded partner, but not all solo animations are taunts.

The move-type dropdown now includes overlapping WIP tags for grapples, punches, kicks, strikes, running, ground attacks/grapples, aerial, corner/turnbuckle, climbing, top-rope attacks/grapples, rope, apron, ring entry/exit, Irish whip, reversals/counters, weapons and ring environment. Exact retail ID/label/class matches support the candidate tags, not gameplay accessibility. Submission/sleeper and original roster/CAW titles remain intact.

Retail audit: 3,407 of 5,556 animation records have at least one move tag (2,149 unclassified), including 485 corner/turnbuckle records. 5,548 decode successfully, with the same eight known rejected records. See [native participant trace, category counts, and regression coverage](research/2026-12-22-pmc-expanded-filters.md).


### 2026-12-22 — Experimental rainbow electrocution effect and independent filtering (user confirmed)

The 3D preview now includes an optional **Colour wash (experimental)** effect, a simulated recreation of the rainbow-like recolouring observed when wrestlers are electrocuted by the taser in WCW Mayhem. This is a deliberately approximated animated colour effect, not a recovered implementation of the original PS1 effect. The original texture assets are preserved.

Initially restricted to wrestler models, the effect can now be applied to all textured P30/P3O previews, including rings, steel cages, arenas, backstage areas, weapons and props. The expanded effect has been confirmed working by the user.

**Experimental Colour Wash — preview screenshots (22 December 2026)**

![Experimental rainbow colour wash — preview 1](Screenshot%202026-12-22%20083616.png)

![Experimental rainbow colour wash — preview 2](Screenshot%202026-12-22%20083644.png)

*Two user-supplied screenshots demonstrating the simulated colour wash in the 3D model viewer.*

**Disco Inferno — animated Colour Wash demonstration**

![Disco Inferno with the experimental rainbow Colour Wash effect](Colour-Wash.avif)

Disco Inferno's 3D wrestler model with the animated rainbow Colour Wash effect applied. It's murder on the dancefloor!

[Open the animated AVIF directly](Colour-Wash.avif) if inline animation is not supported by your browser or GitHub's README renderer.

Potential future applications include:

- Electrified steel cage matches, with animated rainbow colours on the cage to indicate its charged state.
- Electrified ring ropes or other ring surfaces.
- Special weapon, wrestler entrance and environmental visual effects.
- Selective material effects and configurable colour, intensity and animation speed.

**Historical WCW inspiration:**

- **Thunderdome (Halloween Havoc 1989):** A giant steel cage with wire at the top presented as electrified in the storyline. This provides historical inspiration for a custom electrified cage visual effect.
- **Chamber of Horrors (Halloween Havoc 1991):** A steel cage match featuring an electric chair, culminating in the staged electrocution of Abdullah the Butcher. This provides another WCW precedent for electricity-themed match effects.

Neither example establishes that WCW held a match with an entirely electrified cage. The proposed Colour Wash cage effect is a custom gameplay concept inspired by these historical stipulations.

These are visual-effect concepts for future gameplay development, not implemented match rules, damage or collision mechanics. The current effect is a preview-only CPU rendering feature.

The viewer also provides independent **Display filtering** (the original full-preview image scaling code) and **Texture filtering** (direct material UV sampling), each with Nearest neighbour, Bilinear and Bicubic options. Both controls have been confirmed working by the user. Native Vulkan rendering, runtime mipmaps, anisotropic filtering and a GPU implementation of the colour wash remain planned.

Implementation: [initial colour wash and texture sampling](https://github.com/khant735/WCW-Mayhem-Save-Editor/commit/9f3add3f1893def34eb2f931cd6e81436fc80565), [independent filters and expanded effect](https://github.com/khant735/WCW-Mayhem-Save-Editor/commit/bc6d9f9c95b3cd80b88dba59e70f3653c99f24cc).

### 2026-12-22 — Streamlined model preview (user confirmed)

The user confirmed that **Model wireframe**, **Untextured model** and **Textured model** work in the native Asset Browser. These are now the only three preview modes, with Textured model selected by default. The original dot views, experimental dotGrx views and their single-TIM test selector have been removed from the interface. PTL textures are still assigned automatically per face. Camera controls, Report, OBJ export and read-only Audit P3O remain available. The earlier research code and tests are retained for reproducibility.

### 2026-12-22 — Textured native P30/P3O preview and wrestler V6 pose (WIP)

The native Asset Browser now defaults to **Textured model**. The wireframe, solid and textured views share the same indexed triangles/quads, UVs and linked PTL slot mapping as the OBJ exporter. At this stage, dot/legacy diagnostics remained selectable (removed in the subsequent cleanup). The textured view uses nearest-neighbour sampling, double-sided depth-tested geometry and transparent TIM texels; it is not a full PS1 GPU emulation.

The wrestler-specific 36-byte header, 19 geometry groups and 20-record joint table are recognized structurally. V6 uses identity rotations and recursively adds the parent primary XYZ vector and child's secondary XYZ vector; the root is zero and geometry omits joint 11. The known parent hierarchy is validated before applying translations. Static models retain their original coordinates. OBJ export uses the same pose by default. The original assets are unchanged.

Read-only retail regression: all 228 extracted models decoded, 87 with the wrestler pose and 141 without it. Bam Bam Bigelow's 348 vertices and Wrath's 351 vertices matched the supplied V6 algorithm exactly. Their linked PTLs mapped all 503 and 497 textured faces respectively; all face UVs fit the assigned TIM dimensions and alternate material names corroborated each assignment. Local software-raster previews displayed both wrestlers with their textures. Native animation transforms and PMC playback, exact PS1 rendering, and in-app visual confirmation remain outstanding. The future roster previewer will use Mayhem's PMC rather than Backstage Assault's CAT animation files.

### 2026-12-22 — OBJ texture names and PTL slot correction

User testing confirmed the extracted Mayhem meshes open in both the Python and native C++ versions of the Backstage Assault Save Editor, but texture mapping was incorrect. Inspection of the supplied five-model export archive revealed that its primary packet material IDs are PTL directory slots, whereas alternate packet IDs index the model's own material-name list. The earlier exporter incorrectly used the primary index in the name list. For example the ring's primary slot 3 is `apron` (32×128), not `mat3` (64×64). The exporter now uses the linked PTL slot directly and records how many alternate-name references corroborate the candidate.

| Retail model | Textured faces fitting old assigned TIM dimensions | Textured faces fitting corrected slot dimensions | Alternate names agreeing |
| --- | ---: | ---: | ---: |
| cage.p3o | 100/100 | 100/100 | 100/100 |
| ring.p3o | 16/28 | 28/28 | 28/28 |
| mayhemh.p3o | 251/290 | 290/290 | 290/290 |
| mayheml.p3o | 47/85 | 85/85 | 85/85 |
| mayhemb.p3o | 0 textured faces | 0 textured faces | N/A |

All 503 textured faces in the supplied five models fit the corrected image extents and their alternate material names agree. The 46 untextured faces remain untextured. The regenerated archive preserves all vertex/face/group records and PNG bytes. This is structural verification, not in-game visual confirmation; orientation, page/CLUT selection and wrestler joint transforms remain unverified. The on-screen renderer is unchanged by this export correction.

TIM PNGs now use their original stems (e.g. `fence1.png`, not `cage_tim_0_fence1%2Etim.png`). MTL references follow the resolved names. Existing byte-identical PNGs are reused between models; different images with the same name receive numbered suffixes rather than being overwritten. Duplicate entries within a single PTL get distinct case-insensitive names. The nine identical high/low Mayhem textures in the user archive are shared, reducing its 34 files to 25. Raw extraction is unchanged.

### 2026-12-22 — Native P30/P3O Wavefront OBJ export (WIP)

Select a `.p3o` or `.p30` in the native Asset Browser and click **Export OBJ...** below the model controls. This works independently of the experimental on-screen renderer. Choose a new `.obj` filename; the exporter writes the OBJ, companion MTL and all decodable TIMs from the linked PTL as individual RGBA PNGs in the same directory. Existing files are not overwritten. The **Export raw** and **Extract tree** options remain unchanged.

The implementation builds on [dotGrx's P30-to-OBJ investigation](https://github.com/dotGrx/WCW-Mayhem-.P30-to-OBJ), but real Mayhem models required additional layout corrections: 32/36-byte headers, 12-byte group and face-block records, 8-byte signed XYZ records followed by 8-byte face indices (divided by four), and paired GPU packet regions. The exporter supports textured quads/triangles (52/40-byte packets) and untextured quads/triangles (24/20-byte packets), preserves explicit group ranges, labels faces spanning group boundaries, retains both packet material IDs in the OBJ commentary and emits one UV per textured corner. The extra wrestler section between face indices and GPU packets is not interpreted as geometry. The original compatibility decoder accepted 0/228 retail and 0/227 prototype models; the new decoder accepted every model in both MOTEX archives.

**Initial real-disc validation (before the PTL slot correction; read-only, local user-provided BIN/IMG):**

| Build | Models | Vertices | Faces | Quads | Triangles | Linked TIM PNGs generated | Faces with unique name match |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| USA retail | 228/228 | 48,375 | 56,635 | 21,775 | 34,860 | 1,360 | 10,151 |
| Prototype | 227/227 | 48,138 | 55,959 | 22,159 | 33,800 | 1,352 | 10,330 |

Both builds had 20 models without a linked/available TIM and 1,774 untextured faces. Example exports: retail `ring.p3o` 51 vertices / 28 faces, `cage.p3o` 120 / 100, `mayhemh.p3o` 495 / 290 (prototype 603 / 417), and `AA_psx.p3o` 360 / 524 (prototype 360 / 522). These are counts from the source records, not visual confirmation of a correctly assembled model.

**Limitations:** all XYZ coordinates remain in their original local spaces; joint transforms, bind pose, axis convention and animation are unresolved. Mesh groups are structural coordinate ranges, not verified bones. The initial exporter linked a PNG only when the primary packet ID resolved to a material name; the corrected exporter above uses the primary PTL slot instead and checks the alternate name. Out-of-range slots remain neutral, and all available linked PNGs are still exported for manual assignment. UVs use the original packet bytes normalized by matched TIM dimensions with a flipped V axis, or a provisional 64-pixel basis when no match exists. PS1 texture-page offsets, wrapping, palette selection, alternate packet mapping, winding and material assignment have not been visually verified. This is a diagnostic static mesh export, not a rigged or game-accurate textured model. No copyrighted game data is included in the repository.

See [native exporter](native-cpp/p3o_obj.hpp), [regression tests](native-cpp/p3o_obj_test.cpp) and [real-disc audit](native-cpp/p3o_obj_audit.cpp). Run `MayhemP3OObjAudit <retail.bin> <prototype.img>` to regenerate counts and construct OBJ/MTL/PNG bundles in memory without writing game data.

### 2026-12-21 — Optional expanded all.pal palette viewer

The retail CAW_PSX.BIG contains one 3,584-byte raw CLUT bank rather than seven full TIM images. Enable **Expand all.pal palettes** in the CAW browser to show seven read-only virtual children below the original all.pal node. Disable it to restore the original tree view. The existing parent shows the full bank and retains its original bytes, filename and recursive extraction behavior.

| Virtual palette | Byte offset in all.pal | Original size | Prototype counterpart |
|---|---:|---:|---|
| Palette 0 | 0x0000 | 512 | pal0.tim |
| Palette 1 | 0x0200 | 512 | pal1.tim |
| Palette 2 | 0x0400 | 512 | pal2.tim |
| Palette 3 | 0x0600 | 512 | pal3.tim |
| Palette 4 | 0x0800 | 512 | pal4.tim |
| Palette 5 | 0x0A00 | 512 | pal5.tim |
| Palette 6 | 0x0C00 | 512 | pal6.tim |

Select a child to view all 256 colours as a 16×16 nearest-neighbour swatch. Click a swatch or select its index from the colour dropdown to inspect the original little-endian 16-bit word, R/G/B values (0–31) and bit 15 (STP). Swatches and PNGs intentionally display opaque RGB so zero-colour and STP entries remain visible; the raw word and STP are reported separately because actual PS1 blending depends on rendering state.

- **Export raw:** exactly 512 original bytes (all_palN.pal).
- **Export PNG:** 16×16 opaque RGB swatch, with no inspection-outline overlay.
- **Export TIM:** newly reconstructed 800-byte 8bpp TIM with the exact original 512-byte CLUT, synthetic headers/VRAM coordinates, and a 16×16 index ramp containing every colour index once. This is a valid diagnostic image, **not** the original prototype TIM or an original disc member.
- **Compare TIM...:** select an extracted 8bpp TIM with one 256-colour CLUT; the browser compares only the 512 CLUT bytes and reports differing bytes and 16-bit words. The existing CAW comparison dropdown also displays the prior audit for the exact verified retail archive revision (CRC32 DBC10D70); unknown revisions are explicitly marked unaudited.

The original archives were retested directly: all seven prototype CAW_PSX.BIG TIM CLUTs are byte-identical to retail; prototype CAW.BIG palettes 1–6 are identical, and palette 0 differs by two bytes in two colour words. TIM image data and headers are not compared as palette bytes. No original game artwork, disc data or replacement TIMs are added to the repository.

Regression coverage: virtual tree/source preservation, seven exact slice offsets and recombination, RGB555/STP decoding, PNG generation, TIM decoder round trip, live CLUT byte/word comparison, malformed-input rejection, and all 14 comparisons against the original supplied archives. The virtual entries are UI-only, excluded from original recursive extraction. Windows build and tests run via GitHub Actions; interactive GUI behavior still requires Windows user testing.

### 2026-12-21 — Retail and prototype CAW texture identity audit

The three original CAW archives were re-extracted and all **2,482 SHPP records** catalogued: 890 retail, 804 prototype `CAW_PSX.BIG`, and 788 prototype `CAW.BIG`. The earlier prototype extraction ZIP and retail texture-sheet index were cross-checked against the original archive data.

The standalone retail skin groups are now labelled BARE 1–7, WASP (`skin8.psh`), BIONIC (`skin9.psh`), INVISIBLE (`skin10.psh`) and GRID / Wireframe (`skin11.psh`). Neither prototype archive has standalone skin packages. The seven prototype PSX TIM palettes match the seven 512-byte blocks in retail `all.pal` exactly; prototype `CAW.BIG` differs by two bytes in palette 0. Both editions retain embedded SHPP palettes.

The Asset Browser now supports both CAW archives, scoped original-key comparisons, retail-equivalent menu labels, selector-derived body/accessory categories and preset-key references, comparison filters and optional external CLUT previews. Unverified wrestler ownership, prototype-specific menu names and runtime palette assignments remain unidentified rather than guessed. Comparison is guarded by the audited archive CRCs; original names and bytes are preserved.

- [Detailed CAW archive audit, counts and methodology](research/caw-archive-audit-2026-12-21.md)
- [Complete per-record inventory (CSV)](research/caw-archive-inventory.csv)
- [Reproducible metadata generator](tools/audit_caw_archives.py)

### 2026-12-21 — Unused steel cage restoration (WIP)

**USA PS1 retail (SLUS-00963) — visual restoration and ring fit confirmed by user testing.** The goal is to bring the original, apparently unused steel cage model and its original chain-link textures back into the game as a foundation for future cage matches. No replacement model or texture was imported. The cage is now correctly sized around the Nitro ring; actual cage gameplay is still under investigation.

#### Discovering and loading the original cage

The retail disc index and the original `FILESYS.BIG/linkinfo.pln` model-registration table recovered from PS1 RAM identify model **175 (0xAF)**, between four turnbuckle models (171–174) and the two ring models (176–177). Its model and texture members are stored in `MOTEX.BIG`.

| Original member | Archive-relative offset | Size |
|---|---:|---:|
| `cage.p3o` | 8,261,160 | 12,253 bytes |
| `cage.ptl` | 1,249,664 | 9,348 bytes |

PSXRecomp MIPS research traced the real model loader at `0x8004BDC0`. It resolves the 12-byte registration entry and loads its linked textures. The arena normally uses fence IDs 139/140; the original cage is registered but no stock call selecting constant model ID 175 or selectable cage match has been verified. An unrelated event ID 175 is in a separate namespace. The first fence-selector PPF and GameShark tests explored that slot, but the user reported that the cheats did not work properly in DuckStation. The successful direct-loader PPF instead sets the model ID argument to 175 at `0x8001D968`, `0x8001D974` and `0x8001E6D4`. This repurposes the existing fence object, allowing the game to render the original cage and materials through its normal loader.

#### Experiment history and corrections

| Stage | Finding |
|---|---|
| Fence selector / GameShark | Early selector and RAM-cheat probes did not provide a reliable in-game result. |
| Direct loader | Original open-top chain-link cage rendered around the ring with the native textures. |
| Y=-128 and Y=-394 | Independent object-Y experiments; Y=-394 was user-confirmed to bring the base to the arena floor. |
| 150% and 200% vertical scale | Tested as floor-mounted alternatives; 150% at Y=-394 looked appropriate to the user for that interpretation. 200% is not user-confirmed. |
| Apron fit and post recess | Original-height, narrower cage and inward corner hardware trial; previous combinations still produced reported excess height/width or apparent post clearance problems. |
| Master restore and clean baseline | Layered patches had left the user's disc in a broken state; the master restore repaired the affected data according to the user. A fresh direct-loader-only match and raw DuckStation RAM capture isolated the original mesh. |
| **Measured fit** | Exact horizontal fit derived from the original vertices; stock Y transform/height restored, post and rope adjustments included. **User confirms the cage now matches the ring size properly.** |

#### Original cage and ring geometry

The direct-loader-only `cage.bin` RAM capture identifies the loaded cage at `0x801A7AF8` and its attached object at `0x801A7A38` with translation (0, 0, 0). The original loaded mesh contains 120 eight-byte vertex records. The stock ring's apron top is Y=394, while the original cage begins at Y=395, just one unit above it. This is strong evidence for an apron-mounted cage rather than a floor-mounted enclosure, although the developers' exact intended placement and match design remain unknown.

| Measurement (game units) | Original cage | Stock Nitro ring / apron | Measured-fit cage |
|---|---:|---:|---:|
| X bounds | -1049…1048 | -950…949 | -950…949 |
| Z bounds | -1046…1046 | -949…948 | -949…948 |
| Width × depth | 2,097 × 2,092 | 1,899 × 1,897 | 1,899 × 1,897 |
| Lower rail / base Y | 395 | 394 (apron top) | 395 |
| Cage top Y | 1,347 | — | 1,347 |
| Cage height | 952 | — | 952 |
| Horizontal scale | 100% | — | X 90.56%, Z 90.68% |
| Vertical scale and translation | 100%, Y=0 | — | 100%, Y=0 |

The original cage overhangs the apron by approximately 98–99 units per side. The new checksum-guarded, model-175-only routine transforms the original X/Z vertices to match the Nitro apron edges while leaving every Y coordinate, material, texture and other model byte unchanged. The ring mesh is not resized. Original-height rendering is retained rather than stacking the earlier vertical scaling tests.

The stock corner-post shafts occupy the apron edges, with a width of roughly 60 units and Y=391–831. To make room for the cage's inward frame thickness, the patch translates each turnbuckle assembly 32 units towards the centre on **both X and Z**, preserving Y, the mesh, and the pad/connector relationship. The rope lookup at `0x80089D28` moves side anchors from ±768 to ±736 and endpoints from ±736 to ±704; rope heights remain Y=520, 648 and 776. These are experimental hardware adjustments, not evidence that the original developers planned a post recess. The user confirmed the overall fit visually; a new post-fit RAM capture is still needed to independently measure clearance and rope alignment. The current rope lookup change is global, not conditional on a cage match.

#### In-game screenshots — corrected measured-fit cage

User-supplied DuckStation screenshots of the successful measured-fit test, captured on 21 December 2026. Five complementary views were selected from the six uploaded images.

**Overhead fit — Monday Nitro (06:58:40).** The lower rails follow the ring apron perimeter instead of noticeably overhanging it; the four corner posts sit inside the cage walls.

![Measured-fit cage overhead at Nitro](Screenshot%202026-12-21%20065840.png)

**Ringside close-up — Monday Nitro (06:58:57).** The cage's lower frame sits at the upper edge of the apron, with the black ring post and turnbuckle hardware visible behind the chain-link mesh. This view also demonstrates that the wrestlers can still fight on the arena floor: cage collision is not yet restored.

![Measured-fit cage lower rail and apron edge from ringside](Screenshot%202026-12-21%20065857.png)

**Recessed corner posts and adjusted ropes — Monday Nitro (06:59:28).** Norman Smiley is on the top turnbuckle; the two far corner assemblies and three rope levels are clearly visible inside the corrected cage perimeter. This shows normal turnbuckle interaction, not a restored cage-climbing animation.

![Measured-fit cage corner and rope alignment at Nitro](Screenshot%202026-12-21%20065928.png)

**Original cage height and chain-link walls — Monday Nitro (06:57:12).** A lower, front-facing gameplay angle shows the open top, upper frame and original chain-link material relative to the wrestlers and ropes.

![Measured-fit cage original height and mesh at Nitro](Screenshot%202026-12-21%20065712.png)

**Additional arena — World War III (07:01:19).** Curt Hennig and Total Package are shown inside the fitted cage during ordinary gameplay. The distinctly branded arena and ring canvas demonstrate visual rendering beyond Monday Nitro; this does not verify every arena or establish working cage match rules.

![Measured-fit cage rendering at World War III](Screenshot%202026-12-21%20070119.png)

The [additional World War III corner view](Screenshot%202026-12-21%20070230.png) remains available in the repository. These new screenshots complement the user's confirmation of the visual fit. A new post-fit RAM capture is still needed to independently measure exact post clearance and rope alignment. No cage collision, climbing or escape mechanic is established by the images.

#### Historical in-game research screenshots

Original direct-loader-only cage, before horizontal fitting — DDP vs Dean Malenko, Nitro. These user-supplied screenshots document the authored cage's overhang, apron-height lower rail and open top. They also show that wrestler confinement was not restored by the loader.

![Original cage in Nitro before measured fit — arena overview, 06:39:43](research/images/cage-direct-loader-baseline-nitro-2026-12-21.webp)

![Original cage before measured fit — overhead gameplay, 06:42:25](research/images/cage-direct-loader-baseline-overhead-2026-12-21.webp)

Earlier tests: [first successful rendering](research/images/cage-rendering-nitro-2026-12-21.webp) and [Y=-394 floor-alignment experiment](research/images/cage-floor-aligned-nitro-2026-12-21.webp). These are historical screenshots of the preliminary experiments; the corrected measured-fit gallery above documents the subsequent successful visual restoration.

#### Downloads — recommended standalone PPF

- **[Mayhem-USA-Cage-Measured-Fit.ppf](patches/Mayhem-USA-Cage-Measured-Fit.ppf)** — includes the working direct loader, exact horizontal fitting, stock Y and original height, and the 32-unit post/rope adjustment.
- [Mayhem-USA-Cage-Measured-Fit-Undo.ppf](patches/Mayhem-USA-Cage-Measured-Fit-Undo.ppf) — restores original executable bytes in the cage-related ranges.
- [Mayhem-USA-Master-Restore-Original.ppf](patches/Mayhem-USA-Master-Restore-Original.ppf) — restores known earlier patch ranges to stock; not a general repair for unrelated disc corruption.

Use PPF-O-Matic with a backed-up, original USA retail MODE2/2352 BIN (or a copy containing only the direct-loader probe). Apply **only** the measured-fit PPF, disable overlapping cheats and cold boot a new match in DuckStation. Do not stack the earlier placement, scale or apron-fit patches, or their undo files. All historical patches are preserved. These are data-only PPF1 files, not full disc images or EDC/ECC repair utilities; they are not for prototype or other regional releases.

Verification: the builder checks the original executable and hook words; the instruction-level test on the actual captured model verified exactly 240 X/Z halfword writes, no change to Y or other mesh bytes, and an idempotent second pass. Forward and undo were compared across full executables and checked against the master-restore coverage. Independent emulator gameplay testing was not performed by the development environment; the completed visual fit is confirmed by the user's DuckStation test.

Historical downloads: [fence selector](patches/Mayhem-USA-Cage-Fence-Visual-Probe.ppf) ([undo](patches/Mayhem-USA-Cage-Fence-Visual-Probe-Undo.ppf)), [direct loader](patches/Mayhem-USA-Cage-Direct-Loader-Probe.ppf) ([undo](patches/Mayhem-USA-Cage-Direct-Loader-Probe-Undo.ppf)), [Y=-128](patches/Mayhem-USA-Cage-Position-Y-128.ppf), [Y=-394](patches/Mayhem-USA-Cage-Position-Y-394.ppf) ([position undo](patches/Mayhem-USA-Cage-Position-Undo.ppf)), [150%](patches/Mayhem-USA-Cage-Scale-Y150.ppf), [200%](patches/Mayhem-USA-Cage-Scale-Y200.ppf) ([scale undo](patches/Mayhem-USA-Cage-Scale-Undo.ppf)), [apron-fit](patches/Mayhem-USA-Cage-Apron-Fit.ppf) ([undo](patches/Mayhem-USA-Cage-Apron-Fit-Undo.ppf)), [post recess](patches/Mayhem-USA-Cage-Post-Recess32.ppf) ([undo](patches/Mayhem-USA-Cage-Post-Recess32-Undo.ppf)), [earlier standalone](patches/Mayhem-USA-Cage-Apron-Standalone.ppf) ([undo](patches/Mayhem-USA-Cage-Apron-Standalone-Undo.ppf)).

#### Collision investigation — first verified runtime records

The original `GAME.OVR` wrestler table begins at `0x800F9990`. The first two actor records have independent signed X/Z/Y coordinates and a region state at +0x68. The stock Nitro RAM dump confirms state 1 at Y=400 (canvas), while the direct-loader cage dump confirms state 2 at Y=0 (arena floor). Disassembly also identifies state 3 for the apron and distinct inclusive ±760 and ±952 horizontal boundaries. The existing fitted cage does not change these movement or animation transitions.

[Collision trace and DuckStation capture instructions](research/2026-12-21-cage-collision-trace.md) · [Read-only RAM diagnostic](tools/inspect_cage_collision_runtime.py). Tested against both existing captures and five synthetic tests. No gameplay patch has been introduced; all visual PPFs and undo files remain unchanged.

#### Future steel cage matches

- Keep the original 952-unit height as the baseline; investigate an optional taller cage scaled from the apron upwards, potentially increasing escape difficulty once climbing mechanics exist.
- Trace wrestler movement, collision and ring-out handling so the cage confines wrestlers rather than simply rendering around them; investigate cage-specific AI and interaction with the mesh.
- Inventory existing PMC animations and dispatch IDs for possible climbing, lowering and escape motions. There are 570 animation slots in the traced loader, but no cage-specific animation or lowering routine has been positively identified.
- Investigate match rules, win conditions, climbing from turnbuckles or ropes, escape detection, and a selectable steel cage match type. Neither the six stock match-type entries nor the five special-rule entries include a cage match. Future functionality must be identified in the code or implemented experimentally; it is not an unlocked stock feature.
- Recheck other arenas, condition ring hardware changes on cage presence, and compare the prototype's actual registration table and model data before making any prototype claims.

Further research: [model IDs, archives and loader](research/2026-12-21-cage-model-trace.md) · [position](research/2026-12-21-cage-position-trace.md) · [scaling](research/2026-12-21-cage-scale-trace.md) · [mounting, ropes, match rules and animations](research/2026-12-21-cage-mounting-trace.md) · [post recess](research/2026-12-21-cage-post-recess.md) · [earlier standalone retest](research/2026-12-21-cage-apron-standalone.md) · [measured fit and original RAM geometry](research/2026-12-21-cage-measured-fit.md).

### 2026-12-20 — Secret Areas: corrected menu-only unlock (USA PS1)

**Important correction: do NOT leave the previously published GameShark code enabled during gameplay.**

```text
300E5990 0025
```

The code exposes Secret Areas under **Main Event → Match Rules**, but continuously writes to a fixed RAM address. The project owner reported that Bret Hart's entrance works normally when this cheat is disabled. A captured slowdown confirms that the low byte at 0x800E5990 is still 0x25 in GAME mode while the original menu settings pointer is zero. The address has been reused for unrelated gameplay data; it is not safe to freeze permanently.

#### Replacement: front-end default PPF (experimental)

- [Secret Areas FLUFF.OVR default patch](patches/WCW-Mayhem-USA-Secret-Areas-FLUFF-Default-Test.ppf)
- [Undo patch](patches/WCW-Mayhem-USA-Secret-Areas-FLUFF-Default-UNDO.ppf)

The replacement changes exactly one byte in the verified USA retail SLUS-00963 front-end overlay, at file offset 0x350B0 (raw BIN offset 265573928), from 0x20 to 0x25. This sets the same two bits as the original CBCKRMS password in its static menu defaults. It makes **no continuous RAM writes** and does not modify GAME.OVR or the executable code. Preserve the other match restrictions. Use a clean retail image, disable the GameShark code and restart the emulator. Verify the option is visible without a cheat, remains visible after returning from a match, and entrances work normally. This replacement is byte-level verified but in-game persistence is not yet established. The supplied PPFs are data-only emulator tests; the builder can produce EDC/ECC-repaired forward and undo patches from a full pristine BIN.

The original password displays `SPECIAL AREA SELECT ENABLED`. The project owner observed that the option disappears after completing a match and returning to the menu. Its FLUFF.OVR handler sets bits 0 and 2 (mask 0x05) in a 32-bit Match Rules settings word:

| RAM address | Working menu | Disabled menu |
|---|---|---|
| 0x800E7CDC — settings pointer | 0x800E5898 | 0x800E5898 |
| 0x800E5990 — settings word at pointer + 0xF8 | 0x00040025 | 0x00040020 |

The original disc's FLUFF.OVR contains exactly that default pointer and disabled word. The new patch edits the default on disc, not the memory address after the game swaps overlays. A complete reset of the settings by another front-end routine could still clear the bits; test before treating the unlock as permanent.

Further technical research: [password and unlock trace](research/password-unlock-trace.md) · [MIPS password dispatch](research/password-dispatch-mips.md) · [camera regression investigation](research/camera-debug-retail-trace.md).

### 2026-12-19 — AI-remastered animated crowd texture (16×)

One of the original low-resolution floor crowd/fan textures from **WCW Mayhem** was AI-restored and upscaled from 64 × 64 to 1024 × 1024 pixels (16× per axis, 256× the pixel count). The experimental remaster aims to retain the original spectator arrangement, clothing colours and lighting while reconstructing finer details, including fan signs and logos. The crowd was then animated as a 60-frame, 30 FPS, two-second demonstration.

**Work in progress (WIP):** This is a preliminary animation test, not the finished crowd remaster. Further refinement is required to give individual spectators more natural, independent movements, improve cheering, booing, clapping and sign-waving, reduce unwanted texture warping or wobbling, and achieve a smoother seamless loop while keeping the surrounding arena geometry stationary.

#### Original PS1 crowd texture (64 × 64, static)

<img src="001_flrcrowd.webp" alt="Original 64 × 64 PS1 floor crowd texture" width="320" height="320">

*Original texture enlarged for comparison; the uploaded WebP remains unchanged at its native 64 × 64 resolution.*

**Identified artwork correction — left spectator's shirt:** The left-hand fan should wear a **blue WCW Thunder logo T-shirt**, using the period-correct [WCW Thunder (1998–2001) emblem](https://upload.wikimedia.org/wikipedia/commons/e/ed/WCW_Thunder_%281998-2001%29_Logo.svg) as the reference. The current AI-remastered animation has reconstructed this shirt incorrectly. In the next visual revision, replace only the incorrect shirt artwork, preserving the fan's pose, surrounding crowd, original 64 × 64 UV layout and intended independent animation. Ensure the Thunder lettering remains consistent across every animated frame. **This is a documented correction target, not a change already applied to the MP4.**

#### AI-remastered crowd animation (1024 × 1024, 30 FPS — WIP)

https://github.com/user-attachments/assets/6a09e3b5-033f-4cc6-83d6-1cd4f400ec4b

[Download the MP4](001_flrcrowd_16x.mp4)

The same animation was encoded in three formats for a file-size comparison:

| Format | File size (bytes) | Size (MiB) | Reduction versus APNG |
| --- | ---: | ---: | ---: |
| APNG (original animated remaster) | 42,765,756 | 40.78 | — |
| GIF (palette-quantized comparison encode) | 14,829,399 | 14.14 | 65.3% |
| MP4 (H.264) | 741,925 | 0.71 | 98.3% |

The MP4 is approximately 57.6× smaller than the APNG and 20.0× smaller than the GIF. H.264 video compression exploits similarities between successive frames, making it particularly efficient for high-resolution animated sprite demonstrations with largely stationary backgrounds. APNG retains lossless full-colour pixels and transparency; GIF is palette-limited, while this MP4 is lossy and does not retain transparency. MP4 is therefore useful for compact documentation previews, not as a byte-exact replacement for game texture assets. The inline video uses a GitHub-hosted attachment; the repository copy is also available to download. This is an experimental visual demonstration, not a verified in-game animated texture replacement.

### 2026-12-19 — AI-remastered spinning WCW main-menu logo (16×)

The original low-resolution spinning WCW emblem was extracted from **WCW Mayhem** as a 15-frame animated PNG, then reconstructed as a higher-resolution experimental texture replacement. The original animation is retained for direct comparison: [original spinning WCW logo](Main%20Menu%20WCW%20logo.png).

[![AI-remastered spinning WCW logo — 16×](WCW-Spin-16x.png)](WCW-Spin-16x.apng)

**[Download the 16× remastered APNG](WCW-Spin-16x.apng)** · [PNG-named animated preview](WCW-Spin-16x.png)

#### Reconstruction process

1. Used the extracted 15-frame PS1 animation as the reference for the order and positions of the rotating emblem rather than designing an unrelated rotation.
2. Used a high-resolution SVG shape reference and an AI-generated, front-facing texture master to reconstruct the WCW lettering, star-wing silhouette and faceted metallic surfaces.
3. Retained the original dark blue/black colour scheme while refining the blue chrome bevels, polished edges, highlights and contrast. The added fine surface detail is **interpretative restoration**, not detail proven to exist in the PlayStation source.
4. Reconstructed the spinning frames around the restored artwork, keeping the lettering and emblem consistent from frame to frame and preserving transparent surroundings for use as a replacement menu overlay.
5. Exported a looping **15-frame, 30 FPS APNG**, at **1504 × 608 pixels**: **16× the original width and height** (94 × 38), or 256× the pixel area. The individual replacement textures were also exported separately in the `WCW-Textures-16x.zip` pack held on [Google Drive](https://drive.google.com/file/d/1NKXHK7rUo30T3lObT5l7Yju6V-sbidL4/view?usp=drivesdk).

The remaster is a **new high-resolution enhancement asset**, not a byte-identical reproduction or evidence that the original PS1 textures contained that level of detail. The original game files and animation are preserved. Replacing the in-game texture and testing the result inside the Mayhem engine remain separate steps.

**GitHub preview compatibility:** APNG files are valid PNG-format images, but some GitHub Markdown previews do not animate a file named `.apng`. The `WCW-Spin-16x.png` copy contains the same animated PNG data for inline README rendering; the original `.apng` download remains available.

### Prototype CAW texture differences — 18 December 2026

**Build provenance:** These extracted and decoded assets are from a different WCW Mayhem prototype build, dated 22 days (approximately three weeks) before the final retail build, as identified by the project owner. They are **not** from the prototype shown at the Los Angeles (LA) promotional event. The findings should not be attributed to that promotional build.

#### Extraction and comparison

1. Extracted the EA BIGF directories of `CAW.BIG` and `CAW_PSX.BIG`, preserving original filenames and archive order.
2. Unpacked the six nested SHPP texture containers in each archive and decompressed EA RefPack (0x10FB) payloads. All 1,592 indexed entries were recovered without reported decompression failures.
3. Decoded indexed pixels using the seven external TIM palette candidates and generated labelled PNG contact sheets using nearest-neighbour scaling.
4. Recorded CRC32 and MD5 checksums of decompressed indexed texture data and compared dimensions and pixel patterns independently of filenames.
5. Reconstructed individual retail textures from the previously extracted retail contact sheets (890 CAW entries), comparing exact RGB pixels and palette-independent patterns.
6. Removed duplicate unmatched indexed textures across the two prototype archives to produce the difference sheets below.

| Comparison | CAW.BIG | CAW_PSX.BIG |
|---|---:|---:|
| Prototype entries | 788 | 804 |
| Exact RGB matches | 121 | 142 |
| Additional palette-independent matches | 622 | 629 |
| Unmatched entries | 45 | 33 |

The 78 unmatched entries reduce to **50 distinct candidates**: 22 heads, 1 chest, 1 back, 6 arms, 18 legs and 2 boots.

#### Identical prototype and retail root files

The 23 July 1999 prototype disc contains 25 root files, compared with 24 on the final USA retail disc. The earlier root-file audit checked all 600 prototype-to-retail file pairings, independently of filenames, using file sizes, CRC32 and MD5 checksums.

Seven root files were reported as byte-identical, retaining the same filenames, sizes and both checksums:

| Root file | CRC32 / MD5 comparison |
|---|---|
| `FE_MAIN.BIG` | Both match |
| `FE_PORT.BIG` | Both match |
| `FILESYS.BIG` | Both match |
| `VCRUISE.XA` | Both match |
| `VEADOLBY.XA` | Both match |
| `VHEAVY.XA` | Both match |
| `VMAYHEM.XA` | Both match |

No unchanged files under different filenames were identified. The earlier audit also identified 14 modified file counterparts, including the prototype executable `PSX.EXE` and retail `SLUS_009.63`.

These results indicate that several complete front-end archives and XA resources were already unchanged relative to retail approximately three weeks before the final build. This is a root-file comparison, separate from the decoded CAW texture comparison below. The results are carried forward from the earlier checksum audit; individual hexadecimal digest values are not reproduced here.

#### Prototype password and masked Rey Mysterio texture issue

The retail masked Rey Mysterio Jr. password `MSKDLTLRY` is missing from the recovered plaintext password table in the 23 July 1999 prototype's `FLUFF.OVR`. The jobbers/hidden-character password `NGGDYNLN` is present. In prototype gameplay testing reported by the project owner, using `NGGDYNLN` exposes a corrupt or missing texture for Rey Mysterio Jr. This may indicate an unfinished or incorrectly referenced texture resource in this build, but the underlying cause has not yet been verified. The absence of the plaintext masked-Rey password does not by itself prove that every related code path is absent.

#### Difference texture maps

[![Prototype difference textures — palette 0](different_textures_pal0.png)](different_textures_pal0.png)

[![Prototype difference textures — palette 1](different_textures_pal1.png)](different_textures_pal1.png)

[![Prototype difference textures — palette 2](different_textures_pal2.png)](different_textures_pal2.png)

[![Prototype difference textures — palette 3](different_textures_pal3.png)](different_textures_pal3.png)

[![Prototype difference textures — palette 4](different_textures_pal4.png)](different_textures_pal4.png)

[![Prototype difference textures — palette 5](different_textures_pal5.png)](different_textures_pal5.png)

[![Prototype difference textures — palette 6](different_textures_pal6.png)](different_textures_pal6.png)

**Limitations:** The palette variations are candidate previews, not verified in-game assignments. The comparison used retail CAW contact-sheet pixels, not raw retail resource hashes, and did not cover the other 2,107 retail textures. Unmatched candidates may represent modified artwork or decoding differences rather than confirmed prototype-exclusive assets. The 22-day build interval is project-supplied provenance, not independently verified here.

### Original ring canvas textures (PS1 USA) — 18 December 2026

Extracted ring canvas texture artwork from WCW Mayhem, preserved as a visual reference for arena restoration, event-specific ring branding and future texture enhancements.

[![Original WCW Mayhem ring canvas textures](ring_canvas.png)](ring_canvas.png)

Open the image to inspect the texture artwork at its uploaded resolution.

### Restoring Mayhem as a playable arena (PS1 USA) — 18 December 2026

The original Mayhem arena was used as the animated main-menu environment rather than offered as a normal playable event. A series of experimental disc-image hacks restored it to gameplay by repurposing the New Monday Nitro arena slot. V6 was confirmed working by in-game testing.

#### Restored arena screenshots

![Restored playable Mayhem arena — screenshot 1](Screenshot%202026-12-18%20052447.png)

![Restored playable Mayhem arena — screenshot 2](Screenshot%202026-12-18%20052454.png)

![Restored playable Mayhem arena — screenshot 3](Screenshot%202026-12-18%20052502.png)

![Restored playable Mayhem arena — screenshot 4](Screenshot%202026-12-18%20052605.png)

#### Reverse-engineering and patching stages

| Revision | Hack | In-game result |
| --- | --- | --- |
| V1 | Redirected the `nitro` stage texture, high/low-detail models, additional geometry and PTL entries to Mayhem equivalents in DATA.BIG and MOTEX.BIG. | No visible change in New Nitro. |
| V2 | Extended the archive directory redirections to the `nnitro` family (12 total). | Mayhem entrance stage and ramp became playable; Nitro ring remained. |
| V3 | Redirected `mat1.ptl` to the original generic WCW `mat16.ptl` package (both 30,980 bytes), including the canvas and apron. | Original WCW ring branding restored. |
| V4 | Changed the primary rope colour from RGB (200, 50, 25) to (71, 71, 123), using the Mayhem menu and Thunder as references. | Purple appeared, but residual red shading remained. |
| V5 | Also changed the secondary rope colour from RGB (75, 0, 0) to (32, 32, 48). | Purple/blue ropes and dark shading restored. |
| V6 | Enabled animated texture initialisation for arena index 0, redirected its animation filename to `mayhem.psh`, and reused the original Mayhem animation configuration. | Original ten-frame Mayhem TitanTron animation restored; user confirmed the result. |

The ring geometry and collision resources were retained. The original menu animation was compared with Thunder gameplay (`thunder.psh`) and New Nitro gameplay using RAM/VRAM dumps. Before V6, the restored screens incorrectly displayed Chris Benoit's four-frame `cb1.psh` animation, apparently stopping on its final frame. The fix targeted arena animation initialisation rather than globally replacing Benoit's entrance textures.

#### Downloadable Mayhem Arena V6 PPF patches — 18 December 2026

[Download the Mayhem Arena V6 PPF patch pack](Mayhem_Arena_V6_PPF.zip) for the retail USA PlayStation release (SLUS-00963).

| File | Purpose |
| --- | --- |
| `Mayhem_Arena_V6.ppf` | Restore the playable Mayhem arena using the New Monday Nitro slot. |
| `Mayhem_Arena_V6_UNDO.ppf` | Reverse the V6 modifications and restore the original arena references. |
| `README.txt` | Patch instructions and verification details. |

The patch reproduces the known working V6 restoration: Mayhem entrance geometry and textures, original WCW canvas and apron, purple/blue ropes with corrected dark shading, and the original ten-frame animated Mayhem TitanTron.

**How to apply the patch**

1. Download [PPF-O-Matic 3.0 from Romhacking.net](https://www.romhacking.net/utilities/356/) and extract it.
2. Download and extract the V6 patch ZIP above.
3. Back up the original retail USA disc image (`.bin`). Do not use the July 1999 prototype.
4. Launch `ppf-o-matic3.exe` and select the copied BIN image in **ISO File**, not the CUE file.
5. Select `Mayhem_Arena_V6.ppf` in **Patch** and click **Apply**.
6. Load the patched disc using its matching CUE file in your emulator, then select New Monday Nitro to play in the restored Mayhem arena.

To undo the restoration, apply `Mayhem_Arena_V6_UNDO.ppf` to the V6-patched BIN using the same procedure. Keep an untouched backup.

**Compatibility and limitations:** V6 redirects both Classic and New Nitro arena asset references; it is not an additional independent arena slot. The original V6 hack was confirmed working in gameplay, as shown above. The packaged PPF conversion has not been independently emulator-tested. The entrance-sign texture-mapping defects described below remain unchanged. Compatibility with other disc patches has not been established.

#### Entrance WCW sign texture-mapping defects — 18 December 2026

Further gameplay testing of the restored Mayhem arena (Goldberg vs Sting, screenshots captured at 06:52:53 and 06:53:11) revealed asymmetric texture-mapping defects on the two large three-dimensional WCW entrance signs. The left sign has severely distorted, partly inverted-looking lettering; the right sign retains substantially more legible WORLD CHAMPIONSHIP WRESTLING lettering but is not perfect.

This raises the possibility that the arena was rushed or left unfinished and considered adequate for the controlled main-menu camera rather than unrestricted gameplay. This is a development-history hypothesis, not a confirmed explanation for its exclusion. The earlier incorrect TitanTron animation was observed in the restoration hack and is not independent proof of an original retail defect.

**Investigation and proposed correction:** compare the unmodified retail main-menu signs against V6 at equivalent viewing angles; isolate the sign polygons in the Mayhem high/low-detail P3O models and associated PTL materials; compare texture-page assignments, UV coordinates, vertex order and mirrored geometry. If the signs share artwork, use the better-mapped right sign as a reference to reconstruct the left sign's UVs while retaining the original texture. Verify both signs from multiple gameplay angles and in the main menu, including native-resolution rendering to rule out enhancement-related artifacts.

**Status:** visual defect confirmed in restored gameplay; original menu comparison, polygon-level diagnosis and corrective patch remain unverified.

#### Reverse-engineering reference points

The following PS1 RAM addresses were identified during the patch investigation (USA build; not raw disc offsets):

- `0x80089A18` and `0x80089A5C`: primary and secondary arena colour tables.
- `0x8008D824`: arena animation filename table; index 0 is New Nitro, index 15 Mayhem, index 16 Classic Nitro.
- `0x8001D5B8`: branch skipping animation initialisation for index 0.
- `0x8008D728`: Mayhem animation configuration reference.

The experimental Python patches operated on a copy of the original USA BIN, redirected BIG archive directory entries, and recalculated affected Mode 2 Form 1 sector EDC/ECC data. V6 combines the 13 resource redirections, two rope colour changes and three animation changes. No newly drawn textures were required.

**Current limitations:** this is a working disc-image hack, not yet an independent arena selection or a native PC implementation. V6 still repurposes the New Nitro slot and includes earlier Classic Nitro resource redirections. Restoring both Nitro variants independently, adding a Mayhem selection entry, and regression-testing entrances, collision and backstage transitions remain future work.

### Retail PS1 texture research — 17 December 2026

The USA retail disc texture audit recovered 2,997 decoded texture images, arranged into 43 labelled PNG contact sheets by source BIG archive. The sheets cover CAW parts, wrestler materials, arena assets, portraits, menus, loading screens and HUD graphics.

[Download all 43 PNG texture sheets and CSV index (Google Drive)](https://drive.google.com/file/d/1Cu45DvXzgtNW-BXCsGK0Fm5YltE-FA_4/view?usp=drivesdk).

#### Findings

- SHPP/SHPS indexed textures use palette data and, for compressed entries, EA RefPack (0x10FB). The audit also decodes TIM and PTL texture resources.
- Meng and Tokyo Magnum have retained retail MOTEX model and texture resources (`ME_psx` and `tm_psx`). Both can now be made playable through roster hacks; neither is normally selectable in the unmodified retail game.

#### Restoring unused wrestlers: Meng and Tokyo Magnum

Assets for Meng and Tokyo Magnum were left in WCW Mayhem before its retail release. Roster hacks now allow their retained appearances to be used in playable matches, restoring characters otherwise unavailable through normal selection. The appearance patches use Lex Luger for Meng and Psychosis for Tokyo Magnum as donor slots; this does not by itself establish restoration of their original movesets, entrance music or portraits.

Tokyo Magnum was primarily an enhancement wrestler (jobber) in WCW. Meng later won the WCW Hardcore Championship at Sin in January 2001 and departed for the WWF after his WCW contract expired, returning as Haku. These events occurred after Mayhem's 1999 release and are historical context, not evidence for why his character was omitted.

The in-game test screenshots confirm both restored names appear in the wrestler selection menu and both models can compete in a Monday Nitro match. The donor slot metadata still needs correction: Meng displays the Torture Rack and Tokyo Magnum displays the Guillotine Legdrop. Their original movesets and biographical statistics are not yet verified.

![Meng restored roster selection](Screenshot%202026-12-17%20053013.png)

![Tokyo Magnum restored roster selection](Screenshot%202026-12-17%20053228.png)

**Meng vs Tokyo Magnum — in-game gameplay**

![Meng vs Tokyo Magnum in-game screenshot](Screenshot%202026-12-17%20053317.png)


##### Downloadable PPF patches — 18 December 2026

[Download the Meng & Tokyo Magnum PPF patch pack](Mayhem_Meng_Tokyo_Magnum_PPF.zip) for the retail USA PlayStation release of WCW Mayhem (SLUS-00963).

The patches make the retained Meng and Tokyo Magnum appearances playable by replacing existing roster slots, without requiring a password. The undo patches reverse the corresponding modifications.

| Patch | Purpose |
| --- | --- |
| `Mayhem_Meng.ppf` | Replace Lex Luger's appearance with Meng |
| `Mayhem_Meng_UNDO.ppf` | Restore Lex Luger |
| `Mayhem_Tokyo_Magnum.ppf` | Replace Psychosis's appearance with Tokyo Magnum |
| `Mayhem_Tokyo_Magnum_UNDO.ppf` | Restore Psychosis |
| `Mayhem_Meng_and_Tokyo_Magnum.ppf` | Enable both restored appearances |
| `Mayhem_Meng_and_Tokyo_Magnum_UNDO.ppf` | Restore both donor slots |

**How to apply the patches**

1. Download [PPF-O-Matic 3.0 from Romhacking.net](https://www.romhacking.net/utilities/356/) and extract the utility.
2. Download and extract the patch ZIP above.
3. Make a backup of your original retail USA disc image (`.bin`). Do not use the July 1999 prototype or select the `.cue` file for patching.
4. Launch `ppf-o-matic3.exe`. In **ISO File**, select the copied retail `.bin` image.
5. In **Patch**, select the desired `.ppf` file and click **Apply**.
6. Load the patched disc using its matching CUE file in your emulator and select the corresponding donor roster slot.

Use the combined patch for both wrestlers rather than stacking the individual patches, as they modify the same disc sector. To reverse a modification, repeat the procedure on the patched image using its matching `_UNDO.ppf` file. Keep an untouched backup.

**Scope and testing:** This patch pack restores appearances only; original names, movesets, entrance music, portraits and biographical data are not guaranteed to be restored. Earlier roster hacks were demonstrated in-game in the screenshots above, but these newly packaged PPF files still require emulator testing.


- The ST and WS retail Sting texture sets correspond to Wolfpac and Crow appearances. These are not evidence of a blond Surfer Sting or the early prototype jeans costume.

#### Early Sting prototype attire — Loose in Los Angeles (1999)

EA Sports and WCW promoted Mayhem at E3 in Los Angeles in May 1999. A promotional segment broadcast on WCW Monday Nitro on 24 May 1999 shows an early build marked 50% complete. Sting appears in a black sleeveless scorpion-logo top and dark trousers rather than his retail singlet. The footage also shows a different logo and momentum-meter design.

- [WCW Mayhem Prototype Footage / Loose in Los Angeles '99 — Blast Master](https://www.youtube.com/watch?v=uhl4MHlWgMo) — original promotional segment followed by a slowed-down replay of the brief gameplay footage at 0:42.
- [Additional WCW Mayhem prototype footage](https://www.youtube.com/watch?v=Esi7PIqQ1cY) — further early footage supplied as a development reference.

The early footage is visual evidence of an alternative Sting costume during development, not proof that its original model or textures survive on the retail PlayStation disc. The precise trouser material (jeans or slacks) remains unconfirmed.
- Mayhem arena resources include mayhem.psh, mayhemh.ptl, mayheml.ptl and associated P3O models. Playability was subsequently confirmed using the V6 restoration described above.
- Decoded sheets are research previews, not proof of correct runtime UV mapping, transparency, costume assembly or cross-game compatibility.

The PNG archive is currently hosted externally; the repository's existing asset-preservation policy is retained until the binary sheets can be committed directly.

## Animated stage, entrance and main menu textures

The WCW Mayhem Save Editor Asset Browser now extracts, decodes, previews and exports the original low-resolution animated sprites and textures used for stages, entrances and TitanTron screens, including APNG and GIF export. Extracted examples include Halloween Havoc, Mayhem, Monday Nitro, Nitro Classic and the spinning WCW main menu logo.

| Halloween Havoc | Mayhem | Monday Nitro | Nitro Classic | Main menu WCW logo |
| --- | --- | --- | --- | --- |
| ![Halloween Havoc](HH.png) | ![Mayhem](Mayhem.png) | ![Monday Nitro](Nitro2.png) | ![Nitro Classic](Nitro.png) | ![Spinning WCW logo](Main%20Menu%20WCW%20logo.png) |

| Bash at the Beach | Fall Brawl | Road Wild | Saturday Night |
| --- | --- | --- | --- |
| ![Bash at the Beach](Bash%20at%20the%20Beach.png) | ![Fall Brawl](Fall%20Brawl.png) | ![Road Wild](Road%20Wild.png) | ![Saturday Night](Saturday%20Night.png) |

| Slamboree | Souled Out | Spring Stampede | Starrcade |
| --- | --- | --- | --- |
| ![Slamboree](Slamboree.png) | ![Souled Out](Souled%20Out.png) | ![Spring Stampede](Stampede.png) | ![Starrcade](Starrcade.png) |

| SuperBrawl | The Great American Bash | Thunder | Uncensored |
| --- | --- | --- | --- |
| ![SuperBrawl](SuperBrawl.png) | ![The Great American Bash](The%20Great%20American%20Bash.png) | ![Thunder](Thunder.png) | ![Uncensored](Uncensored.png) |

| World War III |
| --- |
| ![World War III](World%20War%20III.png) |

Original animated PNG exports at native resolution. Open an image directly if the README preview does not animate.

WCW Mayhem used animated sprites rather than wrestler entrance video footage. WCW Backstage Assault featured video footage but lacked conventional ringed arenas. A future enhanced Mayhem could potentially display actual wrestler entrance footage on arena screens instead of sprites, or use higher-resolution AI-upscaled sprite sequences. A 16× remaster of the spinning WCW main-menu logo is now available above as an experimental enhancement; other entrance and stage animation remasters remain proposals.


### 2026-12-18 — July 23, 1999 prototype asset browser

The native asset browser recognizes the prototype via `PSX.EXE`, `CAW.BIG`, `FE_SHAPE.BIG` and `FE_TITLE.BIG`. Both disc editions exclude `SYSTEM.CNF`, `LICENSEA.DAT` and `.PAD` files. The prototype list additionally excludes the seven root files previously reported as identical to retail: `FE_MAIN.BIG`, `FE_PORT.BIG`, `FILESYS.BIG`, `VCRUISE.XA`, `VEADOLBY.XA`, `VHEAVY.XA`, `VMAYHEM.XA`. These remain available in retail mode. The prototype list targets 17 changed or exclusive root resources. This is a filename-based exclusion for the identified prototype, not live checksum verification. Recursive duplicate detection and prototype decoder/build validation remain pending.


### 2026-12-19 — PTL and PFN Asset Browser previews

User-confirmed working in the Windows Asset Browser: PTL packages expand into named embedded TIM textures, and PFN (`FNTP`) font resources display packed 4-bit grayscale atlases. Both `Bern7.pfn` and `bern8s.pfn` are available in `FONTS.BIG`. PTL integration: `9d08f2b`; PFN integration: `278b6e2`. Original font colour, individual glyph previews, and exhaustive texture-by-texture visual validation remain outstanding.

### 2026-12-21 — P3O 3D model inspection (work in progress)

The existing white-dot P3O preview now retains the original display and offers **Orbit points**, yaw/pitch/zoom, and opt-in **Candidate wireframe** / **Candidate solid** modes. Polygon previews are explicitly unverified and fall back to dots when the packet/index hypothesis fails. The retail disc index lists 228 P3O model resources. Click **Report** to inspect one model's structural diagnostics or **Audit P3O** to export a text-only report for every model in MOTEX.BIG from the loaded retail or prototype disc. No original assets are altered.

The new inspection code and synthetic geometry tests are detailed in [P3O viewer research](research/2026-12-21-p3o-viewer-probe.md). Real-disc topology, joint transforms, UV and PTL material binding are not yet verified.

### 2026-12-21 — Backstage area variants

The Asset Browser now labels matching P3O models and PTL texture packages using the following display names, retaining original filenames:

| Basename | Display name |
| --- | --- |
| `dyoffice` | Office (Day) |
| `ntoffice` | Office (Night) |
| `dcarpark` | Car Park (Day) |
| `ncarprk` | Car Park (Night) |
| `tkoffice` | Ticket Office (provisional identification) |

The retail MOTEX.BIG inventory contains 228 P3O entries. No other explicitly named day/night pairs were identified. Ticket Office is inferred from the basename; its original in-game name and visual identity remain to be verified. Runtime lighting and prototype-only variants have not been ruled out.

