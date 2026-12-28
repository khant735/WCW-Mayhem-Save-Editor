# Billy Kidman, Rey Mysterio and contextual finisher candidates

Follow-up to commit 56bfc22233e91c384ad93593626ebc420dd5091b and
the user-supplied BK_psx.p3o diagnostics. Original July/USA retail
DATA.BIG archives and executables were available. The roster and CAW
display-title strings below come from the user's retail diagnostics;
FE_MAIN.BIG and FLUFF.OVR were not supplied in this pass.

## Confirmed duplicate animation records

The selected Kidman record is not merely a similar-looking clip.
Re-read 32 relevant records per revision by archive directory and
stored range, and checked their SHA-256 against the committed
[full census](pmc-census-2026-12-28/full-fingerprints.zip).

| Role | July ID | Retail ID | BK row | RM row | Ticks | Keys |
|---|---:|---:|---:|---:|---:|---:|
| HURAA attacker | 214 | 220 | 90 | 94 | 61 | 32 |
| HURAA_D response | 213 | 219 | 91 | 95 | 61 | 36 |

Within each revision both banks have byte-exact HURAA and HURAA_D
records; across revisions both decoded fingerprints match. The
decoded SHA-256 values for these clips are respectively
e72d818b647cb8bffedb59fee5dde7f9126909943c0fa5454b7518085c265103 and
38604d88d495fedb78c5f13e96ff3fc8c1cb851a262c0d95df59e56065d1d33a.
Both have the same native PCH-equipped ID and the +14 response is
the flagged victim of class 1. Kidman's title key is 3 and Rey's
30: the title key is not itself the move ID.

## Distinct aerial candidate

Kidman's bank contains the following class-12 clips, as well as
the class-4 reaction candidate:

| Record | July row / ID | Retail row / ID | Ticks | Metadata role |
|---|---|---|---:|---|
| TBKSHOT | 74 / 315 | 73 / 321 | 72 | 0 |
| TBKSHOT | 75 / 300 | 74 / 306 | 29 | 0 |
| BKHITV | 44 / 265 | 75 / 271 | 31 | 0 |
| TBKLAXE | 80 / 307 | 80 / 313 | 55 | 0 |
| HEDSCA | 81 / 306 | 81 / 312 | 75 | 0 |
| HEDSCA_ | 82 / 305 | 82 / 311 | 65 | 1 |

July row positions for the other records vary: check the actual
directory or native ID when selecting a clip, not just a row number.
The primary TBKSHOT's decoded SHA-256 is
dc6dfd54b9cff35ad594cbefc110082b770f196a0350f6930a17a366b2480c51
in both revisions. Its +14 candidate is the shorter same-label
TBKSHOT (300/306); +18 selects the class-4 BKHITV (265/271).
Neither target carries a response-role flag, so this is not a
strict flagged same-bank victim pair. +14 could be a contextual
reaction or a related stage; its precise role and trigger remain
unverified. The response selector in retail 0x800C2D24 branches
on actor/context and class 12 (0x800C2DB8–E0), not on the name
TBKSHOT. This is not a trace of the actual aerial input dispatch.

Original wrestler.pch entries (508-byte roster records) contain
Kidman's native ID 315/321 at each of six aligned halfword
offsets +0xC4,+0xCA,+0xD0,+0xF0,+0xF6,+0xFC. The equipped
+0x1EC remains 214/220. Rey instead has 302/308 in the first
three fields and separate 314/320,313/319,314/320 in the latter.
Field offsets are verified; exact button, opponent orientation,
turnbuckle occupancy and selection semantics are not.

The longer TBKSHOT is **not unique to Kidman**: matching decoded
records and the corresponding roster assignment occur in MG,
DD, LJ and SO as well. Kidman is the only one of these five
with the additional first three matching fields. Two retail
legacy banks have a numeric 321 footer on unrelated STMBDY
records; those are not active-namespace matches. No record
explicitly named SHOOTING STAR PRESS was established.

## Hogan, Sting and Wrath comparison

| Wrestler / candidate | July ID | Retail ID | Roster halfword offset |
|---|---:|---:|---|
| HH LEGDROP | 328 | 334 | +0x9A |
| HH PWRSLAM | 231 | 237 | +0x1EC |
| WS/ST LEGLOKI | 329 | 335 | +0x9A |
| WS/ST LEGLOKS | 362 | 368 | +0xB0 |
| WS/ST/WR MLTDWN | 217 | 223 | +0x1EC |

Sting's costumed banks contain byte-exact LEGLOKI and LEGLOKS
attacker/victim pairs within each revision. Their durations are
222/221 ticks and 210/195 ticks respectively. Wrath's bank
does not contain either of those assignment IDs (335/368 in
retail) in the observed contextual fields. Wrath and both
Sting banks share byte-identical MLTDWN / MLTDWN_ records
(138/119 ticks) within each revision. These comparisons support
investigating ground/submission context in addition to the
equipped finisher; they do not establish the exact Scorpion
Death Lock sequence or identify the leg-lock clips by visual
movement. Refer to the existing native equipped-finisher trace
in [response timing](2026-12-28-pmc-response-timing.md).

## F8 diagnostic extension

F8 now reports matching aligned halfwords in the selected
model's observed PCH region +0x98..+0x112 when the selected
bank is its active gameplay bank. They are explicitly raw
offsets, not named input slots. Response candidate lines now
report the target action class and response-role flag, including
a warning when a target lacks the victim flag. This avoids
confusing the TBKSHOT candidate with a strict victim pair.
No automatic response selection, equipped animation, clip
timing or original assets were changed.

For runtime testing, select BK_pw.pmc ID 321 (July 315) with
root travel enabled, preview its related 306 and 271 records
separately, and compare against an actual in-game aerial input
capture. The HURAA pair remains the verified equipped preview.
The native selector path and per-frame move transition must be
observed before relabeling TBKSHOT as Shooting Star Press.

## Validation

Portable catalogue and diagnostic regression suites passed after
rebuilding. A read-only C++ harness used the original two DATA.BIG
archives and executable-anchored profiles to decode TBKSHOT and
verify the new six-offset diagnostics, target classes/flags and
strict pair rejection. The six game inputs retained their previous
SHA-256 values. No emulator capture or wrestler model assets were
used; native aerial input dispatch and visible motion remain WIP.
