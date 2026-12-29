# Build 171 — native abilities, CAW budget and conditional escape/interrupt clips

Static and bounded-instruction follow-up to Build 170 (c6126e388370dfeacfcf8b8b7d776fa8d6bec11a). All eleven cached private archive files (eight GAME/EXE/DATA/MOTEX, two FLUFF and shared FE_MAIN) match the previously committed/archive SHA-256 manifest. They were read only. No original game bytes are included in this change.

## Nine ability bytes and CAW budget

Both revisions use the same storage order. The CAW front-end displays Aerial before Mat Ability; storage order is **Mat Ability before Aerial**.

| Index | Name | PCH offset | Packed CAW byte/nibble |
|---|---|---|---|
| 0 | Strength | 0x10 | 0x3F low |
| 1 | Impact | 0x11 | 0x3F high |
| 2 | Speed | 0x12 | 0x40 low |
| 3 | Quickness | 0x13 | 0x40 high |
| 4 | Mat Ability | 0x14 | 0x41 low |
| 5 | Aerial | 0x15 | 0x41 high |
| 6 | Submission | 0x16 | 0x42 low |
| 7 | Brawling | 0x17 | 0x42 high |
| 8 | Dirtiness | 0x18 | 0x43 low |

FLUFF descriptors at retail 800e7608 / July 800e5e8c, stride 48, +14 menu binding indices 46 through 54 and +16 text pointer. Physical row order 46,47,48,49,51,50,52,53,54. Main executable maps packed nibbles into PCH at retail 80022eb4–80022f54 / July 80024134–800241d4. New CAW initializer writes byte 55 at +0x37 (retail 800234f0–800234f8 / July 80024754–8002475c). The saved budget is loaded to global 8009a640 / 8009de24 (retail 80023f9c / July 80027a04). Remaining-points helper at retail 80024100–8002415c / July 80027b68–80027bc4 subtracts the sum of nine words at editor globals 800fbfb8 / 800f9d20 +0xb8..0xd8 from that budget. It does not clamp the arithmetic result. The nibble encoding represents 0–15; actual UI increment bounds are not inferred from encoding.

All 56 original wrestler rows retain the same nine values across revisions; totals span 46–68. Do not impose the 55-point new CAW budget on built-in wrestlers. The identical legacy tom.pch (54 rows, 367 metadata entries, SHA-256 507af0d9858371bc7204c497a07742c4cdd0af90f236275b533300b0d816264b) has totals 54–68. It is not the active gameplay ID namespace.

## Native ability dependency

GAME helper retail 800bbba8–800bbc5c / July 800bec68–800bed1c reads the signed metadata selector bytes +10 and +11 and raw halfword +12. Negative first defaults to Mat Ability (4), negative second to Strength (0). Missing metadata uses those defaults and multiplier 1. A nonnegative signed-halfword caller argument overrides the multiplier. The first calculation is (PCH[0x10 + selector A] + PCH[0x10 + selector B]) times signed 16-bit multiplier, stored as a halfword actor +0xE6. Later modifiers and damage application follow; this is **not final damage** or evidence that every record invokes this helper. The Build 170 linked hold gate tests the same selectors for value 6 (Submission). Across active PCH 570 / 564 metadata rows, 336 in each revision have at least one explicit selector; 234 / 228 use both negative defaults. Selectors 0,1,3,4,5,6,7,8 occur; Speed (2) has no explicit selector here. This does not establish its other engine uses, nor exhaust the independent ability-dependent reversal, AI, movement and escape paths.

F8 shows nine named original ratings and their sum with verified executable and FLUFF anchors; for a selected attacker record in its associated bank it reports this conditional initial calculation with metadata multiplier only. Unknown/unsupported selectors and unverified profiles are not evaluated.

## Interruption and escape clip routing

* Conditional contact path retail 800bd304–800bd354 / July 800c01e8–800c025c: if target +0xAA != 0 or target state == 19, set current attacker +0x99 to 1, target +0xCC to -1 and clear +0xF2 in target and its linked partner. July additionally clears bit 0x2000 in partner +0xBE. Earlier contact gates still apply; not a prediction of all attacks.
* Interrupted target state 68: retail 800bd248–800bd284 / July 800c0134–800c018c requests state 63, then shared PINSPLT ID 63 if target +0xB2 == 2, otherwise ID 64. Retail additionally halves previous pin victim signed +0xC0 (800bd29c–800bd2c8); July clears previous victim +0xBE bit 0x2000 before state request. Clip helper arguments differ (a3=5 retail, 0 July); their meaning here is unverified.
* State 41 path retail 800c7e94–800c7eec / July 800ca2d0–800ca328: if +0x18c link missing or linked state is not 68, requests state 59. Otherwise linked +0xA3 nonzero requests shared KIKMAJO ID 58. This is conditional, not a universal kickout clip.
* The eligibility helper retail 800b68f4–800b69c4 / July 800b9cd0–800b9da0 checks both +0xA9 bytes, mode==3 requires +0x7B, settings +0x19 must not equal 4, state 20 requires settings +0x1f nonzero. Settings +0x1e values 1 or 4 bypass the requirement that both actors' +0x68 equal 1. The full pin rope-break geometry and menu write path are not yet traced; do not label this helper a complete rope-break rule.

All three clip IDs resolve in each shared base_pw bank under the same labels and class 0. New opt-in filter **Native pin escape / interruption clips** requires verified overlay/controller and revision namespace. No automatic hold loop, release, damage simulation or third-party animation scheduling is introduced.

## Verification

* All six portable C++ suites passed, including new ability range/selector/fallback and gated-filter/diagnostic fixtures.
* Full PMC audits: 67 banks each, 5,556 retail and 5,550 July clips decoded, zero rejected; all new overlay, executable and FLUFF anchors matched; three additional verified clip records per revision.
* `python tools/verify_pmc_abilities.py retail-GAME.OVR retail-SLUS_009.63 july-GAME.OVR july-PSX.EXE`: 1,955 bounded cases per revision including initialization, 144 CAW nibble vectors, 432 budget calculations, 1,089 metadata selector/multiplier cases, three missing-metadata overrides, 12 interruption conditions, 256 pin split cases and 18 state-41 gates. Fixtures execute original selected integer instructions; no live emulator or full-game runtime assertion.
* Original hashes unchanged; previous 30 Hz clip sampling, fingerprints and playback are unchanged.

Outstanding: exact native hold loop frame boundaries and visual phase synchronization, voluntary-release button and eligibility, complete third-party hit and pin rope-break paths, full nine-stat independent gameplay dependencies (especially Speed), and live runtime parity. No speculative corrections.
