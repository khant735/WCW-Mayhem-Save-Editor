# Native move eligibility, input routing and shared apron selector (WIP)

Baseline: Build 158 code and documentation commit 88d3c73602bcb562317b2164b28462afad108e7b. Both original revisions and all ten original game input hashes were checked against the unchanged private research manifest. Only read-only diagnostic code was changed. Addresses refer to GAME.OVR loaded at retail 0x800B08E0 / July 0x800B4260.

## Correction: retail Square and the initialized routing matrix

The earlier report stopped at retail's derived action-index gate. A preceding direct Square test actually exists: 0x800BF344–399 reads input +0x40 mask 0x10, signed actor +0xDA >= 91, and compares +0x5C to PCH +0x1EE. It sets +0xE8 = 4 and returns 13. The later retail gate at 0x800BC73C–7C reads equipped +0x1EC. July 0x800BF6C4–710 directly checks the mask and reads the equipped ID. All 56 PCH entries in **both** revisions require context 1. The +DA field's gameplay/UI meaning is not established.

A previous address calculation incorrectly treated ADDIU's signed low halfword as unsigned. The initialized routing tables really are **retail 0x800D863C / July 0x800DBEC8**, not the zero-filled region 64 KiB higher. The 11 dword input masks followed by 21×11 routing bytes are byte-identical (275 bytes, SHA-256 9401cab4d42917be3675a024b254f95fb37ccd5b3df1948c4139b21e0361cb81). The dispatcher scans these masks at retail 0x800BF5BC–608 / July 0x800C2390–3DC. The routing byte is read using 11×context+action at retail 0x800BF648–67C / July 0x800C2420–254. Values other than 1 can be returned directly; value 1 enters additional fallback logic. This is not a binary allow/deny table.

| Action index | Normalized mask |
|---:|---:|
| 0 | 0x10 |
| 1 | 0x40 |
| 2 | 0x44 |
| 3 | 0x48 |
| 4 | 0x20 |
| 5 | 0x24 |
| 6 | 0x28 |
| 7 | 0x80 |
| 8 | 0x84 |
| 9 | 0x88 |
| 10 | 0x800 |

These are effective masks *after* dispatcher filtering and substitutions. In particular index 4 is normally mask 0x20 but the retail special Square finisher path explicitly writes index 4. Therefore a slot index is not always a physical input. Direction-dependent move selection is real, but camera-relative direction handling and directional taunt behavior remain unresolved.

## Original PCH slot table

The ordinary fallback reads a native ID from PCH +0x28 + 22×actor context + 2×action (retail 0x800BC814–838 / July 0x800BF7B4–7D8). The subsequent metadata lookup and retry logic are separate. The 14 rows contain ten move slots and a final contextual taunt at +0x3C + 22×context. All 3,640 assigned moves per revision have a valid local wrestler-bank row, not merely a match in a different bank.

| Context | Assigned per revision | PCH action class (retail) |
|---:|---:|---|
| 0 | 336 | 2 (224), 3 (112) |
| 1 | 504 | 1 |
| 2 | 504 | 6 |
| 3 | 336 | 5 |
| 4 | 504 | 8 |
| 5 | 224 | 9 |
| 6 | 224 | 10 |
| 7 | 168 | 12 |
| 8 | 168 | 16 |
| 9 | 168 | 12 |
| 10 | 168 | 12 |
| 11 | 168 | 7 |
| 12 | 0 | none |
| 13 | 168 | 11 |

July differs at SA context 5 action 7: ID 364 class 10, retail 342 class 9 (SENTONA). Comparing all 7,840 cells after the known six-ID insertion at 68 reveals 28 differing assignments (including that SA cell), not just globally shifted IDs. Do not replace July assignments with retail ones.

Hogan LEGDROP 328/334 is context 5 action 2; Sting's LEGLOKI 329/335 is context 5 action 2 and LEGLOKS 362/368 context 6 action 2. Kidman's TBKSHOT 315/321 is rows 7 and 9, columns 1/4/7. These are exact native table locations, not proof of their advertised finishing triggers, chains or complete animation meanings.

## Special shared apron interaction selection

The fallback first calls a dedicated helper at retail 0x800BC310 / July 0x800BF300, before the ordinary PCH lookup. Context 12 (empty in every PCH) can return shared low IDs 5, 15 or 20; context 17 (outside the 14-row PCH table) can return 1 or 24. In state +68=3 the context-17 branch directly returns 3. All six IDs resolve to shared apron-labeled records (1/3/5 APRNCHK, 15 APRHLDA, 20 APRKNA, 24 APRNSPL). This demonstrates ring-apron selection distinct from ordinary wrestler moves without requiring a new wrestler-specific record.

Context 12 checks opponent +BE bit 0x80 (reject if set). With the facing predicate true (retail 0x800B9534 / July 0x800BC83C, argument 1024; retail also passes selector 1) and both coordinate component deltas <=256, masks 0x50 / 0xA0 return 5 / 15 respectively. Otherwise the component limit 272 and mask 0xE0 can return 20. Context 17 uses mask 0xA0 to distinguish 24 from 1 when actor state differs from 3. Retail additionally rejects linked actor state +68=4 and has a global-mode/actor flag branch in context 17. These are branch-specific conditions, not a universal ring restriction.

## Verified class-specific differences

The eligibility helper at retail 0x800BC540 / July 0x800BF4F8 tests metadata action classes 5 and 12. For either class, when victim +68 is 2 or 3, attacker +68 must match. Both compare absolute signed component differences at actor +0x0C and +0x0E using inclusive limits; helper retail 0x800B881C / July 0x800BBB40.

| Class | July | Retail | Further conditions |
|---|---:|---:|---|
| 5 | 480 | 320 | Victim +AE must be zero; victim +60 must not be 50 |
| 12 | 640 | 640 | Retail additionally calls 0x800BA614; its full condition remains unverified |

The component limits are original actor-coordinate values, not editor model units, physical distance, or necessarily a Euclidean radius. +68 is tied to several spatial and interaction transitions (including rope-exit and throw-through-rope clips), but the complete mapping of state values to floor/apron/ring/backstage world geometry is not established. No automated contact adjustment, move suppression, chain, or ring/backstage restriction has been added to playback.

## Editor and tests

F8 now displays the exact assigned context/action slot and raw PCH offset for the selected animation, original normalized mask and routing byte from the mounted GAME.OVR (with checked anchors), the required equipped-finisher context, and the partial native eligibility rules for classes 5/12. Shared apron IDs are annotated separately. The mounted overlay is read only; unmatched anchors disable overlay-specific diagnostics. No timing, position, animation IDs or game data altered.

The tools/verify_pmc_move_eligibility.py bounded instruction checks passed both original overlays: 140 slot reads, 72 finisher gates, 12 mask scans, 231 route reads, 2,400 apron cases each; 960 July and 1,280 retail class eligibility cases. Geometry helpers execute from the overlays; the separate facing predicate and retail class-12 predicate are explicitly fixture responses. The apron mask cases deliberately include hypothetical masks; the actual original mask and routing table is independently checked. No full game emulator simulation or visual verification was performed.

All six C++ suites pass, including the new diagnostic and parser checks. The read-only audit with --game and original executable profile checked both GAME.OVR tables and all 67 PMC banks per revision (5,550 July / 5,556 retail, zero rejected). All ten original input SHA-256 values match the archived manifest. No original game files are part of this commit.
