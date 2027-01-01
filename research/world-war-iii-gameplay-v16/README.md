# World War III Gameplay V16 — shared ring and turnbuckle geometry
2027-01-01 · USA retail SLUS-00963 · 100% · **experimental / offline validated, not gameplay-confirmed**

## Motivation and evidence
The owner confirmed V14 Reduced Memory loads four different wrestlers; full V13 crashed before entrances. V15 restores all 36 visual ropes with compact independent GPU packet banks and shared static rope geometry, but V15 has not yet been gameplay-confirmed. V16 retains V15's ropes and extends sharing to the mats/aprons and twelve turnbuckles. It does not change wrestling logic, ring layout, camera, boundaries, entrance ramp, crowd, barricades, or wrestler dimensions. It is not a new match-type unlock.

The owner's earlier two-wrestler RAM capture contains three byte-identical immutable model prefixes for the high-detail mat, and three identical prefixes for each of the four respective turnbuckle models. The model format's +10h/+14h/+18h words contain the start of bank 0, start of bank 1 and end of bank 1. Both banks are equal-sized. V15 established identical texture-page/CLUT assignments for corresponding packets; no new VRAM copies are necessary. The revised allocation retains both mutable packet banks per scene object; the original geometry is shared, not the packet memory.

| Model group | Original requested model bytes / instance | Immutable prefix bytes | Packet pair bytes | Saved bytes for 2 clones |
|---|---:|---:|---:|---:|
| High mat/apron (153 vertices) | 13,893 | 2,180 | 11,648 | 4,490 |
| Each post group (57 vertices; four groups) | 5,169 | 872 | 4,280 | 1,778 |
| Total (all 10 extra models) | | | | 11,602 |

This is a measured payload-based estimate from the earlier RAM capture, excluding eliminated empty texture lists, heap bookkeeping/alignment, and fragmentation. All 15 persistent mat/post scene objects are retained, preserving independent native transforms, visibility, ordering and culling. Source models still own their original geometry and two packet banks. Extra objects own only their packet pair; their model pointer references their corresponding source. Native world translation is unchanged: ring 2 (-1904,-1904), ring 3 (0,-3808), with identical Y. All colour/lighting/ordering fields follow the previous V3 instancing implementation. This is not independent extra rope deformation; that remains the same limitation as V15.

## Implementation
- Existing V3 load hooks 8001D20C/8001DA3C continue calling 8004E6F4. V16 replaces the old duplicated-model loader in that cave with a type-specific clone constructor; the original source model assignment occurs first. Only WW3 event 0D and vertex counts 57, 153 or 51 are accepted, with two positive equal-length packet banks and end within the native requested allocation (pointer-12). Count 51 is provision for low-detail mat; its actual model layout is not present in the supplied high-detail capture and is untested.
- Native allocator 80071ED8 allocates one packet pair per clone. Native scene object allocator 800440F8 creates each 176-byte clone. Helper 80078FDC sets model pointer +10h, owned buffer +88h, marker 5757h in word +A4h, type 1, RGB 96, previous V3 lighting/render fields and translations. Native memcpy 80057440 copies the two initialized packet banks. The source's native texture list remains the sole texture owner; extra objects have null texture ownership lists.
- Native type-1 renderer 80045BEC uses s4/s5 for model geometry and fp for the selected writable packet bank, adding primitive descriptor offsets to fp at 80045F70/FA8/FDC/46014/46050/46084. Hook 80045C7C redirects fp for marked clones to their own packet allocation plus the selected bank-relative offset. Original a0/a1 stack setup is retained; unmarked objects follow the native path. No shared writable GPU packets, no stack DMA storage for these models.
- Native cleanup 8004449C already frees +88h at 800444BC. Hook 800444C4 skips the model free for marked clones, leaving the source model to be freed once by its owner; the original threshold check and all remaining cleanup remain in place. Shared geometry lifetime assumes native arena-wide teardown; independently destroying/reloading a source during a match has not been tested. No new texture ownership is invented.
- If a clone packet allocation returns null, construction stops rather than creating a half-initialized scene object. The native entity allocator's own failure behavior is unchanged. Existing V14 allocator diagnostic remains enabled, no CAM HUD.

## Memory comparison
| Preset | Estimated saved payload versus V13 full visual | Estimated change versus user-confirmed V14 Reduced |
|---|---:|---:|
| V15 Full | 22,848 | +14,880 |
| V15 Tight | 28,032 | +9,696 |
| V16 Full | 34,450 | +3,278 |
| V16 Tight | 39,634 | -1,906 |

These are estimated changes from known rope and model allocation sizes, not whole-process heap measurements. V16 Tight has lower estimated payload than the working V14 Reduced while retaining all visual ropes, mats and turnbuckles. It retains the V15 Tight assumption that eight packet slots are sufficient, whereas Full retains ten. The V15 render visibility limitation remains for extra ropes only. Four-wrestler loading, individual ring visuals, full GPU projection, camera, exits, turnbuckle attacks and repeated arena loads require gameplay testing. No guarantee of four unique entrants.

## Codes
Use **only one Complete** on a cold boot of USA retail, 100%, WW3. Disable previous Complete, DBGMNU, optional modules and all restoration codes. Try Full first; if four unique wrestlers crash before entrances, restart and test Tight with same lineup. Also test ring 2/3 rope visibility and post colours, entrances, movement and exits; restart for repeated matches. Rollback/restoration should be applied on a fresh boot rather than to a live arena containing shared pointers.
- [V16 Full Capacity Complete](GS_100_Complete_WW3_V16_Full_Capacity.txt) — 3,631 writes, 317 guards.
- [V16 Tight Capacity Complete](GS_100_Complete_WW3_V16_Tight_Capacity.txt) — 3,651 writes, 317 guards.
- [Rollback to V15 Full](GS_Rollback_WW3_V16_to_V15_Full.txt)
- [Rollback to V15 Tight](GS_Rollback_WW3_V16_to_V15_Tight.txt)
- [Restore stock](GS_Restore_Stock_WW3_V16.txt) — 4,071 writes.
- [V15 research](../world-war-iii-gameplay-v15/README.md)

## Offline validation (not an emulator playtest)
Fresh private Drive copies of SLUS_009.63, GAME.OVR and FLUFF.OVR match the owner's SHA256SUMS.txt. Original resident instructions and overwritten halfwords were checked against SLUS. The earlier capture confirms byte-identical prefixes in all five model triples, packet bounds, null +88h/+A4h fields in old clones and empty clone texture records. Delayed-load/delayed-branch instruction replay on the actual model bytes verifies all five groups, events 00/0D/0E, normal/null allocation paths, the two extra root translations, exact packet copying, both frame banks, original geometry unchanged, primary/unmarked render and cleanup paths, marker handling and register/stack restoration. Native allocator/object creation/memcpy are intercepted; actual full teardown, GPU processing and emulator gameplay have not been executed. Both complete files retain all unrelated V15 addresses and guards; rollback restores V15 values and stock restoration restores the original native instructions at every new/replaced address. Original SLUS/GAME/FLUFF and V15 patched direct control-flow scans found no incoming direct branch/jump/literal references to the new cave; original nearby LUI+immediate reference scan also passed. Indirect references remain possible.

Reproduce with [base.py](base.py), [asm.py](asm.py), [v16.py](v16.py), [test_v16.py](test_v16.py), V15 complete/stock TXT files in working directory, private original binaries and the private capture. Test uses the existing [V7 instruction replay interpreter](../world-war-iii-gameplay-v7/cpu5.py) and [disassembler](../world-war-iii-gameplay-v7/d.py). Run python v16.py then python test_v16.py <private RAM capture>. No private capture or original binaries distributed.

## Owner gameplay follow-up — 2027-01-01
The owner confirmed Triangle matches with three wrestlers load and all three mats/aprons, ropes and turnbuckles render correctly. Four-wrestler matches still crash before entrances. The specific Full/Tight capacity variant(s) tested were not unambiguously identified. V17 now investigates optional weapon and backstage allocations; see [V17 research](../world-war-iii-gameplay-v17/README.md). The original offline findings above are retained.
