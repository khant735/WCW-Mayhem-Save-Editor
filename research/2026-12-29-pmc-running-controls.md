# Running input, rebound and contextual attacks (2026-12-29)

Continuation of [loading-screen control research](2026-12-29-pmc-loading-controls.md) (Build 167). Evidence: unchanged July/retail GAME.OVR, main executable default pad anchors, each original DATA.BIG, and the twelve archived loading screens plus six controller layouts. The previously reported user observation was R1 starts a run, release it and press a face button; repeated rope bounces can disrupt the attempt. The loading-screen diagrams do not specify all running attack conditions. This is a static trace, not a new emulator capture.

## Native state and animation requests (not interchangeable)

| Path | USA retail | July prototype |
|---|---|---|
| State 6 handler | 800c69b8 | 800c900c |
| Running helper | 800c4d70 | 800c7570 |
| Current/pending clip check / request | 800c4da4..800c4de8 | 800c75a4..800c75e8 |
| Native clip-start helper | 800c2a10 | 800c53ec |
| Run stop / latch path | 800c4fc4..800c508c | 800c77c4..800c788c |
| Face-input hand-off | 800c50ac..800c50f0 | 800c78ac..800c78f0 |
| Ordinary action dispatch | 800bf8d8 | 800c2674 |
| Context 3 classifier branch | 800bef34..800bef98 | 800c1d70..800c1dd4 |
| Ring boundary helper | 800b7570 | 800ba920 |
| Conditional state 73 request | 800b7874..800b787c | 800bac08..800bac0c |
| State 73 handler | 800ca0e0 | 800cc258 |
| Rebound animation request | 800ca10c..800ca118 | 800cc270..800cc27c |
| Conditional return to state 6 | 800ca1d8..800ca1dc | 800cc318..800cc31c |

The running helper requests base_pw RUN_ORP (retail ID 89, July 83) if neither current +D0 nor pending +D2 matches it. The previous state (+64) of 73 selects a3=0 rather than 3; this is a clip-start argument, not a measured blend duration. The earlier helper predicates still apply.

The running helper clears actor +BE bit 0x400, sets 0x80, and loads the normalized input from control +40 (actor control pointer +194 retail, +190 July). For a human-controlled actor (+82 nonzero) with signed +C8 >= 11, neither R1 nor a direction (mask 0x20f zero) clears control +1. Otherwise, if no face input and control +1 is zero, actor +42 is set to 2. Actor +89 or +86 nonzero also sets +42 to 2. Nonzero +42 clears +83 and the running flag, requests state 3 and invokes another helper. Otherwise +40 is set to 5. These are field values, not physical speeds or a verified frame count.

The subsequent running hand-off requires **R1 released** (mask 0x200 clear), at least one face button (mask 0xf0 nonzero), actor +BE bit 0x200 clear, and actor state +60 not 14. It sets +83=1 and calls normal action dispatch. This confirms a native path consistent with the user's observation, but is not sufficient for a successful hit. A preceding stop or rebound branch can change the context.

## Context 3

The classifier checks equal actor/opponent +68 location values, or actor location 1 and opponent location 3, or opponent state 50. It then tests actor word +BC mask 0x00a00000 == 0x00800000 (i.e. halfword +BE flag 0x80 set and 0x20 clear) and opponent +AE == 0. Conditional return is context 3. Earlier classifier conditions may preempt this branch.

Both native row 3 tables are `1,13,13,1,13,13,1,13,13,1,1`. State 13 is the ordinary assigned action selection. Fallback maps resolve columns 3, 6 and 9 to 2, 5 and 8 respectively. Square and R2 do not route to state 13 in this row. The six assigned columns (1,2,4,5,7,8) across 56 wrestlers produce 336 PCH assignments per revision; every one resolves in its own bank and is class 5. Actual labels: CLTHFL, CLTHRUN, DRPKIKB, FLBDYPR, HEDSCFL, KNCLIP, KNFL, SHDBLKF. Labels are not guarantees of move identity. Class 5 contact component limit differs (320 retail, 480 July), as already documented in [move eligibility](2026-12-29-pmc-move-eligibility.md).

## Boundary/rebound

The location-1 boundary helper has additional movement, flag and speed conditions before state 73. Retail uses destination magnitude 1600; July has extra coordinate-sign guards and a 480 destination variant when +BE bit 0x200 is set, otherwise 1600. These are raw game coordinates, not viewer units. Both save +40 into +C0 on the state-73 branch. State 73 calls movement processing, then conditionally requests RPRN (retail 87, July 81) with a2=1, a3=0 when signed +C8 <= 0; retail additionally checks a facing helper and may skip the clip request. Both clear +83/+84 and transform +BE (clear 0x400, set 0x80). A later conditional path requests state 6 again. This supports a distinction between running and rebound states; it does not establish an exact bounce count, controller timing window, or automatic targeting toward ropes.

## Editor and verification

F8 adds the statically verified running hand-off and row-3 face input/fallback matches. The new **Native controls: running and rebound** filter is opt-in: exact qualified wrestler-bank PCH assignment, class 5, state-13 route, or the two verified class-0 shared base clips. Both executable and overlay anchors must match. Old filters are unchanged; no clip timing, root motion, automatic contact, state simulation or original files altered.

Portable C++ six-suite regressions and whole original archive audits completed: 67 banks each, retail 5,556/5,556 and July 5,550/5,550 records decoded; 86 matching records in each revision (84 wrestler records plus two shared). `tools/verify_pmc_running.py retail-GAME.OVR july-GAME.OVR` executes bounded selected instructions including branch delay slots against synthetic field values: 4,096 hand-off, 256 context-3, 8 running-start and 160 stop cases per revision. External calls are not executed. Original file hashes unchanged. F8 routes and clip IDs are static evidence rather than playable gameplay emulation.

Unresolved: exact reversal trigger and REV1/2/3 dispatch, running grapple contexts 2/4, repeated rebound timing, collision versus attacking hit, submission loops/rope breaks, world positioning, chained finishers and remaining unknown states. These have not been implemented speculatively.
