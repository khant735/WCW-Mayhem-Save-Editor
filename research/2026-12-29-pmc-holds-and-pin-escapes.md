# Linked holds, submission escapes, pin counters and rope geometry — static trace

Build 169 follow-up. Read-only audit of the archived originals; no game bytes exported or altered. The eight original GAME/EXE/DATA/MOTEX files and both FLUFF overlays match the private archive SHA-256 manifest. Retail GAME base 0x800b08e0; July 0x800b4260. The main executable pad normalization anchors from the controller research are prerequisites for the UI's physical-button names.

## Linked hold entry

The contact helper tests **PCH metadata bytes +10 and +11**. Build 171 additionally verified these signed ability selectors in the initial +0xE6 calculation; see [ability and interruption follow-up](2026-12-29-pmc-abilities-and-interrupts.md). Either equal to 6 requests attacker state 19 and linked victim state 20 after preceding contact/reversal/animation gates:

| Path | USA retail | July |
|---|---|---|
| Read +10 / +11 | 800bd630 / 800bd640 | 800c0538 / 800c0548 |
| Request state 19 / 20 | 800bd658 / 800bd680 | 800c0560 / 800c0588 |
| Attacker handler | 800c9d14 -> 800bcfcc | 800cbea8 |
| Victim handler | 800c9d24 | 800cbeb8 |
| Victim face escape call | 800ca068 | 800cc1e0 |

The victim's +0x18c and +0x17c are set to the attacker, +0xC8 is initialized; the damage helper receives half signed +0xE6 on this branch instead of the full value. Retail 800bba48 subtracts its argument from signed +0xD8 and clamps negative result to zero; July equivalent 800beb08. In state 20 the paired hold persists only while +0x18c exists, linked attacker is state 19, victim +0x8b is clear, +0x188 exists and either +0xA2 is clear or +0xF2 is nonzero. On failure the handler clears its +0x97/+0xF2 and the linked actor's corresponding fields. This is link-validity evidence, not a proven button for voluntary release or a complete third-party strike trace. At contact the attacker routine also has a special pin-interruption branch (retail 800bd248–800bd284: opponent state 68 -> state 63 and ID 63/64); do not generalize it to every third-party hit.

The attacker helper (retail 800bd090–800bd118) copies its hold count to the linked actor; when one count is >=13 and the linked +0xD8 is below 500 it derives the count from (500 - health)/80; otherwise it sets 1. July 800bff90–800c0004 instead requires the reciprocal +0x188 link and the attacker count >=21 before the same arithmetic; it copies to +0x17c. This is one conditional refresh, not a universal initial duration. State 20 invokes damage with argument 4 at multiples of 15 of +0xC8 (retail additionally checks +0x97). Actual loop-frame boundary, damage/ability formulas upstream, visual hold phase and start/release animation are still unresolved.

## Escape input and hold count

Both versions execute the same mask/latch arithmetic (retail 800bd894–800bd990, July 800c079c–800c0898). Human control pointer is actor +0x194 retail / +0x190 July; normalized mask is control +0x40. Each invocation first decrements signed nonzero +0xC0 by one. If any of Square 0x10, Circle 0x20, Triangle 0x40 or X 0x80 are down and +0x100 is zero, it stores the input mask, subtracts two from both linked +0xC0 counters, clamps negative results to zero and returns 1. Otherwise it returns 0; all face bits must be released to clear the latch, including when switching between different face buttons. Direction or shoulder alone does not generate a fresh face event. CPU path increments +0xE2 and synthesizes 0xf0 when that signed count exceeds 6*(4 - difficulty byte). Difficulty byte retail 800f997a / July 800fcf52. The routine is invoked by different state handlers; invocation count is not necessarily 30 Hz.

State 20 uses the returned event to increment byte +0x78. Every ten accepted events resets that counter; if +0xF2 is nonzero, decrement it, copy it to the linked attacker and on zero set negative +0xD8 to 10 (800ca070–800ca0dc / 800cc1e8–800cc254). Thus repeatedly holding one button cannot generate ten events. This does not establish that ten presses alone always escape, since the decrementing counter can have multiple units and other state gates apply.

## Pin

State 68 (800c8e40 / 800cb144) selects shared PINHNCH 65 or PINLAT 66 and requests victim state 69. State 69 validates +0x18c, attacker's +0x17c and state 68 (800c8fa8 / 800cb2d4); invalid link requests state 59. Shared pin helper 800c5104 / 800c7904 is called with parameter 1 from the pin handler; the contact helper can also call it with zero. On its initial exhausted-health branch, increments victim +0xAD, sets +0xC0 to 120 + 30*AD, then minimum 50. Active helper calls the same escape function (800c52bc / 800c7ae4); victim +0xC0 <=0 requests state 41 on branch 1, or clears linked flags on branch 0. On count boundaries, signed +0xCA divided by 45 gives the count; third-count win requires referee helper success, victim +0xD8 <=0 and attacker +0xDA >=65 retail / >=70 July, then further match-rule flags. These are native thresholds, not real seconds or a verified player stat name. No claim that L1 toggles an active pin or can voluntarily abandon one.

## Rope-related branch

FLUFF menu strings SUBMISSIONS and ROPE BREAKS are separate entries (retail string/pointer offsets 0x10f8 / 0x1104, July 0x1104 / 0x1110). The distinct menu descriptors also point into the match-settings block, including the GAME rope predicate's global byte (retail FLUFF 800e95a8 points to 8009c480; July 800e7324 points to 8009fe90). Menu-event write path not yet independently executed.

State 20 invokes rope helper 800c5634 / 800c7e5c. Both gate on respective global nonzero byte, actor +0x68 ==1 and signed +0xF2 nonzero; retail additionally requires +0xA2. On even +0xC8 the helper moves the two linked actors by identical coordinate offsets of +/-2, derived from human target coordinates or CPU contact vector. The geometry predicate reads native contact points and tests inclusive boundaries +/- (760 - margin); called with 144 retail (800c5780) and 8 July (800c7f98). Success in July sets +0xBC bit 0, clears +0xF2 on both and raises +0xD8 to at least 25; retail sets +0xBC=1, clears +0x97 and +0xF2, sets +0xC0=5 and clears flags on +0x188 if present, also raises health to at least 25. Native coordinate units are not viewer units. A full pin rope-break path has not yet been established.

## PCH / banks

Current namespaces: wrestler.pch has 56 roster rows and 570 retail / 564 July metadata records. tom.pch is identical between both (43,078 bytes, 54 roster rows, 367 metadata records, SHA-256 507af0d9858371bc7204c497a07742c4cdd0af90f236275b533300b0d816264b); its IDs/classes do not map directly to active wrestler.pch. Do not use it as a fallback active ID table.

| Wrestler/context | Retail attacker/victim | July attacker/victim | PMC row pair |
|---|---|---|---|
| Goldberg supine context 6 column 2, +0xb0 | 376/377 TOEHOLD | 370/371 TOEHOLD | GO 66/67 |
| Sting and Wolfpac Sting prone context 5 column 2, +0x9a | 335/336 LEGLOKI | 329/330 LEGLOKI | ST/WS 60/61 |
| Sting and Wolfpac Sting supine context 6 column 2, +0xb0 | 368/369 LEGLOKS | 362/363 LEGLOKS | ST/WS 70/71 |

The hold-entry filter uses the actual +10/+11 gate, role, qualified bank, roster and revision anchors—not the displayed finisher or a guessed submission class. It includes non-obvious labels such as CAMCLTH, ANKLLOK, TOEHOLD, TORRCK and prototype CHNLCKB/DBARMB; the gate does not prove exact visual move identity. No automatic animation looping is introduced. F8 reports selected metadata and gate, escape controls, count and rope margins; native pin filter contains shared attacker variants.

## Validation and remaining work

Read-only bounded instruction fixtures in `tools/verify_pmc_holds.py retail-game july-game`: per revision 15,360 human input/latch/counter cases, 80 hold counter cases, 63 geometry cases (15,503 total). Both original archive audits: 67 banks each, 5,556 retail / 5,550 July records, zero rejected; native hold-entry filter 150 retail / 180 July, pin variants two each. Six portable regression suites pass. No interactive emulator parity asserted. Upstream ability allocation and exact stat names, voluntary release inputs, all pin/hold interruption paths and native animation loop boundaries remain unresolved. No original game assets or existing clip playback altered.
