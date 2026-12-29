# Native front-end idle sequence — 29 December 2026

Baseline main commit 69ef9e06ea05a8581b24a20d5a9e6df762cf5d10. Both original FLUFF.OVR files now available from the owner's private research archive. No original game contents are distributed or modified.

## Provenance

| Revision | Bytes | CRC32 | SHA-256 |
|---|---:|---|---|
| July 1999 | 290652 | F7277AEC | c9ac5d762df33ea28646fa9364facbe8b47a2afeacb5f518320cdbfda890df73 |
| USA retail | 314916 | A6195AEB | d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426 |

Both overlays, DATA.BIG, MOTEX.BIG, executables and GAME.OVR inputs matched the owner's archived hashes; originals are read-only. The earlier default selection of FEIDLE2 was correct for initial July selection but the continuous single-clip loop was not.

## Static native instruction evidence

Overlay mapping bases: July 0x800B4260, retail 0x800B08E0.

| Operation | July | Retail |
|---|---|---|
| Initialize actor halfword +0x48 | 0x800CC594–9C sets 1 | 0x800CD438–3C sets 0 |
| Selector call with +0x48 as argument | 0x800CC5C0–D8 | 0x800CD460–78 |
| Speed argument 4096 | 0x800CC5E0–E4 | 0x800CD480–84 |
| Retrieve duration, compare actor+0x40 cursor >>12 | 0x800CCAE0–0x800CCB08 | 0x800CDA00–28 |
| Increment +0x48, wrap | 0x800CCB0C–2C: unsigned counter <2 | 0x800CDA2C–48: reset nonzero to 0 |
| Clear cursor +0x40 and select new ID | 0x800CCB30–54 | 0x800CDA4C–70 |
| Executable duration helper | 0x80057AD8 | 0x80054AD8 |
| Executable selector | 0x80047118 | 0x80043D58 |

The duration helper reads record+2 as a halfword footer offset and reads its byte +4, matching the numbered PMC footer duration. Wrap executes after the cursor reaches/exceeds duration. For valid initial IDs, July progression is 1,0,1,0; retail is 0,0,0. These are the observed front-end paths, not proof all UI contexts use them. This supersedes the unconfirmed sequence hypothesis in the 23 December research.

## Correction

Automatic July roster selection follows FEIDLE2 (165 ticks) then FEIDLE1 (175 ticks) on a 340-tick inspector cycle: ticks 0–164 and 165–339 respectively, then repeat. Retail still loops FEIDLE1. Enable alternation only when the mounted disc is detected as prototype, original overlay code anchors match, and both local ID/label pairs decode. Manual selection of either row keeps isolated playback; reselect the model to restore default automatic mode. Additional automatic idle scene tracks use the same phase calculation; they do not extend a running gameplay primary clip solely for idle looping. The caption and F8 show the actual sampled row and local tick; the initial dropdown selection stays FEIDLE2 when the automatic sequence is active. Scene timing and manual root travel are still inspection features, not a recreation of native transitions or world motion.

## Validation

- tools/verify_pmc_fe_idle.py takes retail overlay/executable, then July overlay/executable. Checks native initializer, wrap, selector, cursor reset, executable duration helper and completion branch; evaluates all 65,536 halfword counter inputs per revision and eight valid sequential transitions. No emulator or game code patch needed.
- Six portable GCC C++20 regression suites (motion, scene, weapon, catalog, diagnostics, identity) pass. New timing fixture checks three 340-tick cycles, exact boundaries and invalid duration. No change to raw record/decoded fingerprints.
- MayhemPmcPoseAudit with optional FLUFF.OVR, DATA.BIG, MOTEX.BIG and the appropriate executable: both revision profiles verified; 56 models / 4,945 clips / 29,670 primary pose samples per revision, zero failures. Both Goldberg idle clips were sampled at integer and half ticks (1,360 samples per revision). July cycle additionally sampled 680 integer poses across two cycles; retail rejects the July anchors and retains FEIDLE1.
- Original input SHA-256 values rechecked after tests.
- No live emulator, Windows interactive visual or full gameplay parity claim. The 30 Hz cycle durations are the preview policy; actual video frame presentation and front-end transitions are not measured here. Hogan's Running Leg Drop mapping, linked gameplay contact/orientation, skeletal runtime matrix parity, submission/chained moves and legacy action-state dispatch remain open.
