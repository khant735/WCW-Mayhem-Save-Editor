# Complete single-ring Ring Size Modifier V1–V7 — 2027-01-01

WCW Mayhem PS1 USA retail (SLUS-00963). GameShark RAM writes only; no PPF. This is a consolidation of the existing recommended core groups, not a new movement or geometry patch. The 125% V6/V7 gameplay setup was accepted by the project owner, including weapon placement. Earlier V2/V3/V4 confirmations establish walking, running/turnbuckle, exit and re-entry improvements in the reported configurations. Exact earlier optional groups and percentages were not always reported, and the project owner subsequently confirmed the complete consolidated 125% entry works (“That worked.”, 2027-01-01). 150% and 200% remain offline-verified diagnostic presets.

## Complete presets

| Width and length | Complete code | Runtime status |
|---|---|---|
| 125% | [GS_125_Complete_Single_Ring.txt](GS_125_Complete_Single_Ring.txt) | Recommended; consolidated 125% entry user-confirmed in gameplay |
| 150% | [GS_150_Complete_Single_Ring.txt](GS_150_Complete_Single_Ring.txt) | Offline only |
| 200% | [GS_200_Complete_Single_Ring.txt](GS_200_Complete_Single_Ring.txt) | Offline only; diagnostic, arena/camera limits may remain |
| Original 100% | [GS_Restore_Complete_Single_Ring.txt](GS_Restore_Complete_Single_Ring.txt) | Byte-exact offline restoration of default stack |
| Original 100% plus optional experiments | [GS_Restore_All_V1_V7_Including_Optional.txt](GS_Restore_All_V1_V7_Including_Optional.txt) | Byte-exact original values across all known V1–V7 groups, including excluded ones |

Use **one** preset, starting at 125% before a fresh match on a clean retail boot. No separate V1–V7 cheat entries are needed. Do not combine the bundled preset with individual entries, other percentages or optional cage visual. These are long codes: each default preset has 686 unique 16-bit writes plus 372 immediately preceding overlay conditions (1,058 lines). Cheat-device entry-length limits are untested; if necessary, split at complete guard/write pairs or use the original groups. Do not split a D00B08E0 0006 line from its following write. Disable all scaled cheats before applying the corresponding restoration and cold boot; already allocated meshes and actor states are not retroactively rebuilt. If optional experiments were enabled, use the comprehensive 832-write restoration instead (1,348 lines). Restoring the single-ring modifier does not restore another unrelated cheat, game patch or the WW3 layout.

## Included groups (default)

| Version | Source groups | Writes |
|---|---|---:|
| V1 | Main README Visual and Gameplay | 166 + 183 |
| V2 | Body Bounds, Apron | 20 + 20 |
| V3 | Running Rope Transition, Turnbuckle Climb Anchor | 8 + 2 |
| V4 | Reentry Eligibility | 6 |
| V5 | Fence Visual, Ringside Collision | 64 + 98 |
| V6 | Arena World Visual | 72 |
| V7 | Ringside Weapon Spawn | 47 |
| Total | 11 groups | 686 |

Preserves horizontal scaling, original ring height, wrestler scale, running and animation speeds as in the source groups. The V5 200% fence fix from the V6 follow-up is retained: 80048F30 FFF0, 80048F4C FFE9, 80048F5C FFE5. No new code values or hooks are introduced. Earlier exit and entry fixes are represented by the recommended V3/V4 baseline, not an assumption that the user enabled V2's full experimental Entry/Exit group.

## Excluded experiments

V1 optional Cage Visual; V2 full Entry/Exit and Side Selection; V3 Corner Interactions, Paired Movement, Linked Running Travel (possible Irish whip); V6 Stage FX and Entrance Route; V7 Weapon Drop Boundaries, alternate on-mat spawn and ramp. These remain available in the original research directories, but are not part of the default stack. Four V2 exit-only experimental writes are intentionally not included, since no separate confirmation of that optional group was recorded. Six re-entry writes from the same V2 group already occur in V4. Weapon drop boundaries are optional rather than proven required for the user-confirmed spawn fix.

## Address overlap audit

No duplicated or conflicting write among the 686 default addresses. Across all original groups, six V2 full Entry/Exit and V4 Reentry Eligibility addresses coincide with identical values for all sizes and restoration; default retains V4. V1 optional Cage Visual and V5 Fence Visual share four halfword addresses at two loader hooks (two lower halfwords conflict); V5 is retained, cage excluded. The guard conditions repeat intentionally and are not writes. The complete WW3 V3 125% set has 404 write addresses and none overlap the default single-ring stack; this establishes address-level compatibility only, not integrated gameplay. See [Overlap_Audit.csv](Overlap_Audit.csv), [Group_Manifest.csv](Group_Manifest.csv) and [Address_Audit.csv](Address_Audit.csv).

## Verification

Source revision: `a2079d0b0c05698f753de9a291aa65fd1dfba035`. V1's eight main README Visual/Gameplay/restoration blocks were cross-checked against the original local V1 ZIP byte-for-byte after whitespace normalization. V2–V7 files and address audits were retrieved directly from GitHub. Three private original retail binaries were freshly retrieved from the owner's Google Drive; their SHA-256 hashes match the recorded research.

All 3,352 per-preset source halfword entries (including optional groups, excluding separate V1 cage probe) match their original audits and original restoration values. The 686 default addresses are unique, original values checked directly against the resident EXE and GAME.OVR. Each complete preset applied to an in-memory retail copy and restored byte-for-byte. Overlay condition passes stock GAME.OVR (0006), rejects stock FLUFF.OVR (0005). Comprehensive optional restore checks all 832 stock halfwords and synthetic changed-byte round trip. No copyrighted retail files included. Run `python verify.py /path/to/private/retail/files` to repeat the consolidated file checks. [Verification.txt](Verification.txt).

No independent emulator/gameplay run was performed by the researcher; subsequent owner gameplay confirmation applies to the consolidated 125% entry. This does not establish all match types, cage, weapon drops, Irish whips, camera clipping, code-cache behaviour, cheat engine limits, or gameplay at 150/200%. Prior research remains authoritative for the original behavioural tests.

Original research: [V1 main README](../../README.md#2026-12-31--125-width--length-ring-size-gameshark) · [V2](../ring-boundary-v2/README.md) · [V3](../ring-boundary-v3/README.md) · [V4](../ring-boundary-v4/README.md) · [V5](../ring-boundary-v5/README.md) · [V6](../ring-boundary-v6/README.md) · [V7](../ring-boundary-v7/README.md).
