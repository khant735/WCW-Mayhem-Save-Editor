# PMC submission and sleeper classification — 2026-12-22

Read-only USA retail trace using DATA.BIG, wrestler.pch, stats.psx, SLUS_009.63, GAME.OVR and FLUFF.OVR. See [previous role/response trace](2026-12-22-pmc-native-roles.md). No game assets or executable modifications are distributed.

## Two independent filters

Role is contextual: assigned finisher or taunt, opponent response, ordinary move candidate, front-end idle, etc. Move type describes the motion family independently of the assignment. All move types is the default; Submission holds includes Sleeper holds, and Sleeper holds selects only that subset. Other known moves is limited to verified exclusions in this pass; all unverified families remain Unclassified type. Signature assignment remains unresolved, not guessed from wrestling terminology.

The following retail families require the exact numbered ID, directory label, matching PCH class on both sides, attacker response flag clear, victim flag set and default response reference. Class is the raw byte at +9 in the 28-byte PCH metadata record; +25 is the response flag and +14 the default response halfword.

| Attacker / victim ID | PMC family | Native class | Move type interpretation |
|---|---|---:|---|
| 323 / 322 | BOSCRAB | 9 | Submission |
| 329 / 328 | CRIPFAC | 9 | Submission |
| 335 / 336 | LEGLOKI | 9 | Submission |
| 349 / 348 | BOSCRAB | 10 | Submission |
| 361 / 362 | LEGLOKF | 10 | Submission |
| 363 / 364 | LEGLOKC | 10 | Submission |
| 365 / 366 | LIONTAM | 10 | Submission |
| 368 / 369 | LEGLOKS | 10 | Submission |
| 418 / 419 | ARMBARB | 14 | Submission |
| 470 / 469 | SLPHOLD | 8 | Sleeper |
| 499 / 500 | SLEEPR | 6 | Sleeper |
| 450 / 449 | DDTINV | 8 | Other |
| 223 / 224 | MLTDWN | 1 | Other |

These are interpreted motion families, not a complete game-defined taxonomy. In particular class 8 includes both SLPHOLD and the inverted DDT. A class-only submission rule would be incorrect.

## Native gameplay evidence

Retail GAME.OVR RAM addresses (not file offsets):
- 0x800C2A90–0x800C2A9C obtains current animation metadata via actor +0x104 and reads class +9.
- 0x800BA660–0x800BA678 branches on the class 5–6 range.
- 0x800BB1D4 indexes the table at 0x800E8624 in class-dependent processing, with actor state conditions.
- 0x800BBDB8–0x800BBDF4 checks classes 12, 5, 6, 7, 11 and 13 before doubling an actor halfword.
- 0x800CD594–0x800CD5C8 indexes class table 0x800D7A28 and reads two halfwords.
- 0x800BC76C–0x800BC7D4 gates the equipped finisher using actor state and character +0x1EE, then reads the assigned animation +0x1EC.

Thus class has real gameplay significance, but sustained-hold state, escape, release, and exact submission victory logic are not yet proven. No isolated class byte is treated as a universal submission/sleeper flag. Existing synchronized pair duration and response requirements remain unchanged; the move type does not imply native physical contact or flag a mismatched-duration pair as synchronized.

## Separate roster and CAW titles

FE_MAIN.BIG/stats.psx has 112 little-endian string offsets at +4 after its count; alternating hometown and advertised finisher, in the verified 56-character wrestler.pch order. The first string begins at 452. The loader validates all ranges, NUL terminators, printable text and character order. Titles are attached only to that character's actual assigned finisher ID, not all copies of the animation ID in other banks.

FLUFF.OVR retains its separate native CAW title-key lookup. Do not replace either source with the other or infer extra move slots from a title discrepancy. ST and WS both assign ID 223 MLTDWN: roster text SCORPION DEATH LOCK, CAW text MELTDOWN. This proves different title sources, not that the actual MLTDWN animation is a Scorpion Death Lock. The distinct LEGLOKS family uses 368/369; LEGLOKF uses 361/362. The standing Scorpion Death Drop is not inferred from the roster title.

Retail comparison: 56 roster titles, 52 matched CAW keys, 16 literal matches, 36 literal differences and 4 unavailable CAW keys. Differences include spelling/spacing and do not necessarily indicate a different move.

## Verification

Archive-wide audit: 67 banks, 5,556 rows, 5,548 decoded, 8 pre-existing rejections. Per-row move types: 124 non-sleeper submission, 18 sleeper, 28 other known and 5,386 unclassified. Submission filter matches 142 rows including sleepers and victims. These are bank occurrences, not unique moves. FEIDLE1/2 stay isolated from gameplay metadata.

Portable regression tests exercise title offsets/order/ranges, separate role/type intersection, metadata/response checks, class-8 non-sleeper exclusion and front-end isolation. Reproduce using MayhemPmcAudit --list --stats stats.psx --fluff FLUFF.OVR --exe SLUS_009.63 DATA.BIG (or a retail disc image). The motion decoder, static model geometry and original game data are unchanged. Native gameplay visual parity and complete signature/hold-state classification remain future work.
