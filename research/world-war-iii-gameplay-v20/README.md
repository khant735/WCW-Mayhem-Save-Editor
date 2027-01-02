# World War III Gameplay V20 — memory and match-exit diagnostic (100%, USA retail)

2027-01-02. **Diagnostic only, experimental.** The owner reports V19 Tight Complete renders the arena and four wrestlers (Ernest Miller, Juventud Guerrera, Lex Luger, Sgt. Buddy Lee Parker), then immediately returns to the main menu, before timer countdown or movement. It is distinct from a crash before entrances. Prior V19 four-wrestler success remains lineup-dependent. The previous asset audit ranked this combination highest in the model-plus-deduplicated-animation RAM proxy (706,668 bytes, 350 unique animation IDs); this is not a measured live heap allocation. No new gameplay fix is claimed.

## Install and test
- [V20 Complete](GS_100_Complete_WW3_V20_Memory_Diagnostic.txt) — exact V19 Tight Complete plus 200 resident halfword writes; all 325 existing conditional guards retained in order. No new HUD. This is the recommended test.
- [Additional only](GS_V20_Memory_Diagnostic.txt) — alternatively add to V19 Tight Complete; no overlapping writes. Never enable this if using V20 Complete.
- [Rollback to V19](GS_Rollback_WW3_V20_to_V19.txt) · [Stock restoration](GS_Restore_Stock_WW3_V20.txt). Disable forward codes before restoring; cold boot. Restoration returns original instructions and scratch values, not live heap or match state.

Cold boot, USA retail SLUS_009.63, WW3 event 0D, 100%, same match type and four distinct wrestlers. Disable all other WW3 packs and optional AI/HUD diagnostics, DBGMNU and save states. V19's intentional no music, no entrances, no preloaded speech, no backstage, no weapons restrictions remain. Immediately on return to the main menu, pause DuckStation **without starting another match**, export the entire main RAM as a binary (2 MiB, or an 8 MiB mirrored export is fine). For a successful comparison, use a separate cold boot with four Goldbergs. If there is a crash instead of a menu return, capture PC/EPC and the RAM immediately.

## Native trace

The resident match controller initializes 8009CC88 to zero at 80014074 and sets reason halfword 8009C3E0 to FFFF at 80014084. Before its active wait loop, at 800144B4 it sets a timeout of 1200 at match-state+0x10. At 800144E4 it reads match exit flag 8009CC88; if nonzero, the branch at 800144EC goes directly to 80014588, eventually calling 8002CCCC at 800145A8 and cleaning up. In GAME.OVR, 800B4610 and 800B5C5C call task lookup 800155C0 for task ID 22 (decimal). The former detects missing task, writes reason 8 at 800B462C and sets the exit flag at 800B4630; the latter writes reason 8 at 800B5C90 in the ordinary (non-special) branch and sets the exit flag at 800B5C9C. Task 22 is initially created at 80014440 and the entrance task attempts to create its successor at 800372E4, then terminates its current task at 800372EC. Task creation routine 800157B8 allocates memory at 80015854, including per-task stack and object storage. Thus a missing task (whether from normal lifecycle, failed allocation, corruption or skip-related logic) is one concrete path to an automatic exit. No evidence yet that this is the user's actual exit reason. V20 does not suppress the termination or alter task management.

Hooks:
- 800144B4 (stock 240204B0) and 800144B8 (AEC20010): jump to start snapshot, replay original timeout setting then resume at 800144BC.
- 800145A8 (0C00B333): redirect through exit snapshot, keep delay-slot store and tail-jump to native 8002CCCC with original return address.
- 800720E0 (8E640038): redirect allocator completion to a helper; replay original a0 load, on s0==0 (failed search) record first WW3 failure snapshot, otherwise return immediately to 800720E8. V14 first-failure hook remains intact. No heap allocations or calls from diagnostic helper.
- Resident helper occupies 80048DD8–80048F57, previously screened V12 optional AI diagnostic range. Runtime-only data occupies 8006365C–800636BB, previously restored dormant native range. Static direct branch/jump/word and nearby LUI/immediate screening of the displaced original routines yielded no outside references. Indirect references cannot be ruled out. V19 has no writes to these ranges. **Do not enable V12 AI diagnostic.**

## RAM field map (little-endian u32)

Three 32-byte records, each with the same layout. Start 8006365C, exit 8006367C, first failed allocation 8006369C. Marker 56323044 means populated; records remain in resident RAM after match teardown unless overwritten by another match or cold boot. No continuous writes to records by the GameShark code. Read after first test, not after a second match. Start/exit are latest snapshots; failed allocation is first only.

| Offset | Meaning |
|---|---|
| +00 | 56323044 marker |
| +04 | total free block size fields, bytes |
| +08 | largest free block size field, bytes |
| +0C | number of free blocks; bit 31 set indicates invalid / truncated walk |
| +10 | main heap descriptor pointer (index 0), not necessarily heap of failing request |
| +14 | native match termination reason halfword, zero-extended |
| +18 | native exit flag 8009CC88 |
| +1C | participant count |

The walker validates aligned KSEG0 pointers, 4246h free-block signature, bounded sizes, and stops at the sentinel or after 2048 blocks. Invalid/truncated measurements must not be treated as exact. Values are allocator free-block sizes, not guaranteed maximum payload; metadata/alignment apply. Marker only written after the record. Snapshot is main heap even if another heap failed. V14 existing log 80059C60–80059C87 gives actual failed request, flags, heap descriptor, name pointer, original caller return address and free-list pointers. Capture both regions (or whole RAM). A failure marker is not necessarily the final cause. Reason 8 and exit flag 1 would support the missing-task path; the failure log and callsite can help distinguish memory exhaustion versus an unrelated task lifecycle issue. Absence of marker does not rule out corruption or other pools.

## Verification

Original private retail SLUS/GAME/FLUFF SHA-256 matched previously documented hashes. [Address audit](Address_Audit.csv), [generator](v20.py), [test](test20.py), [CPU replay helper](cpu5_v20.py), [verification](Verification.txt). 612 native hook/event/heap fixtures, 12 success/latch/corrupt-list fixtures and two replay tests of actual prior private RAM free-list headers (65,800/42,112 and 17,432/4,216 free/largest) passed. Replays preserve displaced operations and intended continuations; no full emulator match or live gameplay performed. All new restoration halfwords checked against original executable, duplicate stock-restoration values match, no overlap with V19 active writes. Prior V19 guards and codes preserved byte-for-byte apart from normalized terminal newline.

To reproduce, place original SLUS_009.63, GAME.OVR, prior d.py, V19 Complete as v19.txt, V19 stock restoration as stock.txt and the scripts in one working directory. Run python v20.py and python test20.py. Optionally pass the two known private dump files in order to reproduce real-heap fixture results; these are not distributed. No original game assets, private dumps or PPF patches published.
