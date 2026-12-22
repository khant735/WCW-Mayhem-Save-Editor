# Retail finisher, taunt, front-end idle and response trace (2026-12-22)
 
Follow-up to [the initial catalogue trace](2026-12-22-pmc-catalogue.md). The actual USA retail DATA.BIG, SLUS_009.63, FLUFF.OVR, GAME.OVR and extracted PMC/PCH files were inspected locally. This supersedes the earlier speculative PCH text and signature-name matching; original resources are not included in this repository.

## Original finisher titles and move assignments

The 56 character records in wrestler.pch have a stride of 508 bytes after the 12-byte header. The two-letter bank code is at record +0x1F8, finisher ID at +0x1EC, and CAW title key at +0x1F2. GAME.OVR reads the finisher halfword at 0x800BC77C; 0x800BB8F4 compares the opponent's current animation ID to the equipped finisher slot. The CAW title is not an animation directory label.

FLUFF.OVR load base is 0x800B08E0. The native table at RAM 0x800E8BD8 (file 0x382F8) has 52 physical rows, stride 12: wrestler-name pointer, title pointer, moveset key. The code at 0x800C94C0 references the table, and 0x800C9570/74 reads the CAW record key (+0x3C) and compares the table key (+8). The table is parsed only after checking three original instruction words. The menu iteration appears bounded to 51 in one path; 52 is the physical table size, not a claim that all options are exposed. The parser retrieves the original spelling and spacing directly from the user's mounted disc.

All 56 assigned finisher IDs are present in their associated banks. 52 match CAW title keys; AW, JH, SS and SY have no matching key in this table. Examples:

| Wrestler | CAW title (native spelling) | PMC label | ID | Default response |
|---|---|---|---:|---:|
| Bam Bam Bigelow | ASBURY PARK | PILDRVR | 229 | 230 |
| Diamond Dallas Page | DIAMOND CUTTER | DIAMCUT | 202 | 201 |
| Goldberg | JACKHAMMER | PWRSLAM | 222 | 221 |
| Lex Luger | GORILLA PRESS | GORILLA | 214 | 213 |

The CAW menu is not necessarily the roster-screen biography. At the time of this trace FE_MAIN.BIG/stats.psx had not been supplied. See the [subsequent roster-title and move-type trace](2026-12-22-pmc-submission-types.md) for the recovered biography titles. Separate signature assignments remain unverified. No invented title is substituted for an absent key. Same animation ID on another wrestler does not imply the same assigned role.

## Taunts and other roles

GAME.OVR 0x800C368C and 0x800C36C8 reference the PCH character halfwords at +0x1E8 and +0x1EA. All nonnegative assigned taunt IDs fall in 517–567. The 51 records in that range have action class 18 at metadata +9 and response flag +25 clear. The secondary PCH table begins at file 0x823C, with 570 records of 28 bytes. The two relocated offsets at +0/+4 point into binary payload, not full display strings: the retail sample returned no meaningful text. Removed the earlier speculative text-based title/classification logic.

The filter prioritizes the equipped finisher, equipped taunts, class 18, and native response flag; label-based ordinary moves, general, movement and idle are explicitly candidates. Signature remains a separate unverified category (empty until evidence is found). DBLXHND 379 remains a move candidate.

## BA and LM

The actual BA bank has 113 directory rows (111 decoded); LM has 89 (88 decoded). Neither code appears in the native 56-entry selector table at 0x8008ED14 or PCH roster code list. The indexed MOTEX archive has no matching BA/LM wrestler model. Move-slot overlap with existing roster banks was non-unique and does not prove identity. BA and LM are therefore labelled unassociated in this retail loader, not assigned guessed names. SR is also absent from the selector table but has associated model assets. Unselected does not prove never used.

## Roster idles

fluff.pmc contains two numbered clips, both successfully decoded: FEIDLE1 (local ID 0, 175 ticks) and FEIDLE2 (local ID 1, 165 ticks), total 24 keys. The front-end loads this bank independently (SLUS 0x80013C04–10); FLUFF initialization and wrap check at 0x800CD43C–0x800CD474 and 0x800CD9F0–0x800CDA6C show actor selector and fixed-point time. Do not apply the gameplay PCH role/response metadata to these front-end IDs. The observed wrap path resets selector to zero; exact second-idle trigger remains unverified.

The viewer suggests fluff.pmc first for a skeletal model but starts in static bind pose. Choose either named idle and Play PMC, or step ticks. No invented automatic alternation. The original per-model gameplay bank remains selectable.

## Synchronized opponent comparison

GAME.OVR 0x800C2D24 chooses opponent animation using metadata +14 (default), +16, +18, +20 and +26 depending on state. Metadata +25 identifies a response role; 151 records have this flag. The comparison is enabled only for a unique numbered attacker record with a unique default response record in the same bank, a set response-role flag on the target and matching decoded durations. The same motionTick samples both poses. There are 317 qualifying bank/row occurrences across the retail archive, not 317 unique moves. For example Lex Luger's 214/213 has 124 ticks; Goldberg's assigned 222/221 has unequal durations and is intentionally refused by this strict comparison.

The Compare pair checkbox renders two instances of the selected model separated for inspection, sharing a clock and camera reference. This validates decoded timing and role pairing, not native opposing-wrestler contact, offset, orientation, actor state, actual opponent texture/model selection or gameplay clock. Unequal clips are not stretched or forced into a loop together. Root travel remains optional. No behavior changes to the existing single-model decoder, static renderer, bind OBJ export or original game.

## Verification and reproduction

Actual archive audit: 67 banks, 5,556 records, 5,548 decoded, 8 rejected. Four animfe records use unsupported motion quantization. Four footer IDs exceed the verified 570-slot table: BA 572 and 571; LM 571; SR 573. No unsupported ID is forced into the existing table. Raw assets remain unchanged. Executable channel mapping and scale 336 confirmed.

Independent local evaluation with BB_psx.p3o applied all 340 idle ticks and 581 ticks of five BB attacker/response pairs (206/205, 214/213, 218/217, 468/467, 323/322). Both idles and all five attacker poses change across the timeline; pair vertices/faces are correctly doubled at each tick. Local software-raster previews also showed both idle sequences and two paired sequences, and exposed an asymmetric separation offset, now corrected and regression-tested. These are not a visual comparison to native gameplay footage. Portable synthetic tests cover table anchors, contextual role filtering, pair uniqueness and mesh indexing.

```
MayhemPmcAudit --list --fluff FLUFF.OVR --exe SLUS_009.63 DATA.BIG
MayhemPmcAudit --list Mayhem.cue
```

The complete audit deliberately exits nonzero for the eight unresolved records. Verify the Windows build via the repository Actions workflow; visual confirmation on the user's system, original roster biography titles, BA/LM ownership, second-idle trigger and native two-actor alignment remain WIP.
