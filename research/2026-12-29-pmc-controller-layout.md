# Controller layout evidence and native contextual routing — 2026-12-29

Baseline: Build 165 / a1e480e5f328622c5211b200382de628343ca10d.
The six user-supplied WEBP originals are stored unchanged in [controller-layout-2026-12-29](controller-layout-2026-12-29/), with their [SHA-256 manifest](controller-layout-2026-12-29/SHA256SUMS.txt). These are primary **documented control** evidence, not runtime traces of individual moves. The private research archive was located and both five-file revision folders were confirmed private; all ten cached original files match the existing SHA-256 manifest. The original binaries are not included in this commit.

## Documented controller layout

| Screenshot (2026-12-29) | Attacker / opponent | Square | Triangle | Circle | X | L1 | L2 | R1 | R2 |
|---|---|---|---|---|---|---|---|---|---|
| [042916](controller-layout-2026-12-29/Screenshot%202026-12-29%20042916.webp) | Standing / standing | Grapple | Special punch/kick | Punches | Kicks | Block | Fight other opponent | Run | Taunt |
| [042908](controller-layout-2026-12-29/Screenshot%202026-12-29%20042908.webp) | Standing / lying on back | Pick up opponent | Ground attack | Roll opponent over | Ground attack | Block or pin | Fight other opponent | Run | Taunt |
| [042849](controller-layout-2026-12-29/Screenshot%202026-12-29%20042849.webp) | Standing / lying face down | Pick up opponent | Ground attack | Roll opponent over | Ground attack | Block | Fight other opponent | Run | Taunt |
| [042857](controller-layout-2026-12-29/Screenshot%202026-12-29%20042857.webp) | Standing with weapon / anywhere | Drop object | Swing overhead | Side swing | Stab | Block | Fight other opponent | Run | Taunt |
| [042840](controller-layout-2026-12-29/Screenshot%202026-12-29%20042840.webp) | Standing / against turnbuckle | Lift opponent | Corner attack | Corner attack | Corner attack | Block | Fight other opponent | Run | Taunt |
| [042831](controller-layout-2026-12-29/Screenshot%202026-12-29%20042831.webp) | Grappling / grappling | Grapple move | Grapple move | Grapple move | Grapple move | N/A | N/A | Irish whip | N/A |

The controller screens are a documentation layer, not a complete account of move selection. No claim is made that six screenshots exhaust 21 native contexts, or that every move executes in an advertised context regardless of flags, proximity, direction, selected objects or match rules.

## Default pad mapping and matrix

The physical default mapping is identical across the two executables. Starting at retail 0x80014E04 and July 0x800163B4, the normalized masks are R1 0x200, R2 0x800, L1 0x100, L2 0x400, Start 0x2000, Select 0x1000, D-pad up 0x04, down 0x08, left 0x01, right 0x02, Triangle 0x40, X 0x80, Square 0x10, Circle 0x20. The 16-entry raw pad mapping starts at 0x8008E338 / 0x80092738 (retail / July). Custom mappings may differ.

The original 275-byte matrix block is identical, SHA-256 9401cab4d42917be3675a024b254f95fb37ccd5b3df1948c4139b21e0361cb81 (retail 0x800D863C / July 0x800DBEC8). The 11 columns contain **effective masks**, not literal physical-button combinations: 0x10, 0x40, 0x44, 0x48, 0x20, 0x24, 0x28, 0x80, 0x84, 0x88, 0x800. The dispatchers normalize selected horizontal bits into 0x04/0x08 when face buttons are present (retail 0x800BF3EC–41C; corresponding July path). The exact physical direction after gameplay orientation logic remains unverified. R1, L1 and L2 are not ordinary PCH move columns. The raw routing values are action-state bytes, not PMC IDs or boolean enable flags; 1 is a fallback.

| Context | Square | Triangle | T+04 | T+08 | Circle | C+04 | C+08 | X | X+04 | X+08 | R2 |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 7 | 13 | 13 | 1 | 13 | 13 | 1 | 13 | 13 | 1 | 66 |
| 1 | 1 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 1 |
| 2 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 66 |
| 3 | 1 | 13 | 13 | 1 | 13 | 13 | 1 | 13 | 13 | 1 | 1 |
| 4 | 7 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 1 |
| 5 | 37 | 13 | 13 | 1 | 70 | 1 | 1 | 13 | 13 | 1 | 66 |
| 6 | 37 | 13 | 13 | 1 | 70 | 1 | 1 | 13 | 13 | 1 | 66 |
| 7 | 48 | 34 | 1 | 1 | 34 | 1 | 1 | 34 | 1 | 1 | 1 |
| 8 | 38 | 13 | 1 | 1 | 13 | 1 | 1 | 13 | 1 | 1 | 66 |
| 9 | 48 | 34 | 1 | 1 | 34 | 1 | 1 | 34 | 1 | 1 | 1 |
| 10 | 48 | 34 | 1 | 1 | 34 | 1 | 1 | 34 | 1 | 1 | 1 |
| 11 | 1 | 13 | 1 | 1 | 13 | 1 | 1 | 13 | 1 | 1 | 66 |
| 12 | 7 | 13 | 1 | 1 | 13 | 1 | 1 | 13 | 1 | 1 | 1 |
| 13 | 1 | 36 | 1 | 1 | 36 | 1 | 1 | 36 | 1 | 1 | 66 |
| 14 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 66 |
| 15 | 77 | 77 | 77 | 77 | 77 | 77 | 77 | 77 | 77 | 77 | 66 |
| 16 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 66 |
| 17 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 13 | 66 |
| 18 | 80 | 80 | 80 | 80 | 80 | 80 | 80 | 80 | 80 | 80 | 66 |
| 19 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |
| 20 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |

These bytes are compared against the 94-entry native gameplay state dispatch table at retail 0x800B0B38 / July 0x800B447C (indexed by actor +0x60; distinct from the context in +0x5C). The input routing may be bypassed, a fallback action may be substituted, and state 13 eventually selects a PCH move; do not equate action-state 13 with native animation ID 13. The [earlier matrix trace](2026-12-29-pmc-move-eligibility.md) verifies all 3,640 assigned PCH moves per revision in their own banks.

## Weapon controls: statically verified, conditional selection

The early held-object path reads actor +0x178 and input +0x40; the state-setting call precedes ordinary PCH selection. Retail 0x800BB7F8–8AC, July 0x800BE8B8–96C. Tests are prioritized Triangle, Circle, X, then Square. Weapon states 21/22/23 share a handler (retail 0x800C981C / July 0x800CB9B8); drop uses state 26 (0x800C9B2C / 0x800CBCE0). The selector at 0x800D49BC / 0x800D67E4 reads the linked victim's +0xAE, weapon type byte at object +4, and a type-table byte (0x800D89C0 / 0x800DC248). It returns the following exact IDs, which resolve to unique records in wpn_pw.pmc, class 15.

| Default documented control | State | Retail bat / chair | July bat / chair | Label |
|---|---:|---|---|---|
| Square drop | 26 | 150 / 158 | 144 / 152 | BATDROP / CHRDROP |
| Triangle overhead | 21 | 155 / 163 | 149 / 157 | BATHEDA / CHRHEDA |
| Circle side swing | 22 | 149 / 157 | 143 / 151 | BATSWNG / CHRSWNG |
| X stab | 23 | 156 / 164 | 150 / 158 | BATSTAB / CHRSTAB |

Weapon type-table value 1 chooses the chair-labelled set, other values the bat-labelled set. The type table is not a complete item identity list. Special cases: nonzero opponent +0xAE selects overhead; item type 12 with zero opponent +0xAE selects stab irrespective of the requested state. The drop helper selects ordinary drop clips (retail 0x800D4AEC / July 0x800D6914), but the state handler can branch to state 27 instead, e.g. around the ring edge. No assertion that buttons always override conditions. Observe the six-ID namespace insertion: never substitute a July clip using the retail number.

## Grounded controls: statically verified contextual paths

At retail 0x800BF0A0–0CC / July 0x800C1ED0–1EFC, the context classifier checks linked opponent state 58/59 and +0x58: exactly 1 returns context 5, other values context 6. The corresponding handler (retail 0x800C7D84 / July 0x800CA180) requests shared SPLAT_F (ID39) and sets +58=1 for state 58, SPLAT_B (ID38) and clears +58 for state 59. This grounds context 5 **face down** and context 6 **face up**, rather than guessing from the move labels.

* Square: contexts 5/6 route to state 37; attacker LIFTB (108 retail / 102 July) and victim LIFTB_D (107/101) for victim state 58; LIFTA (110/104) and LIFTA_D (109/103) for state 59. Retail state handler 0x800C915C–92D8; July 0x800CB45C–B5AC. Additional range/approach predicates and failure routes apply.
* Circle: both contexts route to state 70, which starts ROLLA (84/78) and linked RLOVRA (85/79, victim state 59) or RLOVRB (86/80, victim state 58). Retail 0x800C9000–912C / July 0x800CB32C–B458. Actor/victim timing is not assumed equal.
* Triangle / X: contexts 5/6, effective action columns 1/2 and 7/8, route 13, selecting wrestler-specific PCH IDs. Unsupported modifier columns have fallback values. Hogan's 334/328 LEGDROP is context 5 action 2; Sting's 335/329 LEGLOKI is the same context/action, whereas LEGLOKS 368/362 is context 6 action 2. The underlying orientation tests establish the contexts, but a specific real-world move name or which precise head/leg position causes a transition is not proven by the table.
* L1: 0x100 is processed outside the ordinary matrix. Retail 0x800BF7A8–864 / July 0x800C255C–2600 test victim state 59, flags and proximity before returning 68. State handler 68 (retail 0x800C8E40 / July 0x800CB144) selects PINLAT 66 or PINHNCH 65, unchanged IDs. A distinct fallback block route and user-reported automatic approach are not modeled as verified unconditional behavior. Pin-anywhere, rope breaks and stopping the count still need end-to-end runtime verification.

## Corner controls and grapple / Irish whip

The classifier returns context 8 for opponent state 50, and 13 for state 51, in the matching location/attacker flag branch (retail 0x800BF0D0–110 / July 0x800C1F00–1F40). State 50 uses CNRSTNC 34 (retail 0x800C8B3C / July 0x800CAE54), and state 51 starts TBSITID 104/98 (retail 0x800C96D0 / July 0x800CB894). This links the context rows to corner stance and elevated seated stance rather than treating all aerial/class-12 attacks as the same corner state. Context 8 Square routes to state 38, which starts LAYTOSI attacker 60, linked victim 59 (identical IDs; retail 0x800C9594–95BC / July 0x800CB7A0–B7C8). Triangle, Circle and X route to 13 in context 8; row 8 PCH assignments are class 16. Context 13 uses a different state 36 for those face buttons; its actual selector still needs investigation. Filters identify native table assignments, not unconditional reachability.

Context 1 contains the equipped-finisher gate and nine ordinary grapple slots (all 56 wrestlers). Standing Square routes to 7 in row 0; complete initial grapple selection and front/back branches are still WIP. Do not assume every context-1 action is a finisher. The default Square special gate was independently verified in both editions (previous report). For Irish whip, the R1 mask 0x200, actor state 9, matching location and a negative facing predicate can return state 30 (retail 0x800BF700–758 / July 0x800C24C8–2510). The state dispatch leads to 0x800C7048 / 0x800C9654; attacker clip ID57 IRIWHIP in both, with default native PCH response ID55 IRIWHIP (explicit retail request at 0x800C70F8; July uses the attacker start at 0x800C96E0, no explicit victim ID55 start in this specific handler). The unequal durations are preserved; a full timing trace is not established. The previous finding that Select+R2 can request opponent taunts is separate from these screens.

## Implementation and validation

F8 now reports verified default masks, effective mask/slot labels, resolved context descriptions and shared clip pathways. Six new overlapping **Native controls** move-type filters join original PCH assignments or exact shared-bank ID/label/class combinations. They require both matching GAME.OVR state/selector anchors and default executable map anchors, correct revision namespace, and exclude legacy/alternate/external banks. Existing candidate-based filters are unchanged. No guessed animation replacement, automatic synchronization, movement, or gameplay trigger is introduced.

| Filter | Retail matched records | July matched records |
|---|---:|---:|
| Prone grounded | 228 | 228 |
| Supine grounded | 229 | 230 |
| Corner (contexts 8/13 plus shared lift) | 200 | 200 |
| Context 1 / grapple | 558 | 558 |
| Weapon | 8 | 8 |
| Irish whip | 2 | 2 |

Counts include overlapping tags and specific shared attacker/response records; they are not move counts or exhaustive gameplay coverage. The remaining 21-context semantics, source of some direction remaps, reversal input and contact/automatic approach remain unresolved.

- tools/verify_pmc_controller.py executes original branch boundaries, 16 weapon face masks, 117 weapon attack and drop selector fixtures and four orientation fixture cases per revision; checks 14 default masks, state jump-table targets and explicit animation-start instructions. No full PS1 game emulator is simulated.
- All six portable C++ suites pass. Both original DATA.BIG archives decoded 67 banks each: retail 5,556 records, July 5,550 records, zero rejected. Both original executable/overlay anchor pairs passed. All ten cached input SHA-256 values still match the private manifest. The screenshot archive was independently hashed. Windows workflow and interactive visual validation are separate checks.
