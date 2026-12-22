# Retail PMC corner, apron and rope inventory (2026-12-22)

Scanned numbered PMC directories in the extracted retail DATA.BIG archive. IDs come from record footers; classes come from wrestler.pch at 0x823c + 28*ID + 9. Repeated bank occurrences are deduplicated. Labels are original; semantic expansions and gameplay accessibility remain unverified.

| Label | IDs | Native class |
|---|---|---|
| APRNCHK | 1–6 | 17 |
| APRCLIM | 7 | 17 |
| APRNHTD | 8–9 | 17 |
| APRNGRB | 10 | 17 |
| APRNGRP | 11,14 | 17 |
| APRHLDA | 15–16 | 17 |
| APRJUMP | 17–18 | 17 |
| APRKIKA | 19 | 17 |
| APRKNA | 20 | 17 |
| APRSHFL | 21 | 17 |
| APRSTBK | 22 | 17 |
| APRSTND | 23 | 17 |
| APRNSPL | 24–27 | 17 |
| CLDNAPR | 28 | 17 |
| CLMBUCK | 32–33 | 0 |
| IRIWHIP | 55,57 | 0 |
| ENT2ROP | 80 | 0 |
| EXT2ROP | 82 | 0 |
| RUNTURN | 88 | 0 |
| RUN_ORP | 89 | 0 |
| THR2ROP | 99–100 | 0 |
| APRNHTM | 245 / 263 | 1 / 4 |
| APRNHTR | 246 / 264 | 1 / 4 |
| APRNHIT | 247 | 1 |
| FLTHROP | 259 / 278 | 1 / 4 |
| CLTHRUN | 381 / 395 | 2 / 5 |
| RUNBLKR | 407–408 | 14 |
| BIGFRUN | 377 / 486 | 10 / 6 |
| RUNSPOT | 557 | 18 |

Class 17 is strong evidence of a dedicated apron family, but apron-labelled records also occur in classes 1 and 4. Class 0 is shared by corner climbing, rope interactions and locomotion. Class 18 includes RUNSPOT, so RUN alone is not sufficient evidence of a running attack. Avoid substring ROP matching DROP labels (e.g. BAKDROP, LEGDROP). Use independent, overlapping move-type tags with explicit evidence levels; preserve role classification. Presence in a bank does not prove gameplay accessibility. This inventory does not implement viewer filters or establish native handler behavior.

## Participant metadata audit

All 570 retail wrestler.pch metadata rows (0x823c, stride 28) were counted using default response u16 at +14 and response flag at +25, prioritizing the response flag. 151 are flagged responses, 222 non-response rows have a default partner ID below 570, and 197 non-response rows have default ID 0xffff. All 51 class-18 rows fall in the last group. This supports taunt identification but does not prove solo execution: conditional response fields and native gameplay handlers may select other partners. A participant filter should distinguish no default partner, default partner, response and unknown; do not equate default partner presence with synchronized contact. Viewer implementation and tests remain outstanding.
