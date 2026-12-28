# 2026-12-28 — Legacy PMC identities and dynamic gameplay-state requests

Follow-up to the [complete 67-bank audit](2026-12-28-gameplay-state-pmc-audit.md) using the same six owner-supplied input files and verified hashes. Original binaries unchanged.

**Later milestone:** [Complete record catalogue and native moveset selection](2026-12-28-pmc-record-catalogue.md) inventories all 11,106 directory rows and expands candidate state coverage to 64/94. The 41-state milestone below remains the stricter direct/previous-dynamic evidence count.

## Unidentified PMC files

Every PMC archive member has a structural classification, but not every bank has a confirmed original owner or loader. Five files are outside the active gameplay and known front-end namespaces:

| Bank | Directory rows | Evidence / identity | Confidence |
|---|---:|---|---|
| SR_pw.pmc | 81 | Stevie Ray: the older tom.pch roster names code SR explicitly; current wrestler.pch names SY Stevie Ray | Verified historical code association |
| LM_pw.pmc | 89 | Closest active bank is LJ_pw.pmc, Lizmark Jr.; 74 shared label occurrences | Strong moveset association, original owner not proved |
| BA_pw.pmc | 113 | Closest active bank is HH_pw.pmc, Hollywood Hogan; 70 shared label occurrences; contains HOGANB/HOGANC | Similar moveset, not confirmed owner |
| anim01.pmc | 96 | ID-less compact alternate bank, 83 unique offsets | Format known, function/owner unknown |
| animfe.pmc | 4 | Compact numbered records with raw ID 0, four distinct offsets | Format known, original loader/function unknown |

All five are byte-identical across the two revisions. fluff.pmc is separately identified as a two-record front-end bank, with a literal filename at main EXE file offset 0x820 in both builds.

### Older roster database

DATA.BIG also contains tom.pch (43,078 bytes, SHA-256 507af0d9858371bc7204c497a07742c4cdd0af90f236275b533300b0d816264b), byte-identical in both revisions. Its KCHR header declares 54 records of 508 bytes, and the name offsets in those records resolve within the following 4,524-byte string block. At row index 49 the code is SR and the string is STEVIE RAY. The current wrestler.pch (56 records) has Stevie Ray at index 52, code SY; the newer executable's active selector consequently resolves SY_pw.pmc rather than SR. The old database also names ME=Meng and TM=Tokyo Magnum, but neither is a native active bank code in the newer 56-code table.

Neither BA nor LM occurs as a code in either PCH roster. No literal BA_pw.pmc, LM_pw.pmc, SR_pw.pmc, anim01.pmc, animfe.pmc or tom.pch filename was found in either original main executable or GAME overlay (case-insensitive byte scan). This negative evidence plus the active selector inventory supports legacy/alternate classification, but does not rule out dynamic filename construction or a currently unknown loader. The active wrestler.pch filename occurs at EXE file offset 0x810 in both revisions.

Legacy similarity uses every active bank (61 including shared/weapon/reversal) as comparison candidate. Compare label multiplicity, and separately the complete record byte hash with only its two-byte footer ID removed; neither method implies decoded joint poses agree. LM shares 74/89 labels with LJ; next candidates PS (63) and PI (59). SR shares 69/81 with SY, next BW (49). BA shares 70/113 with HH, next HO (65). LM/SR have zero exact record-hash matches with any active bank under the latter method; BA has at most 10 such matches per active bank. Thus the names Lizmark Jr. and Hogan are similarity-based, not native identity assignments. The unusual legacy IDs and compatibility preview parser remain separate from the native footer ID namespace.

## Seven additional state-to-animation associations

Read-only disassembly of the dynamic return producers in both overlays and a conservative leaf-helper control-flow enumeration (including delay slots) recovered finite potential motion ID sets for six weapon-related states. The enumeration forks conditional branches and retains unknown return values; it is not a proof that each possible helper return is reachable from each individual state. For states 0x15–0x17 the same handler and helper are used; the helper branches on current state, target +0xAE and a descriptor-derived index. The first helper also has null-guard paths with an unresolved return value. The following is the union of known potential native motion requests.

| State (hex) | Prototype IDs (decimal) | Retail IDs (decimal) | Native PMC labels (same order) |
|---|---|---|---|
| 15, 16, 17 | 143,149,150,151,157,158 | 149,155,156,157,163,164 | BATSWNG, BATHEDA, BATSTAB, CHRSWNG, CHRHEDA, CHRSTAB |
| 19 | 161,162 | 167,168 | 2HANDUP, BATUP |
| 1A | 144,152 | 150,158 | BATDROP, CHRDROP |
| 1B | 165,166 | 171,172 | CHR2RIN, BAT2RIN |
| 25 | 102/101,104/103 | 108/107,110/109 | LIFTB/LIFTB_D, LIFTA/LIFTA_D |

All known weapon motion candidates are in wpn_pw.pmc, all four lift candidates in base_pw.pmc. All align under the +6 native motion ID crosswalk. For state 0x25, target state 0x3A selects self/target LIFTB/LIFTB_D and target state 0x3B selects LIFTA/LIFTA_D on the explicitly traced paths; the calls use distinct registers and receivers and the synchronized partner's state is subsequently set to 0x39. Other prototype paths with unresolved selector inputs are not ruled out.

| State group | Prototype producer → request | Retail producer → request |
|---|---|---|
| 15–17 | 800D67E4 → 800CBA84 | 800D49BC → 800C98E8 |
| 19 | 800D68E4 → 800CBC3C | 800D4ABC → 800C9A8C |
| 1A | 800D6914 → 800CBDA4 | 800D4AEC → 800C9C10 |
| 1B | 800D6944 → 800CBE34 | 800D4B1C → 800C9CA0 |
| 25 | assignments 800CB4F8–800CB510 → 800CB584/800CB59C | assignments 800C91FC–800C9218 → 800C92AC/800C92C4 |

This increases the number of state slots with an evidence-backed motion association from 34/94 to **41/94**, not the number of conclusively named states. The remaining 53 require further analysis of helpers, shared transitions, state entry/exit and real runtime events; seven new associations do not guarantee reachable frames or fully resolve all dynamic requests of the earlier 34. No original developer state names are recovered. L2 state 0x49 still requests RPRN and its prior eligibility difference remains unchanged.

## Reproduce

Run beside the previous two audit scripts:

```sh
python tools/audit_legacy_pmc_and_dynamic_states.py prototype/DATA.BIG retail/DATA.BIG prototype/PSX.EXE retail/SLUS_009.63 prototype/GAME.OVR retail/GAME.OVR output
```

- [Audit script](../tools/audit_legacy_pmc_and_dynamic_states.py)
- [Legacy similarity comparison](state-pmc-followup/legacy_similarity.csv) — all 3 x 61 x 2 comparisons.
- [Legacy filename reference scan](state-pmc-followup/legacy_references.csv)
- [Older roster names and codes](state-pmc-followup/tom_roster.csv)
- [Dynamic state motion candidates](state-pmc-followup/dynamic_state_candidates.csv) — 62 records; blank ID marks unknown helper return.

Only textual research and metadata are committed. No patch, save editor runtime change, or emulator test was performed.
