# 2026-12-29 — Native reversal table, match-size bank loading and input gate

Continuing Build 168 ([running controls](2026-12-29-pmc-running-controls.md)). Original July and USA retail executables, GAME.OVR and DATA.BIG only; no changes to game files. This documents static control flow and bounded instruction fixtures, not emulator gameplay testing.

## Native archive loader and roster set

Both main executables contain the original strings at file offsets 0x850 (rev3_pw.pmc) and 0x85c (rev1_pw.pmc). The branch checks match setup byte +0x18; equality to 4 chooses REV3, otherwise REV1. The previous weapon-bank load is gated by a count below 4. Both overlays also copy each original wrestler PCH byte +0x23 to actor +0xB2 and overwrite PCH +0x23 with 3 when the match participant count is >=4. July's explicit debug string labels byte +0x23 “reversal set: %d”. No explicit REV2 loader is established by this trace; the archive comparison below identifies its exact contents, not proof it is unreachable in every path.

| Anchor | Retail | July |
|---|---|---|
| Bank decision and load | 80014024..8001404c | 80015180..800151a8 |
| PMC load helper | 800540a0 | 800570a0 |
| Reversal set backup/override | 800b66d0..800b6708 | 800b9acc..800b9b00 |
| Metadata relocation and table copy | 80021140..80021260 | 80022400..80022520 |
| Reversal table destination | 80087cf8 | 8008aad8 |
| Incoming action-class column table | 800d8624 | 800dbeb0 |
| Reversal candidate selector | 800badb4 | 800bdf28 |
| PCH set/column lookup | 800bb06c..800bb0a8 | 800be1e0..800be21c |
| Selected clip request on defender | 800bb0cc..800bb0ec | 800be240..800be260 |
| Main human reversal check | 800bb10c | 800be280 |
| Exact default/effective input scan | 800bb348..800bb390 | 800be444..800be48c |
| Face-mask equality gate | 800bb414..800bb42c | 800be510..800be528 |
| Candidate-selector call | 800bb510 | 800be5f0 |

Both PCH revisions have 56 original roster entries: set 2 has 22, set 3 has 34 (identical membership). Examples: Hogan, Goldberg, Nash, Hall and Bigelow are set 2; Sting (both), Rey, Kidman and Benoit set 3. This is an assigned reversal animation set, not an inferred wrestling style or skill rating.

## Exact copied PCH table

The final metadata entry's second 32-bit relative pointer (at metadata end minus 24) relocates against the payload immediately after the length word. The executable calls strlen on this string and copies 88 bytes immediately after its terminator. Offsets in wrestler.pch are retail 0xc50c and July 0xc458. The two rows 0/1 consist entirely of -1. Rows 2/3 contain these IDs (retail / July):

| Column | Set 2 | Set 3 |
|---|---|---|
| 0 | PUNREVA 413 / 407 | PUNREVB 426 / 420 |
| 1 | KIKREVA 408 / 402 | KIKREVB 422 / 416 |
| 2 | GRPBAKA 400 / 394 | ARMBARB 418 / 412 |
| 3 | JAWBRKB 428 / 422 | same |
| 4 | BAKDROP 480 / 474 | same |
| 5 | FACESLM 487 / 481 | same |
| 6 | SIDSTPD 424 / 418 | same |
| 7 | PWRBMBR 569 / 563 | same |
| 8 | CHRREVC 416 / 410 | same |
| 9 | WEOREVA 401 / 395 | BATREVD 414 / 408 |
| 10 | GRPHAMA 406 / 400 | LEGTAKE 420 / 414 |

All table attacker IDs have role flag 0 and a same-class, flagged default response at +14. REV1 contains exactly both rows' union of 16 pairs (32 records), REV2 exactly set 2 (11 pairs / 22 records), and REV3 exactly set 3 (11 pairs / 22 records) in both revisions. All 44 subset records are **byte-identical to their same-ID REV1 records within each revision**. Six pairs are common to both sets; five are unique to each. The PCH table (not label guesses) resolves classes 6,13 and14 in these banks. Identities are not deduced from the wrestling move names alone. July-to-retail footer shift is +6 for all entries.

The selector reads incoming metadata byte +9 and an identical signed 20-byte nominal column map: -1,2,0,1,-1,6,5,-1,3,-1,-1,7,-1,-1,-1,8,-1,-1,-1,-1. Weapon possession branches use columns 8/9; nominal column 6 can change to 4 under state/metadata conditions; column 2 can change to 10 after a random check. It selects from defender PCH +23, validates signed ID and metadata, calls a contact/eligibility helper and requests the selected clip for the defender (a2=1,a3=3). On success the defender's opponent link is set and state 15 requested; the old attacker is linked and requests state 16 or 60 depending on its pending response ID. This is evidence of actor-role transfer, not a complete reconstruction of contact/root synchronization.

## Human matching input

The routine's arguments are defender and attacker. Under the normal human path (+82 nonzero), normalized control +40 must equal one of 11 masks: 0x10,40,44,48,20,24,28,80,84,88,800. It then extracts 0xf0 (face bits). The attacker's stored actor word +0x100 is similarly masked. A nonzero matching face mask passes the ordinary input gate; a mismatched or zero face mask fails unless the alternate path is active. Thus the same face button as the attacking wrestler is the verified ordinary matching condition, not an unconditional dedicated reversal button. The original conditions also allow the alternate branch on repetition counters (+AF >=2 or +B0 >=3) or both global flags zero; a CPU helper has a separate path. These state/flag semantics are not fully established.

When alternate flag is clear, incoming metadata byte +10 indexes defender's PCH ability byte at +0x10+index; values below 5 reject and a further modulo-100 random test must fall below 75. This is one threshold, not the total reversal probability or a complete interpretation of all wrestler stats. Other location, state, timing and contact checks precede/follow this gate. Retail additionally changes the contact helper's first threshold from 480 to 528 for class 15 outside state 50 (the second remains 480). July does not show that extra branch. No guarantee that holding particular buttons or repeating them always reverses.

## Editor changes and verification

F8 shows original roster reversal set, the four-participant override, nominal incoming class column, table matches and bank loader distinction. The new opt-in **Native reversal-table records** filter only accepts qualified native reversal banks, mounted revision PCH table IDs/default flagged responses and both overlay/executable anchors. REV2 matches are explicitly archive-only evidence. Existing move/participant filters and playback are unchanged; no forced automatic role-swapping, remapping or guessed physical contact.

Run `python tools/verify_pmc_reversals.py retail-game retail-exe retail-data july-game july-exe july-data`. It checks 76 exact bank records per revision (byte matches for subset banks), loads actual table as a memory fixture, and executes bounded original instructions: 8 loader, 8 set override, 44 table, 4096 exact input scan and 512 face comparison cases per revision (4,668 total). Both complete archive audits: 67 banks, 5,556 retail and 5,550 July decoded, zero rejected; both expose 76 reversal-filter rows. Six portable suites pass including malformed PCH, role and anchor gating. No claim of interactive emulator parity. Full skill/stat interpretation, actual chance/timing, repeated rope rebounds, submission loops, pin/submission rope breaks and attacker/victim placement remain work in progress.
