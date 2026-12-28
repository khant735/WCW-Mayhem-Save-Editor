# 2026-12-28 — Native PMC census (verified retail and July prototype)

This rerun uses the two user-supplied `DATA.BIG` archives and their
associated executables. The original binary inputs remain read-only
and are not included in this repository. This supersedes the previous
"inputs unavailable" limitation in the identification WIP. It does
not establish native gameplay state or animation sequencing.

## Provenance and complete coverage

| Input | Bytes | SHA-256 |
|---|---:|---|
| July prototype DATA.BIG | 8,215,848 | 96178b512f7b06249a76aa79552d5c69ded7b297cff5c3545afeddb533a86c6a |
| USA retail DATA.BIG | 8,215,000 | 9bc84905477c232adce31721d3e8e173b54048aae73b32861976d847bc693816 |
| July PSX.EXE | 976,896 | e9e68ac2f9e9f71c43526ea2744555849bb5f2ae1a622e36305f1080a1cefd8a |
| Retail SLUS_009.63 | 974,848 | 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a |

The audit matched both executable anchor profiles and scale 336;
wrestler.pch reports 564/570 metadata rows and 56 roster entries,
confirming the revision identification. The inputs contain the same
67 case-insensitive PMC names; there are no extra PMC filenames in
either revision. Both full audits returned exit code 0.

| Metric | Prototype | Retail |
|---|---:|---:|
| Banks | 67 | 67 |
| Directory rows | 5,550 | 5,556 |
| Decoded rows | 5,550 | 5,556 |
| Rejected rows | 0 | 0 |
| Distinct raw record SHA-256 fingerprints | 848 | 850 |
| Distinct decoded SHA-256 fingerprints (v1) | 811 | 812 |
| Rows with decoded match anywhere in other revision | 5,348 | 5,382 |
| Rows with decoded match in same named bank in other revision | 5,340 | 5,346 |

Counts are directory-row occurrences (aliases are retained), not
distinct move names. 787 distinct decoded fingerprints are shared;
24 are prototype-only and 25 retail-only under the existing profile
and decoder. They are not necessarily unique game actions. Six whole
PMC banks are byte-identical: anim01.pmc, animfe.pmc, BA_pw.pmc,
LM_pw.pmc, SR_pw.pmc and fluff.pmc. The other 61 differ.

Of the 5,346 retail rows with a decoded match in the corresponding
prototype bank, direct comparison confirms that 447 have identical
stored bytes, 4,820 have an equivalent stored record differing only
in the two-byte footer ID, and 79 have other byte differences.
The other 210 retail rows have no same-bank decoded-exact match.
Two additional records have raw-identical bytes but different decoded
fingerprints across profiles: LM_pw row 42 (ID 376 KNCLIP) and
SR_pw row 42 (ID 377 BIGFRUN). The current retail special-scale
override uses those IDs; July's decoder lacks the override. These
legacy-bank collisions are a decoder/profile caveat, not evidence
of changed stored motion or native legacy bank use.

All six retail inserted native IDs 68–73 occur in base_pw.pmc.
Two have decoded matches elsewhere in the prototype corpus
(68/69 FRSTHIT), while 70 FRSTHIT, 71 FRHDHIT, 72 BKHITV and
73 BKHDHIT have no exact decoded fingerprint match in that corpus.
This is evidence of four new decoded fingerprints, not six new
unique wrestling moves.

## Equipped finishers and response timing

All 56 PCH-equipped finisher IDs and all 56 associated +14 response
candidates resolve uniquely in their model-associated banks in both
revisions. Each retail ID is the prototype ID plus six.
All 112 corresponding record pairs are identical byte-for-byte
except for the two-byte footer ID; the decoded fingerprints also
match using their respective executable profiles. This confirms
that these equipped motion records did not change between the two
builds. The +14 field is a candidate from native response metadata;
this result does not prove the entire native transition sequence.

| Code | Retail equipped / response ID | Label | Equipped ticks | Response ticks |
|---|---|---|---:|---:|
| HH | 237 / 238 | PWRSLAM | 105 | 83 |
| GO | 222 / 221 | PWRSLAM | 207 | 164 |
| SH | 225 / 226 | PWRBOMB | 118 | 118 |
| KN | 232 / 231 | PWRBOMB | 105 | 101 |
| DP | 202 / 201 | DIAMCUT | 61 | 65 |
| WS, ST, WR | 223 / 224 | MLTDWN | 138 | 119 |
| RM | 220 / 219 | HURAA | 61 | 61 |
| BB | 229 / 230 | PILDRVR | 145 | 123 |
| CB | 233 / 234 | PWRBOMB | 83 | 83 |
| RF | 209 / 210 | LEGSWFD | 67 | 57 |

Only 25 of the 56 equipped/response pairs have the same duration in
either revision. The other 31 are unequal. Requiring an identical
duration before even loading the response candidate is not a valid
test of identity for these 31. The preview's response timing must
instead be investigated against native state transitions/contact
before implementing a synchronized preview; do not assume that
stretching or trimming the shorter clip is correct.

Hogan's PWRSLAM 237 attack has the exact same decoded and raw
record in five other retail banks (KN, MM, BD, DD, SO). Goldberg's
PWRSLAM 222 is shared with MG. The different IDs and timings mean
the two PWRSLAM labels do not represent the same stored motion.
The data confirms the user-reported roster/CAW title discrepancies
are not explained by an equipped-animation replacement between
these discs; it does not determine whether the actual move is
a powerslam, a running leg drop, a jackhammer, or a multi-stage
native action. Likewise, the PILDRVR label alone is not proof of a
particular piledriver variant.

WS, ST and WR share an exact raw record for equipped 223 MLTDWN
(138 ticks, 49 keys) in retail; in prototype the identical role
is ID 217 at WS/ST #91 and WR #86 (not #87). The same record is
also present in BD, LX and MG in each revision. This confirms
actual shared stored motion, not merely matching metadata.

## Five legacy/alternate bank crosswalk

Both revisions have the same raw bank bytes, and there are 383
rows in these five banks. Search candidates are limited to the
61 named gameplay bank types (including base, weapon and reversal
banks, excluding front-end and legacy/alternate banks). Only
rows with equal duration and key count are compared. The direct
comparison uses signed rotation and native XYZ values. Tier 3
threshold remains at 16 angle units and 2 root units; a separate
weak tier shows equal key timestamps/root values even when rotations
exceed that threshold.

| Bank | Rows | Retail exact decoded | Retail near | Retail equal timing/root only | Retail no candidate at these thresholds |
|---|---:|---:|---:|---:|---:|
| anim01.pmc | 96 | 0 | 35 | 7 | 54 |
| animfe.pmc | 4 | 0 | 0 | 1 | 3 |
| BA_pw.pmc | 113 | 28 | 0 | 15 | 70 |
| LM_pw.pmc | 89 | 0 | 1 | 39 | 49 |
| SR_pw.pmc | 81 | 0 | 1 | 27 | 53 |

Prototype best-tier counts (exact / near / weak / no candidate):
anim01 0/36/7/53, animfe 0/0/1/3, BA 29/0/17/67, LM 0/1/39/49,
SR 0/1/27/53. Candidate identity can still be ambiguous when
distinct labels/IDs share a fingerprint; no wrestler ownership
is established by the matches. The crosswalk records the best
evidence for each row, all distinct ID/label pairs at the best
tier, and nearest candidate bank rows. "No candidate at threshold"
does not mean unused or unique: a different decoder, timing,
root alignment or animation chain could change the result.

The user-identified walking pairs are now verified **near** matches
in both revisions, with exact timing and root keys and maximum
absolute signed rotation difference 9 units (~0.79 degrees).
They cannot be raw-identical because their record sizes differ.

| anim01 row | Prototype base row / ID | Retail base row / ID | Label | Ticks / keys | Mode | Max rotation delta | Max root delta |
|---|---|---|---|---|---|---:|---:|
| 95 | 110 / 106 | 116 / 112 | WLKBWD | 22 / 8 | 2 vs 0 | 9 | 0 |
| 96 | 111 / 107 | 117 / 113 | WLKFWD | 22 / 7 | 2 vs 0 | 9 | 0 |

This supports the visual walking labels and the alternate
packing interpretation, not mathematical equivalence of rotations.
Other close anim01 candidates include APRHLDA, APRKIKA, APRSTBK,
APRSTND, CLDNAPR, CNRSTNC, FEIDLE, PIVOT, ENTTORO, EXTTORO,
ROLLA, RUN_ORP, SHFLLFT, TAGD, TBSITID, TBKSTA and LIFTA.
The mixed movement/apron/rope/reaction hypothesis is supported;
the original runtime loader for this bank is still unverified.
animfe row 1 has a weak FEIDLE candidate (equal timing/root only);
row 3's reported Hogan hulking-up appearance remains unverified.

## Evidence tables

- [Complete 11,106-row fingerprint audit logs (LZMA ZIP; extract with 7-Zip or Python)](pmc-census-2026-12-28/full-fingerprints.zip)
- [All 67 bank fingerprints and row coverage](pmc-census-2026-12-28/banks.tsv)
- [All 56 equipped finishers and +14 response candidates across both profiles](pmc-census-2026-12-28/equipped-finishers.tsv)
- [All 766 legacy/alternate directory-row observations across both profiles](pmc-census-2026-12-28/legacy-crosswalk.tsv)

The tables are metadata and checksums only, not game assets.
The new Windows native build and shader workflow for commit
960202b728fe976a4795d8eca75948e72c253e02 both passed
([run 52360516280](https://github.com/khant735/WCW-Mayhem-Save-Editor/actions/runs/52360516280)).
No original files were modified. Actual emulator contact alignment,
state transitions, in-game visual semantics, and legacy loader
usage remain separate tasks.
