# World War III Gameplay V17 — optional weapon and backstage allocation removal
2027-01-01 · USA retail SLUS-00963 · 100% · GameShark only · **offline validated; gameplay untested**

## Owner test
V16: three wrestlers work in Triangle matches, with all three mats/aprons, ropes and turnbuckles rendering correctly. Four wrestlers still crash before entrances. The owner answered yes to the follow-up questions, but did not unambiguously identify which capacity preset(s) were tested. V14 Reduced Memory had previously loaded four distinct wrestlers. Preserve both V16 capacity alternatives and all previous documentation.

## Evidence and memory accounting
Contrary to the initial on-demand-loading hypothesis, a backstage room is already allocated and hidden in the earlier successful V13 two-wrestler RAM capture. The native scene table at 800A2584 identifies entry 14 (entity 801A1500, model 801A15C0), type 1, visible flag zero. 8009ADB8 is zero (no active backstage transition); 8009A010 is 7 and the native model table at 80089B38 selects slot 162 (A2h), matching byte 8009C46E. This is the room loader between the arena and stage objects, not the entrance ramp. There are also four weapon entities in table entries 30–33, including two hidden off-map weapons. Weapon active count 800D8A08 is four, and the 52-byte records at 800FA040 identify those four entities.

Measured allocation request sizes in the owner's earlier capture, from native allocator pointer-12, including entity, model and texture ownership list (not VRAM):
| Object | Entity | Model | Ownership list | Total bytes |
|---|---:|---:|---:|---:|
| Weapon type 0, instance 1 | 176 | 1,789 | 16 | 1,981 |
| Weapon type 0, instance 2 | 176 | 1,789 | 16 | 1,981 |
| Weapon type 10 | 176 | 2,029 | 24 | 2,229 |
| Weapon type 3 | 176 | 821 | 16 | 1,013 |
| Hidden backstage model slot 162 | 176 | 21,925 | 128 | 22,229 |
| Combined | | | | 29,433 |

Weapon-only estimated savings 7,204 bytes; backstage-only 22,229; combined 29,433. These are requested system-RAM payload sizes for this particular test snapshot; random props/rooms can differ. Texture pixel allocations are in VRAM, not included in the estimate. Additional texture/sound asset loading/transient buffer effects and allocator metadata are not quantified. Weapon PMC/PMO common animation buffers are intentionally not changed because other move and belt paths may reference them. No change to entrance music, wrestler models, animations, damage, movement, camera, rings, crowd, ramp or barricades. No new code cave or allocation.

| Preset | Estimated payload saved vs V13 full | Estimated payload saved vs owner-confirmed V14 Reduced |
|---|---:|---:|
| V17 Full combined | 63,883 | 26,155 |
| V17 Tight combined | 69,067 | 31,339 |

These estimates combine V16 measured model/rope allocation differences with the earlier captured backstage/weapon allocation sizes; actual four-wrestler allocator headroom and successful loading remain unverified. Full retains ten rope packet slots; Tight retains eight, as in V16.

## A — use native no-weapon initialization
GAME.OVR 800D3E64 normally sets active count 800D8A08 to zero at 800D3E90, then branches to a native no-weapon path at 800D3EC4 for certain rules/modes. That path writes -1 to all four type bytes and exits through the native epilogue. Replace 800D3E88 with addu s1,zero,zero and 800D3E8C with unconditional branch to 800D3EC4; original delay-slot count reset preserved. The 800B2118 loop checks -1 and skips 800440F8 entity allocation and 8004BDC0 model/texture loader at 800B2160. It also subsequently sees zero active count, skipping the native per-prop rendering loop (800B2200). Resident sound selector 8002C7D8 treats type -1 as case zero, which resolves to 8002C874 (no individual weapon sound request). Native pickup/closest-weapon, proximity and per-frame physics routines already handle zero active count. Does not merely hide weapons; no weapon models/texture ownership allocations are created via this path. Ordinary special weapon-dependent spots and moves are unavailable, and random prop selection consumes fewer random numbers. No animation buffer is removed. The native branch is global while the code is enabled; use only in the WW3 test.

## B — skip hidden backstage scene construction and prevent entry
Resident 8001CFA0 initializes stack room pointer +38h to zero; 8001D354 checks match mode and branches at 8001D360 for modes that omit backstage. The ordinary path selects a room from 80089B38 and loads it at 8001D408 using the native model/texture loader. 8001D360 becomes unconditional to 8001D53C, retaining original delay slot setting v0=FF, which the destination stores at config byte 8009C46E. It skips the entire hidden scene object, associated room render binding and palette setup; stage/floor/arena code resumes at 8001D540, unchanged. The later visibility code checks the null +38h room pointer defensively. Native sound loader 8002C8C8 checks room ID range 157–169, so FF also skips those room-specific sound load cases. No specific sound RAM estimate is claimed.

To avoid entering a room that is no longer present, replace the overlay transition gate at 800CE888 with jr ra / addu v0,zero,zero. Both direct caller sites 800CDB28 (projected collision) and 800CE2CC (current-position region/height update) already handle false: projected collision uses native region 7 platform bounds; current-position path restores last accepted X/Z for region 7. The ramp and stage remain accessible up to the native platform edge; no backstage transition is permitted. AI may still try to travel toward a blocked entrance; this is untested. This is an intentional functional trade-off, not a visual-only hack. No change to secret-area menu/password or the ability to select other match types. The resident constructor branch acts globally while enabled; disable before normal or backstage matches.

## Codes (use one Complete per cold boot)
- [A – No Weapons](GS_V17_A_No_Weapons.txt) (4 writes) and [restore](GS_Restore_V17_A_No_Weapons.txt).
- [B – No Backstage](GS_V17_B_No_Backstage.txt) (5 writes) and [restore](GS_Restore_V17_B_No_Backstage.txt).
- [C – Both](GS_V17_C_No_Weapons_or_Backstage.txt) (9 writes) and [restore](GS_Restore_V17_C_No_Weapons_or_Backstage.txt).
- [V17 Full Capacity Complete](GS_100_Complete_WW3_V17_Full_Capacity.txt) (3,640 writes / 325 guards).
- [V17 Tight Capacity Complete](GS_100_Complete_WW3_V17_Tight_Capacity.txt) (3,660 writes / 325 guards).
- [V17 rollback to V16](GS_Rollback_WW3_V17_to_V16.txt) (9 writes; applies to either capacity variant).
- [Full stock restoration](GS_Restore_Stock_WW3_V17.txt) (4,080 writes).

For an isolation test use either existing V16 Complete plus **one** A/B/C, or use one V17 Complete alone (contains C). Do not enable the extra entries with V17 Complete. Begin with Full Capacity, same four distinct wrestlers and 100% WW3; if it crashes, reboot and try Tight. Avoid using live save states, older Full/Complete, DBGMNU or restoration simultaneously. Cold boot for rollback and restoration; do not re-enable weapons or room allocation during a live match. Test entrances, all ring travel, rope/corner moves, weapon absence, entrance ramp and attempted backstage travel. If four-wrestler load still fails, capture RAM immediately after the crash and CPU PC/EPC; V14 allocator diagnostic stays enabled at 80059C60–80059C87. No actual new gameplay result is claimed.

## Offline verification
Fresh original SLUS, GAME, FLUFF, DATA SHA-256 equal to private archive manifest (hashes in prior V7/V16 research). [v17.py](v17.py) generates all codes, asserts exact original instructions, executes native MIPS routines with branch/load delays using [V7 cpu5.py](../world-war-iii-gameplay-v7/cpu5.py) and [d.py](../world-war-iii-gameplay-v7/d.py). 72 match count/rule cases exercise original no-weapon initialization/epilogue, skip all four model allocations, native zero-count render/physics/pickup selection. 256 constructor gate cases, 256 entry denial cases, projected and current collision fallbacks pass. Both V16 complete variants have zero overlapping writes, the existing guards remain intact, and restoration recovers every changed halfword. GAME writes are D00B08E0 0006 guarded; FLUFF starts 0005. Test does not execute entire native scene constructor, actual asset allocation/GPU/audio, or full PS1 match. [Test output](Verification.txt). Private binaries and RAM capture are not distributed.

## Owner follow-up — 2027-01-02
V17 Tight with C enabled still crashes with four distinct wrestlers. C is already included in both V17 Complete variants. See [V18 entrance diagnostics](../world-war-iii-gameplay-v18/README.md); no gameplay success for V17 four-wrestler matches claimed.
