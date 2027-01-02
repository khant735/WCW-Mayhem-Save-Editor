# World War III Gameplay V18 — entrance music and entrance sequence isolation

2027-01-02 · USA retail SLUS_009.63 · 100% ring size · experimental GameShark diagnostics.

The owner reports that V17 Tight with C (no weapons and no backstage) still crashes with four different wrestlers. V17 Tight Complete already includes C; do not add it again. Prior V14 Reduced loaded four distinct wrestlers; V16 loaded three with all three rings rendered. V17's payload estimate is smaller than V14 Reduced, but the failure allocation/PC is still unknown. Do not infer that more memory removal will necessarily fix this.

## Audio residency and native replacement

Fresh original SLUS, GAME and FLUFF hashes match the private archive manifest. Retail executable:

- 80029474–800294C8 requests a stream workspace using 8007AA00(20,40) + C800h (51,200), allocates it under the name `strm` via 80071ED8, stores the buffer at 8009D574 and opens the stream context through 80077FC8. The handle is stored at 8009D570. The earlier successful two-wrestler raw RAM snapshot shows buffer 80105388, allocator header 424Dh and requested payload **59,776 bytes**; active stream 8008E6F8=-1, playback state 8008E6FC=0. This is a persistent work area, not the total music for one or four wrestlers.
- 80029DA0 stops scheduler tasks 47 and 46 then calls 800491D8 before starting a new song. The latter calls 800780DC with the common context, resets the active stream handle to -1 and playback state to zero. 800780DC cancels the active lower-level stream via 8007A638 if present, resets the queued-entry count and state, and releases audio allocation records through 80075BD4 when present. 8007A638 also releases its non-null audio resource pointers. These are audio-pool release paths, not proof of freeing the entire main heap workspace. The context and its main buffer remain allocated.
- A normal selected index (0–25; -1 is native silence) reaches 8004900C through the native wrapper. The loader looks up the directory index from 8008B8B0, obtains its disc position via 8007331C, and passes it to 800780BC with the existing context. 80077DF4 queues a stream using this context. No separate whole-track heap allocation is identified in this route. The speech/entrance announcement player at 80030F74 also calls 800780BC at 80031040 using the same context; do not simply free it. Archive playback is on-demand streaming through a shared work area, not evidence of simultaneous complete ASF residency.
- Native entrance function 8003574C has a pre-existing bypass keyed on config byte 8009C46F. Both entry and exit check this flag, the exit path includes cleanup and initialization. Do not blindly return from the entrance function. The normal initialization includes 80034F0C (speech data) before the gate, so skip does not eliminate all upfront entrance allocations. The old RAM snapshot also shows 10,744-byte speech data and 12,552-byte event data resident (8008BC58 and 8008BC5C); not removed in V18. No changes to shared buffer size, commentary, other gameplay sound or SPU allocation.

## Independent tests
**A — no entrance music:** all nine direct calls to 80029DA0 inside 8003574C (arena opening plus singles/team/third/fourth entrances) receive -1 instead of the selected music index. At each callsite the preceding native `sra a0,v0,16` (00022403) becomes `addiu a0,zero,-1` (2404FFFF). Original native stop, cleanup, call, delay slot and following entrance state are unchanged. Frontend music and other callsites not edited; announcer/entrance animation still run. This is suppression of stream loading/playback, not merely volume zero, but it does **not** release the persistent shared 59,776-byte buffer.

**B — skip entrances:** 800357F0 (90A4000F) and 80037218 (9044000F) both become 24040001, making their respective native gate read true, without writing the actual match configuration. Entry 80035810 follows the original bypass to 80037214; exit 80037220 then follows the native skip-specific cleanup/initialization through 80037228–800372A4. All stock setup before the entry gate, match-end setup and actual config values retained. This is a full sequence bypass, not a faster animation or altered match count.

**C:** both, redundant with respect to music in the skipped sequence but offered for isolation. No new memory cave and no overlaps with V17 Tight or stock restore. These resident code changes are global while enabled; use only for this WW3 diagnostic, not general matches.

| Test | Additional (with V17 Tight only) | Complete (includes V17 Tight and its no-weapons/no-backstage) | Independent restore |
|---|---|---|---|
| A | [18 writes](GS_V18_A_No_Entrance_Music.txt) | [Complete](GS_100_Complete_WW3_V18_Tight_A_No_Entrance_Music.txt) | [Restore](GS_Restore_V18_A_No_Entrance_Music.txt) |
| B | [4 writes](GS_V18_B_Skip_Entrances.txt) | [Complete](GS_100_Complete_WW3_V18_Tight_B_Skip_Entrances.txt) | [Restore](GS_Restore_V18_B_Skip_Entrances.txt) |
| C | [22 writes](GS_V18_C_Both.txt) | [Complete](GS_100_Complete_WW3_V18_Tight_C_Both.txt) | [Restore](GS_Restore_V18_C_Both.txt) |

[Rollback to V17](GS_Rollback_WW3_V18_to_V17.txt) · [Full stock restoration](GS_Restore_Stock_WW3_V18.txt).
Cold boot: disable all other WW3 codes, restore entries and DBGMNU, select only one Complete or V17 Tight plus one independent V18 test. Same four distinct wrestlers, event 0D (WW3). Test A, then B on separate cold boots, then C if necessary. If A fails and B works, sequence-specific loading/processing becomes suspect, not necessarily audio. If both fail before entrance, test a crash dump and compare with the same lineup in V14 Reduced; failure may occur before either patch takes effect.

## Capture on failure

The existing V14 diagnostic remains in every Complete. Immediately after crash dump raw PS1 RAM (2 MiB or 8 MiB mirrored export), not a save-state container. If possible record PC/EPC and exception cause. Log at 80059C60–80059C87; first word 5741h means first native allocation failure captured. [inspect_ram.py](inspect_ram.py) reads the record, checks linked free-block headers and reports snapshot total/largest, aligned request and caller address. It also reports the shared audio workspace; this is not a live heap trace. Validated against earlier successful capture: 7 blocks, 65,800 total, largest 42,112; no failure marker in that earlier (pre-diagnostic) capture. A missing marker does not rule out fragmentation, bad pointer, VRAM or GPU faults.

## Validation boundary

[v18.py](v18.py) checks original words, enumerates all nine direct calls within entrance function, verifies no overlapping halfwords and exact original restoration, and retains V17 guard ordering. V7 delayed-load/branch interpreter executes 162 native stop/no-playback callsite combinations, 512 entry/exit flag branch pairs, four native stop-state cases with low-level audio calls intercepted. [Results](Verification.txt). No gameplay/emulator test in this pass, no actual RAM savings claimed. No proprietary executable or audio data distributed.

## Owner gameplay follow-up — 2027-01-02
Both entrance-music suppression and skip entrances work. Four distinct wrestlers still crash. The new crash dump records first allocation failure `speech` (10,744 bytes) at 80034FA8 before either entrance test takes effect, with 17,432 free bytes total and largest 4,216. See [V19 crash-dump-guided bypass](../world-war-iii-gameplay-v19/README.md).
