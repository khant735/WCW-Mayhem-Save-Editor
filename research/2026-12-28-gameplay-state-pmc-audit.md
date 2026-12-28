# 2026-12-28 — Complete PMC-bank and gameplay-state cross-reference

Read-only audit of the two owner-supplied DATA.BIG archives and their corresponding main executables, joined to the verified 94-entry [GAME.OVR state catalogue](2026-12-28-gameplay-state-catalogue.md). The original game files remain unchanged. This is a directory/record-header/footer and PCH metadata audit, not a new full pose-decode or emulator test.

**Follow-up:** [Legacy PMC identity and dynamic state analysis](2026-12-28-legacy-pmc-dynamic-states.md) identifies the old SR code as Stevie Ray and adds seven motion-associated state slots (41/94 total). The 34-state figure below describes the original literal-request-only milestone.

## Input provenance

| Revision | DATA.BIG length | SHA-256 |
|---|---:|---|
| Prototype | 8,215,848 | 96178b512f7b06249a76aa79552d5c69ded7b297cff5c3545afeddb533a86c6a |
| USA retail | 8,215,000 | 9bc84905477c232adce31721d3e8e173b54048aae73b32861976d847bc693816 |

The main executables match the previously verified SHA-256 identities in the [L2 research](2026-12-28-prototype-retail-l2-targeting.md). All six inputs (both archives, executables and overlays) were rehashed unchanged after the audit.

## Coverage and namespaces

| Scope | Banks per build | Prototype rows | Retail rows |
|---|---:|---:|---:|
| Active wrestler selectors | 56 | 4945 | 4945 |
| Shared base, weapons, reversal 1–3 | 5 | 220 | 226 |
| Legacy BA, LM, SR | 3 | 283 | 283 |
| Alternate anim01 / animfe | 2 | 100 | 100 |
| Front-end fluff | 1 | 2 | 2 |
| Total | 67 | 5550 | 5556 |

The 56 PCH roster codes match every executable selector pointer, in order, in both builds. Every active record has a valid numbered footer in the native metadata range. Active banks provide 516 distinct IDs in prototype and 518 in retail; the PCH metadata tables have 564 and 570 slots respectively. A metadata slot with no active bank occurrence is not a missing or lost animation by definition: the native loader's fallback and alias paths must be considered. The alternate, front-end and legacy namespaces are deliberately excluded from gameplay ID matching. Bank directory ordinal, footer motion ID, gameplay state ID, and PCH response role are separate quantities.

All 168 roster-slot values per revision (two taunts and one finisher for each of 56 codes) were checked. All 130 nonnegative values resolve in the wrestler's own bank (56 finishers and 74 taunts); 38 are negative sentinel values. All 168 values agree after translating IDs >=68 by +6. The wrestler count and assignments do not imply that every model or costume is a separate moveset.

## Revision crosswalk

Retail inserts six base-bank slots 68–73 (FRSTHIT x3, FRHDHIT, BKHITV, BKHDHIT). Match native IDs 0–67 directly, prototype IDs >=68 to retail ID+6, but only within the active namespace. This maps the metadata indices, not necessarily all record content or aliases.

Per-bank multiset matching uses label, translated footer ID and SHA-256 of the exact record bytes excluding only the two-byte ID in active banks. For inactive banks it uses the unmodified record bytes and ID. Duplicate rows are counted independently.

- 5,290 exact matches under this comparison; 260 prototype and 266 retail unmatched rows.
- Of those matches, 4,695 are active wrestler rows and 210 active shared/weapon/reversal rows. Unmatched active wrestler rows: 250 per revision; unmatched shared rows: 10/16. An unmatched row can be a changed label, ID, layout or payload, not necessarily changed joint motion.
- Six whole banks are byte-identical: anim01, animfe, ba_pw, lm_pw, sr_pw, fluff. The other 61 differ in at least one byte.
- 559/564 paired PCH slots agree in the inspected fields (action class, raw response role and five signed response IDs after crosswalk). Five differ: prototype 381, 382, 385, 386, 390 → retail 387, 388, 391, 392, 396. These are FLBDYPR, CLTHFL, KNFL, SHDBLKF, DRPKIKB. The differing response fields warrant a separate gameplay trace; this is not a comparison of every PCH byte.
- Four mapped slots have prototype active-bank records but no retail active-bank occurrences: 29→29 (GPLBRKA), 346→352 (DBARMB_), 347→353 (DBARMB), 375→381 (FARARMS). Do not infer that the animations were removed from all possible runtime paths.

## State-to-motion join: correction to selected label families

For both revisions the bounded local handler walk produced 48 literal request candidates across the same 34 state IDs. Every literal candidate resolved to exactly one active PMC directory row in its respective revision, with no unresolved literal IDs. The associated native PCH class, response fields, receiver provenance and 1-based bank directory row are retained in the join. Dynamic motion requests remain unresolved. The remaining 60 states cannot be named by this literal-request join. All 94 dispatch entries are nevertheless inventoried.

**The raw PMC labels supersede the earlier selected move-family label candidates, including 0x49.** That prior catalogue is not authoritative for native footer IDs. Examples:

| State | Retail requested motion(s), decimal | Raw bank labels |
|---|---|---|
| 0x09 | 79; 76 | MVGRPL; MVGRPL_ |
| 0x27, 0x41 | 113 | WLKFWD |
| 0x2A | 31 | BLKSTNC |
| 0x30 | 91; 103 | TRNSITS; TBKLJUM |
| 0x43 | 96; 97 | TAGB; TAGC |
| 0x46 | 84; 85 | ROLLA; RLOVRA |
| 0x49 | 87 | RPRN |
| 0x53, 0x55 | 101; 102 | THRTORO; THRTORO |

State 0x49 (73 decimal) calls its motion request at prototype 0x800CC278, retail 0x800CA114. It selects prototype ID 81 (base_pw.pmc row 85), retail ID 87 (base_pw.pmc row 91). Both directory labels are RPRN, class 0 and raw role 0. The previous tentative TBKLJUM association is withdrawn: the actual TBKLJUM retail ID 103 is requested in state 0x30, not 0x49 in the local walk. RPRN's full meaning and actual visible phase remain unverified. The previously demonstrated L2 gate difference at state 0x49 is unaffected (prototype condition +0xC8 >=23 subject to earlier gates, retail rejection). The request wrapper can substitute a different motion; the join is not a guarantee of runtime playback, a recovered enum name, or a full state-machine transition analysis.

## Reproduction and data

Run the two verified GAME.OVR inputs through tools/audit_gameplay_states.py as described in the earlier catalogue, then:

```sh
python tools/audit_state_pmc_banks.py prototype/DATA.BIG retail/DATA.BIG prototype/PSX.EXE retail/SLUS_009.63 gameplay_states.csv output
```

The audit validates the DATA.BIG/EXE hashes, checks all banks and roster selectors and generates:
- [banks.csv](state-pmc-audit/banks.csv) — each bank in both revisions, scope, counts, SHA-256.
- [bank_crosswalk.csv](state-pmc-audit/bank_crosswalk.csv) — all 67 bank comparisons.
- [roster_assignments.csv](state-pmc-audit/roster_assignments.csv) — all 112 build-specific roster rows.
- [motion_slots.csv](state-pmc-audit/motion_slots.csv) — full 570-row native slot crosswalk including unrepresented slots.
- [state_motion_join.csv](state-pmc-audit/state_motion_join.csv) — 96 build-specific literal call candidates across 34 states.
- all_record_metadata.csv — locally generated 11,106-row complete directory inventory; not committed (no raw game payload written).
- [Reproducible audit script](../tools/audit_state_pmc_banks.py).

Further work: follow indirect motion requests through helpers, resolve dynamic IDs against the per-wrestler PCH moveset tables and selectors, then validate state/target/animation transitions and RPRN in an unmodified emulator. State names must remain unknown where evidence is absent. No game binaries or animations were committed or modified.
