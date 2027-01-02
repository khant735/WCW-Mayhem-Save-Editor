# World War III Gameplay V19 — crash-dump-guided speech allocation bypass

2027-01-02 · USA retail SLUS_009.63 · 100% size · GameShark; partial user-confirmed four-wrestler loading, lineup-dependent crashes remain.

The owner confirmed V18 no entrance music and skip entrances work, but four different wrestlers still crash. New private raw RAM capture after crash identifies the first native allocation failure for the first time. Do not publish the capture or original binaries.

## Runtime evidence
V18 combined patches are present in the failure dump (800357F0 and 80037218 both 24040001, 800359B4=2404FFFF; V17 backstage gate 8001D360=10000076 and weapon initializer 800D3E88=00008821). The diagnostic branch at 80071FCC=12009EFC is active. The dump has a valid 5741h log:

| Address | Value | Meaning |
|---|---|---|
| 80059C60 | 00005741 | failure marker |
| 80059C64 | 000029F8 | requested 10,744 bytes |
| 80059C68 | 000029F8 | aligned search size 10,744 |
| 80059C6C | 00000000 | flags, main heap index 0 |
| 80059C70 | 800FDB18 | main heap descriptor |
| 80059C74 | 800118A0 | ASCII allocation name 'speech' |
| 80059C78 | 80034FB0 | native allocator return address |
| 80059C7C | 801E7208 | allocator SP |
| 80059C80 | 801E9BB0 | first free-block pointer |
| 80059C84 | 801FE698 | last free-block pointer |

All forward/backward links and eight free-block headers (4246h) validate in the crash snapshot. Sizes 16, 224, 32, 4,168, 4,216, 4,216, 3,592, 968 sum to **17,432 bytes**; largest contiguous block **4,216 bytes**. Logged first/last pointers agree with the snapshot. The request exceeds the largest free block by 6,528 bytes despite enough total free bytes. This is strong runtime evidence of main-heap fragmentation at the first failed request, not VRAM exhaustion. It is not a captured CPU exception PC and cannot exclude additional failures.

Original 80034FA8 calls native heap allocator 80071ED8, with delay slot 80034FAC computing size from directory entry offsets. The 80034F0C initializer loads the common speech range (ZZSPEECH.BIG entries 1–255) into one heap allocation, then registers up to 255 individual references. It is called at 800357AC before the entrance gate at 80035810, explaining why V18 skip does not avoid it. Native caller stores returned pointer in 8008BC58 and passes it to 8001520C without checking for null. The crash dump has 8008BC58=0. Shared audio buffer still 59,776 bytes at 80105388; event.dat 12,552 bytes still allocated at 801EF550. No change to either in V19.

## V19 diagnostic correction

Requires V18 Tight C (skip entrances, no music, no weapons, no backstage). V19 deliberately omits the preloaded speech and name banks; voiced introductions/commentary relying on these banks will be unavailable. It is not a full audio mute; event data, shared audio workspace, match setup, general gameplay sound effects and native streaming routines outside the suppressed callback are not changed. Other audio features need gameplay testing.

| Native word | Original | V19 | Purpose |
|---|---|---|---|
| 80034F58 | 00002821 | 10000028 | branch to 80034FFC, after bulk allocate/read and registration; original delay harmless; preserves old-pointer free and roster bookkeeping |
| 80035070 | 10400049 | 10000049 | skip initial per-wrestler name allocations after initializing all twelve name slots to -1 |
| 80035264 | 10400042 | 10000042 | skip match-start name reload after native existing-name cleanup |
| 80035438 | 10400042 | 10000042 | skip post-match name reload after native existing-name cleanup |
| 80030F74 | 27BDFFC0 | 03E00008 | return via native ABI instead of resolving speech handles |
| 80030F78 | AFB10034 | 00001021 | delay slot returns zero (native no-match result) |

800311A0 retains native table reset at 80030B60; 268 speech slots remain invalid/empty. 800313B4 still frees event and common data at teardown; native 80072148 checks null. The original 800351C8/8003539C cleanup paths still run and release positive preexisting name handles, then bypass new allocations. Direct JAL scan in original EXE/GAME/FLUFF identifies the bulk loader's only direct caller at 800357AC, five individual 80030B94 allocation callsites all within suppressed sections. 80030F74 is a speech dispatch routine; indirect callers remain possible; explicit no-match return avoids queueing unavailable bank IDs. This does not compact or otherwise alter the heap. It avoids the measured 10,744-byte contiguous request; additional per-name savings unmeasured. A future alternative to retain full voices is to reserve the speech block earlier, with lifetime/ownership and allocation-order testing.

## Codes

- [V19 Complete](GS_100_Complete_WW3_V19_Tight_No_Preloaded_Speech.txt) (V18 Tight C plus 12 new halfword writes).
- [Additional code only](GS_V19_No_Preloaded_Speech.txt) — use only with existing V18 Tight C, not V19 Complete.
- [Rollback to V18](GS_Rollback_WW3_V19_to_V18.txt)
- [Full stock restoration](GS_Restore_Stock_WW3_V19.txt)

Cold boot USA retail, one Complete only, World War III, same four distinct wrestlers. Verify loading and gameplay, ensure general sound effects, all three ring visuals/travel, camera, match end and winner sequence. If failure persists, export RAM immediately and capture CPU PC/EPC if possible. The V14 log remains active and can identify the next first failure. No CAM HUD.

## Verification

Runtime crash evidence confirms the first native allocator failure. Subsequent owner testing found V19 Tight Complete works with some four-wrestler lineups but crashes with others; the offline tests below are separate. Offline [v19.py](v19.py) validates original instruction words and no overlap with V18 C or restoration; preserves existing guard ordering. Replays 160 native initializer/cleanup/no-speech fixtures over 0–4 entrants, all 16 roster masks and previous common pointer absent/present; native table initialization, four name slots per table, no new loader calls and preserved previous allocation release. Positive stale-name cleanup path replayed twice. Audio playback and the full match not executed. [Verification output](Verification.txt). [Crash dump parser](../world-war-iii-gameplay-v18/inspect_ram.py) reproduces the runtime allocation report. Original retail binaries hash-match private archive manifest.

## Owner gameplay follow-up — 2027-01-02
The owner initially reported that **V19 Tight Complete worked with four**, then corrected the result: **some four-wrestler combinations still crash**. Preserve the successful test as partial, lineup-dependent evidence only. The 10,744-byte speech allocation failure in the V18 crash dump is still verified, and V19 avoids that request, but the next failure has not been captured. Different model geometry, texture dimensions/bit depth/CLUT allocations, costume assets, shared versus unique model/animation residency and allocation fragmentation are candidate causes; no correlation with visible costume simplicity is established. Compare failing and successful lineups with exact attire, raw RAM, allocator log and CPU PC/EPC if available. The exact lineups, match types, all ring interactions, audio, match end, repeated loading, and larger presets remain unverified. The intentional no-preloaded-speech, no-weapons, no-backstage and skip-entrances restrictions remain. Restoring voices via earlier contiguous allocation is future work, not a confirmed fix.


### Immediate return to menu — next owner test
At 100%, V19 Tight Complete with Ernest Miller, Juventud Guerrera, Lex Luger and Sgt. Buddy Lee Parker rendered the arena and wrestlers, then immediately returned to the main menu before timer countdown or movement. This is distinct from the previous crash; actual cause not captured. See [V20 memory diagnostic](../world-war-iii-gameplay-v20/README.md).
