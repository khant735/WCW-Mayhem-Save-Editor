# Loading-screen controller evidence and native input fallbacks — 2026-12-29

Baseline: Build 166 / 6bc9fd09101b1f4e6f14ad3a9fe65d9ea545d951.
All twelve previously supplied **original WEBP attachments** were recovered, not regenerated from game textures. Their 512×240 images are [archived unchanged](loading-controls-2026-12-29/) with [SHA-256](loading-controls-2026-12-29/SHA256SUMS.txt), matching the attachment materialization checksums. They complement the [six controller-layout screenshots](controller-layout-2026-12-29/) and [Build 166 trace](2026-12-29-pmc-controller-layout.md). Ten cached game files were rehashed against the private archive manifest; no original binaries or game assets other than the supplied research screenshots are committed.

## All six matched screen pairs

| July prototype | USA retail | Attacker / defender | Native context |
|---|---|---|---|
| [P-load1](loading-controls-2026-12-29/P-load1.webp) | [load6](loading-controls-2026-12-29/load6.webp) | Standing with weapon / standing | early held-object selector, states 21–23 and 26 |
| [P-load2](loading-controls-2026-12-29/P-load2.webp) | [load2](loading-controls-2026-12-29/load2.webp) | Standing / standing | default context 0 |
| [P-load3](loading-controls-2026-12-29/P-load3.webp) | [load3](loading-controls-2026-12-29/load3.webp) | Standing / on back | 6 |
| [P-load4](loading-controls-2026-12-29/P-load4.webp) | [load4](loading-controls-2026-12-29/load4.webp) | Standing / face down | 5 |
| [P-load5](loading-controls-2026-12-29/P-load5.webp) | [load1](loading-controls-2026-12-29/load1.webp) | Grapple / grapple | 1 |
| [P-load6](loading-controls-2026-12-29/P-load6.webp) | [load5](loading-controls-2026-12-29/load5.webp) | Standing / lay in turnbuckle | 8 (not the elevated context 13) |

Visual comparison: the sole visible **control wording** change in all six pairs is L2: prototype “CHANGE ATTACKER” vs retail “CHANGE OPPONENT”. This does not imply identical image bytes or identical GAME.OVR files. The remaining button/action labels match across the screenshots, including the separate finisher and Irish-whip instructions.

## Documented controls (both editions)

| Attacker / defender | Square | Triangle | Up or Down + Triangle | Circle | Up or Down + Circle | X | Up or Down + X | L1 |
|---|---|---|---|---|---|---|---|---|
| Standing / standing | Initiate grappling | Special punch/kick 1 | Special punch/kick 2 | Quick punch | Power punch | Quick kick | Power kick | Block |
| Standing / on back | Pick up opponent | Face-up move 1 | Face-up move 2 | Roll over | Roll over | Face-up move 3 | Face-up move 4 | Pin |
| Standing / face down | Pick up opponent | Face-down move 1 | Face-down move 2 | Roll over | Roll over | Face-down move 3 | Face-down move 4 | Block |
| Standing with weapon / standing | Pick up/drop object | Head hit | Head hit | Swing hit | Swing hit | Stab | Stab | Block |
| Grapple / grapple | Finisher | Grapple move 1 | Move 2 (up), move 3 (down) | Grapple move 4 | Move 5 (up), move 6 (down) | Grapple move 7 | Move 8 (up), move 9 (down) | Block |
| Standing / corner | Lift to turnbuckle | Corner move 1 | Corner move 1 | Corner move 2 | Corner move 2 | Corner move 3 | Corner move 3 | Block |

All screens show R1 run, R2 taunt and Start pause. The grapple screen additionally explicitly shows R1 + directional pad = Irish whip. The six configuration screenshots corroborate the principal face-button meanings, but omit the extra distinct grapple slots and show L1/R1/R2 as N/A or Irish whip in grapple context. Do not infer unconditional action availability from either documentation source. The normal equipped finisher is Square in the appropriate context, subject to the known signed +0xDA >= 91 gate; the alternative contextual Hogan leg drop and Sting holds are different PCH assignments.

## Static verification: L2 genuinely changes target in both editions

The actor's current target pointer is sampled before the native call at retail 0x800BFA24 / July 0x800C2794. Target-cycle function entries 0x800BE410 / 0x800C12C8 check at least three actor slots, actor +0x82, +0xBE mask 0x4E, a separate eligibility predicate and +0x18C == 0. They read normalized control +0x40 bit 0x400 (L2), latch +0x0E on a new press, and clear it on release in the eligible path. Ordinary scan begins one slot after the current target's +4 index, wrapping at the actor count (0x800D8192 / 0x800DBA1E). Actor pointer table 0x800F9990 / 0x800FCF68; skip self, candidate +0xA8 != 0, actor +0xA9 != 0, and candidate equal to actor +0x180. Global mode 3 may instead follow current target +0x180, when nonzero. Both store the selected pointer to actor +0x17C and copy it to +0x184 (retail 0x800BE578/588, July 0x800C1430/440). Repeated held L2 does not cycle again in this function. No attacker identity is replaced here.

This establishes the same **target-selection mechanism**, consistent with a loading-text terminology correction. It is not proof of identical whole-game behavior: earlier predicates and surrounding scheduling may differ. No test is made with no valid candidate in the ordinary scan. The fixture injects the separate eligibility predicate rather than pretending to emulate the full game.

## Static verification: the two fallback maps

The 21×11 raw table is identical but a route byte 1 need not mean the input does nothing. Both revisions use two successive alternative-column lookups after direct routing returns 1 (retail 0x800BF648–6FC; July 0x800C2420–24C4). Both maps are identical:

| Requested effective column | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| First alternative | 4 | 1 | 1 | 2 | 4 | 4 | 5 | 7 | 7 | 8 | 10 |
| Second alternative (indexed by original column) | 4 | 1 | 1 | 1 | 4 | 4 | 4 | 7 | 7 | 7 | 10 |

Tables at 0x800D8750 / 0x800DBFDC; second table +12. If direct route != 1, retain it. Otherwise try the first, then second fallback; if still 1, continue into other input logic. Retail can suppress return when remapped column equals previous action +0xEC; July's remap branch returns immediately. This is a small native distinction, not a demonstrated gameplay difference.

- Context 0: effective down-modified Triangle/Circle/X (3/6/9) falls back to the corresponding power/special column (2/5/8).
- Contexts 5/6: modified Triangle and X similarly converge on 2/8; modified Circle converges on plain column 4 (state 70). This explains the documented duplicate roll controls.
- Context 8: modified Triangle/Circle/X collapse onto columns 1/4/7 respectively.
- Context 1: all nine face-move slots directly route to 13; Square is the separate finisher gate, not an unconditional 10th grapple move.
- Context 13: state 36 reaches state 13 conditionally when target state 51 and the contact helper succeeds (retail 0x800C7514–7568; July 0x800C9AA0–9AD4). Retail uses an extra setup call and limit 568; July uses 504. Do not yet label the exact elevated move or treat it as the context-8 screen.

The rows are **effective** masks, not a fresh assertion about physical direction for every actor orientation. Earlier code normalizes horizontal bits to 0x04/0x08 when face buttons are present; other gates may change the input before this table.

## Running and grapple start

R1's ordinary run request checks controller +0x40 mask 0x200 and +0x0D latch at retail 0x800BF258–32C / July 0x800C2058–212C. With eligible actor/flags/location, new press returns state 6 and sets the latch. No R1 in the eligible branch clears it. Repeated held R1 does not request a fresh run. This is evidence that initiating a run is an edge-like request, not proof of how long movement persists or how an attack behaves after a rope rebound. Earlier Irish-whip state 30 branch remains separate. Square context 0 routes state 7; the state-7 handlers at 0x800C69EC / 0x800C9040 check position/location, then request state 8 on both actors (retail 0x800C6ADC/AE8, July 0x800C912C/138). No automatic grappling or running clip playback added.

## Editor integration and validation

F8 adds the documented face-move names beside native requested and resolved columns; it explicitly marks direct/fallback and reports new L2 and R1 anchors. Two narrower filters, **Native controls: standing face strikes** and **Native controls: documented face routes**, select only PCH attacker assignments with an actual state-13 route in the five corresponding contexts (0/1/5/6/8), separately from the six existing broader filters. Both revisions have 329 and 1,391 records respectively in the new overlapping filters. They deliberately exclude shared direct actions (lift, pin, roll, whip, held weapons, finisher gate), elevated context 13, unknown contexts, victim records and unverified banks. All previous filter counts are unchanged. A 64-bit filter mask preserves the old 32 bits and appends two new ones. No playback or original executable changes.

Read-only tests: tools/verify_pmc_loading_controls.py runs 231 native fallback routes, 192 bounded L2 fixture cases and 72 run-latch cases **per revision**. Original Build 166 controller/eligibility tests pass, as do six portable C++ suites. Full PMC audit: retail 67 banks / 5,556 decoded, prototype 67 / 5,550 decoded; zero rejected in either. Interactive emulator, precise reversal triggers, rope-bounce attack timing, pin/submission releases, full placement and state chains remain unresolved. Windows workflow is separate.
