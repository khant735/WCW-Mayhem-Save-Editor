# 2026-12-28 — Complete PMC record catalogue and native moveset selection

Read-only follow-up to the [67-bank audit](2026-12-28-gameplay-state-pmc-audit.md) and [legacy/dynamic-state audit](2026-12-28-legacy-pmc-dynamic-states.md). All six original DATA.BIG, main executable and GAME.OVR inputs matched the previous SHA-256 values after this pass. No original files were modified or uploaded.

## Coverage

| | Prototype | Retail |
|---|---:|---:|
| Directory rows across all 67 banks | 5550 | 5556 |
| Rows with one or more evidence-backed state candidates (union, not exact runtime assignments) | 3763 | 3760 |
| Active rows still without such a candidate | 1402 | 1411 |
| Separate legacy/alternate/front-end namespace rows | 385 | 385 |
| Populated roster move/taunt/finisher slots | 4056 | 4056 |
| Distinct active wrestler bank rows referenced by those slots | 2362 | 2363 |

All 11,106 bank directory rows are represented, including duplicate offsets, raw-ID aliases, ID-less alternate records, and all BA/LM/SR/anim01/animfe/fluff entries. For inactive scopes, no current native state, role or response metadata is inferred from overlapping IDs. SR is identified by tom.pch; LM and BA retain only similarity-based owner hypotheses. No human-readable expansion is fabricated for unknown native labels. Raw metadata response role 0 or 1 is preserved rather than equating every record with attacker/victim.

## Native PCH grid

The old 22-byte stride observation is now resolved precisely. The actual 508-byte active wrestler row has a 14-row, 11-halfword grid beginning at +0x28; columns 0–9 are move choices, column 10 at +0x3C+22*row is the taunt-pool choice. These are roster row offsets, not gameplay state IDs.

All populated slots resolve within the respective wrestler's own active bank in both revisions. Per revision: 3,640 ordinary grid moves, 286 grid taunt choices, 35 first equipped taunts, 39 second equipped taunts, 56 equipped finishers. Repeated assignment slots and duplicate animation IDs are retained. The -1 sentinel is not a move. Exact human-readable input/position meanings of all grid row/column indices are not established.

| Evidence | Prototype | Retail |
|---|---|---|
| Ordinary/finisher selector entry | 800BF5D4 | 800BC648 |
| Sets self state 0x0F | 800BF6B0 | 800BC724 |
| Equipped finisher load +0x1EC | 800BF710 | 800BC77C |
| Finisher request | 800BF770 | 800BC7D0 |
| Ordinary grid load +0x28 after 22*row + 2*column | 800BF7D8 | 800BC838 |
| Grid motion request branch | 800BFA1C | 800BCA7C |
| 14-entry taunt-pool selector | 800C5F94 | 800C362C |
| Calls taunt request wrapper | 800C61E8 | 800C388C |

The move selector checks eligibility, may substitute another motion, or may enter another state/fail. Thus 0x0F is an evidence-backed **conditional move-entry state candidate**, not a guarantee for each animation/slot in every match. In each revision 2,172 distinct own-bank record rows have this moveset-entry candidate. The taunt selector reads the first-column-of-taunt-view (column 10 of the actual grid) and equipped taunts; state zero's +0xC0 sequence switch has 12 verified entries, and calls through the taunt wrapper also occur in states 0x42 and 0x57. These are candidate dispatch associations, not proof that state 0x00/42/57 universally means taunt.

## Response-state entry

The response chooser reads the five halfword metadata fields +0x0E/+0x10/+0x12/+0x14/+0x1A, with distinct conditions and special fallbacks. The response handler checks the selected descriptor byte +0x19, then conditionally sets self state 0x10 and requests that response motion.

| Evidence | Prototype | Retail |
|---|---|---|
| Response chooser entry | 800C56E8 | 800C2D24 |
| Response role check | 800BDC7C | 800BAB00 |
| Setter call (0x10) | 800BDCE8 | 800BAB7C |
| Response motion call | 800BDD18 | 800BABA4 |

A record has a response-entry candidate only when raw role=1 and at least one active native source metadata slot references that motion ID. There are 1,330 prototype and 1,326 retail candidate rows; multiple source IDs are retained as incoming references. Matching ID does not establish which wrestler bank supplies the response at runtime. Role-zero responses, unreferenced slots, special fallback IDs and context gates may take other routes. The explicit synchronized-pair fields and raw roles are evidence, but do not prove exact rendered animation pairing.

## State evidence coverage

41/94 state IDs retain direct literal or previously traced dynamic motion associations. Bounded subsidiary-helper analysis, explicit transition-before/after-motion instructions and moveset/taunt/response selector analysis add candidate associations to 23 more state slots, **64/94 total** in each revision. These are heterogeneous evidence levels. They are not 64 conclusively named states; a helper called by a dispatch state can change state or animate another wrestler.

Examples of explicit target entry:
- State 0x3F is set before requests 63/64 (PINSPLT), in the prototype at 800C0160 → 800C0188 and retail at 800BD258 → 800BD280.
- State 0x39 is set on the target after requesting LIFTB_D/LIFTA_D through the state-0x25 path (prototype 101/103, retail 107/109).

The bounded abstract interpreter first traces dispatch branches, then scans ten selected helper bodies. It expands the verified 12-entry state-zero subdispatch table. It forks conditional branches, approximates register values, does not model load delay or stack restoration, caps distinct tuples to 24 per PC, and does not recursively expand arbitrary callees. Its cap and unresolved transfer counts are in the diagnostics. The common fallback motion selector supplies IDs 23,50,51,52 and weapon stance IDs 146/154 prototype or 152/160 retail (requested, conditional, not all necessarily reachable in every calling state). The subsidiary dispatch candidate column must not be interpreted as the state at the exact frame of playback.

Thirty state slots remain without an animation association even at the candidate level. An additional 2,813 active directory rows remain without any recorded state candidate. The 770 separately classified directory rows cannot be joined to current gameplay simply by raw IDs. This is a substantial coverage increase, not final semantic identification of every animation. Actual reachability, pose semantics, unknown owner codes and all state-entry/exit behavior still require further native tracing/emulator validation. No binaries modified; no emulator test was run.

## Machine-readable catalogue

Each record partition uses the same header; concatenate data rows in file order. Each revision has eight partitions, 750 rows apart from the final partition. Every directory row is present exactly once within a revision. See [record catalogue folder](pmc-record-catalogue/) for all partitions and the state coverage, subsidiary-call evidence and trace diagnostic CSVs. The roster slot data is also available in each record's roster-slot-provenance column; the complete separate 8,112-row assignment table is generated by the script, not needed to deduplicate the record inventory.

- [Prototype record catalogue, first partition](pmc-record-catalogue/records-prototype-01.csv)
- [Retail record catalogue, first partition](pmc-record-catalogue/records-retail-01.csv)
- [State coverage](pmc-record-catalogue/state_coverage.csv)
- [Subsidiary request evidence](pmc-record-catalogue/subsidiary_requests.csv)
- [Helper diagnostics](pmc-record-catalogue/helper_trace_diagnostics.csv)
- [Reproducible complete catalogue script](../tools/audit_pmc_record_catalogue.py)

```sh
python tools/audit_pmc_record_catalogue.py prototype/DATA.BIG retail/DATA.BIG prototype/PSX.EXE retail/SLUS_009.63 prototype/GAME.OVR retail/GAME.OVR output
```

The script regenerates the earlier audits from the verified inputs and outputs the record catalogue, complete slot assignment table, raw PCH response IDs, incoming response references, separate state candidate columns, and all trace evidence. No extracted pose or original binary content is written to the repository.
