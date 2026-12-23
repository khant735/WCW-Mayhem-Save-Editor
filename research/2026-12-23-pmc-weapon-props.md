# 2026-12-23 — Weapon PMC and rigid-object PMO research

## Cross-revision identity

The supplied July prototype and US retail DATA.BIG contain two distinct weapon banks.
PMC describes the actor's 20 skeletal channels and root travel; PMO describes the rigid object's three angular channels. Neither file holds geometry or textures.

| File | Bytes (both) | Prototype SHA-256 | Retail SHA-256 |
|---|---:|---|---|
| wpn_pw.pmc | 25,896 | `50178e660223a9da2d48c687ddcad657a21b32f214be257b60d08323a2513d60` | `707d2cfe4aeacd1989a7bccade01d7f32f80b7fcad3ba6d3ccc12b3bc5919a7b` |
| wpn1_pw.pmo | 3,104 | `e51ab6efce1dca4d9f4129a14db84aaaf2632cfd6fa01e146851101755e99785` | `fcce1cab8ed0b5349aac3d2780887e6ffb1a31f435c94c1aa29ab5c2dbf81e0f` |

All numbered records shift by six IDs, consistent with the previously established six additional retail animation slots. The weapon motion payloads and timelines are identical across the two revisions. The 27 PMO records match 26 class-15 PMC records and one victory pose in base_pw.pmc by native ID, not by directory order. There are also seven class-4 response records in wpn_pw.pmc with no PMO track.

## Complete rigid animation catalogue

B = bat-family; C = chair-family; T = title belt, inferred from labels/geometry and corroborated by retail type 13. Labels describe internal names, not confirmed gameplay move titles. Durations are ticks at 30 Hz.

| PMO label | July ID | Retail ID | Ticks | PMC keys | PMO bytes | Notes |
|---|---:|---:|---:|---:|---:|---|
| HITBATB_B | 141 | 147 | 32 | 15 | 90 |  |
| CHRHITB_C | 142 | 148 | 37 | 13 | 78 |  |
| BATSWNG_B | 143 | 149 | 23 | 11 | 66 |  |
| BATDROP_B | 144 | 150 | 16 | 9 | 54 |  |
| BATSHFL_B | 145 | 151 | 12 | 7 | 42 |  |
| BATSTNC_B | 146 | 152 | 39 | 3 | 18 |  |
| BATBACK_B | 147 | 153 | 29 | 10 | 60 |  |
| BATFWD_B | 148 | 154 | 30 | 10 | 60 |  |
| BATHEDA_B | 149 | 155 | 34 | 14 | 84 |  |
| BATSTAB_B | 150 | 156 | 32 | 14 | 84 |  |
| CHRSWNG_C | 151 | 157 | 31 | 17 | 96 | One key crosses record boundary |
| CHRDROP_C | 152 | 158 | 32 | 12 | 66 | One key crosses record boundary |
| CHRSHFL_C | 153 | 159 | 18 | 9 | 108 | 9 extra complete keys unused |
| CHRSTNC_C | 154 | 160 | 39 | 3 | 18 |  |
| CHRBACK_C | 155 | 161 | 29 | 15 | 90 |  |
| CHRFWD_C | 156 | 162 | 30 | 11 | 66 |  |
| CHRHEDA_C | 157 | 163 | 25 | 15 | 90 |  |
| CHRSTAB_C | 158 | 164 | 30 | 11 | 66 |  |
| HITBATF_B | 159 | 165 | 44 | 17 | 102 |  |
| CHRHITF_C | 160 | 166 | 48 | 16 | 96 |  |
| 2HANDUP_C | 161 | 167 | 38 | 15 | 90 |  |
| BATUP_B | 162 | 168 | 54 | 11 | 66 |  |
| CHRSRING_C | 163 | 169 | 34 | 9 | 54 | PMC label CHRSRIN |
| BATSRING_B | 164 | 170 | 43 | 16 | 90 | One key crosses record boundary |
| CHR2RING_C | 165 | 171 | 30 | 13 | 78 |  |
| BAT2RING_B | 166 | 172 | 46 | 18 | 434 | 54 extra complete keys unused; two trailing bytes |
| VICPOSE_T | 105 | 111 | 169 | 53 | 318 | base_pw.pmc |

The response-only rows (July → retail): FRHDHIT 275→281, APRNHTR 258→264, FRSTGR 285→291, FLTHROP 272→278, FRHDHIT 278→284, FRSTHIT 286→292, FRSTHIT 290→296. Durations respectively 30, 41, 40, 82, 83, 23 and 50 ticks. Six weapon attacks have PCH response candidates (July IDs):

- BATSWNG, BATHEDA, CHRHEDA: 275, 258, 285, 272, 278.
- BATSTAB, CHRSTAB: 286, 258, 285, 272, 290.
- CHRSWNG: 275, 258, 285, 272, 290.

Retail IDs are six higher. Responses do not share a single exact attacker timeline and the response metadata flag is zero; no automatic opponent-contact synchronization is asserted.

## Recovered native format and transforms

- Header bytes 01 4E, u16 count at +2. Each descriptor has a NUL label aligned to four bytes, u16 size hint (floor span/4), u16 global animation ID and u32 relative offset from end of directory (540 bytes in these banks). Native uses signed low-halfword offset. Each rotation key is three u16 values; no translation is stored.
- Retail loader calls the PMO loader at 80013FCC (8005459C; filename at 800127D8). Prototype: 8005759C, filename 80013998. Sample by ID/actor Q12 time at 800546C4 / 800576C4; key decode 800549E8 / 800579E8. The scalar native formula is `(((int(u)-32768)>>3)+1)>>1`. All 65,536 inputs were independently executed through the scalar instructions of **each executable** and matched exactly.
- The sampler uses PMC key indices and Q12 weights, wraps opposite-sign angles across the half-turn, and outputs signed low halfwords. Three short PMO rows (CHRSWNG, CHRDROP, BATSRING) read a six-byte key in the succeeding descriptor's payload. The bounded preview reproduces only these known single-key overruns within the bank; unknown malformed tracks are rejected. Extra keys in CHRSHFL and BAT2RING are not sampled.
- Retail GAME.OVR loads the weapon entity from a LINKINFO model slot at 800B2140–800B2164. At 800B21CC, entity rotation mode is set to 1. The render path 80044E0C–80044E70 calls X, Z, then Y rotation helpers, so use the verified Q12 root matrix path, not the skeletal local rotation order.
- GAME.OVR 800B22F4–800B2300 passes actor+72 animation ID and actor+64 Q12 time. 800B2314 and 800B2348 fetch joint-position records 17 and 7 respectively (8-byte stride, 160 bytes per wrestler). 800B2354–800B2394 sums signed low halfwords and arithmetic-halves each axis. Y adjustment is -26 minus actor+104, or +26 plus actor+104 for type 13. 800B23C8 and 800B23D8 set position and angular rotation. Actor heading/entity parent transform, pitch, ground height and hold/release state are not simulated by the preview. It uses current model-space skeletal origins 7 and 17 with height zero; this is a native-derived attachment approximation, not an in-game contact trace.
- The renderer uses original P3O vertices and PTL UVs, rotates the rigid mesh, and rebases group/vertex/material indices into the wrestler draw stream. Texture slots and filtered UV islands remain separate. The same 30 ticks/s clock, pause/step, renderer and camera paths are used. Bind-pose OBJ export is unchanged.

## Native retail weapon-type table and assets

GAME.OVR (base 800B08E0) has the u16 slot table at 800B0930. Labels are from 800D89D0. At runtime the browser resolves the native slots through mounted FILESYS.BIG/LINKINFO.PLN when available; the original FILESYS.BIG and prototype GAME.OVR were not among the supplied loose files for this audit. Exact per-type filename and prototype dispatch remain subject to that link. The default attached bat is type 1 (black bat) when native slot resolves to a bat asset; otherwise use bat.p3o, chair.p3o or tt_belt.p3o by family. No invented per-prop tracks.

| Type | Native label | LINKINFO slot | Likely asset |
|---:|---|---:|---|
| 0 | CHAIR | 87 | chair |
| 1 | BLACK BAT | 86 | bat/bat2 |
| 2 | WOOD BAT | 85 | bat/bat2 |
| 3 | PIPE | 84 | pipe |
| 4 | SINGAPORE CANE | 83 | cane |
| 5 | CRUTCH | 82 | crutch |
| 6 | HALLIBURTON | 87 | shares chair slot |
| 7 | GRATE | 80 | grate |
| 8 | TABLE | 79 | table |
| 9 | SINK | 78 | sink |
| 10 | TRASH CAN | 77 | trashcan |
| 11 | NO ACCESS SIGN | 76 | stopsign |
| 12 | TAZER | 75 | tazer |
| 13 | (special belt) | 74 | tt_belt |

All 18 named prop P3O models and corresponding same-stem PTL packs were decoded in both MOTEX archives. Every PTL hash is identical across revisions; all P3O hashes are identical except the belt. Same-stem association is an archive observation, not proof that the game dispatches every model as a held object. The inventory is:

| P3O / PTL stem | Prototype vertices / faces | Retail vertices / faces | TIMs | PMO family association |
|---|---:|---:|---:|---|
| bat | 21/20 | 21/20 | 1 | B |
| bat2 | 21/20 | 21/20 | 1 | B |
| cane | 9/6 | 9/6 | 1 | Not independently verified |
| chair | 18/14 | 18/14 | 1 | C |
| cookie | 9/6 | 9/6 | 1 | Not independently verified |
| crutch | 30/29 | 30/29 | 1 | Not independently verified |
| fry_pan | 36/35 | 36/35 | 1 | Not independently verified |
| guitar | 24/30 | 24/30 | 2 | Not independently verified |
| ladder | 9/5 | 9/5 | 1 | Not independently verified |
| mailbox | 18/14 | 18/14 | 2 | Not independently verified |
| sink | 57/57 | 57/57 | 2 | Not independently verified |
| stopsign | 42/30 | 42/30 | 1 | Not independently verified |
| trashcan | 18/16 | 18/16 | 2 | Not independently verified |
| grate | 9/6 | 9/6 | 1 | Not independently verified |
| pipe | 9/6 | 9/6 | 1 | Not independently verified |
| table | 15/15 | 15/15 | 2 | Not independently verified |
| tazer | 30/26 | 30/26 | 1 | Not independently verified |
| tt_belt | 36/36 | 21/20 | 1 | T |

The prototype belt P3O is 4,313 bytes (SHA-256 prefix dca4b93288f9); retail 2,401 bytes (67322ca5528c), while its texture pack remains identical. Other prop models do not acquire independent PMO tracks simply because they are present. Weapon-family reuse for the pipe/cane/crutch and environmental objects, exact attachment offsets on individual characters, physics, throwing, collision, weapon pickup/release, opponent contact and prototype overlay state need further native/runtime evidence.

## Viewer usage and verification

Mount the original disc, open MOTEX.BIG, then select bat.p3o, bat2.p3o, chair.p3o or tt_belt.p3o in Props / Weapons. Their motion bank is preselected and only records with matching PMO family tracks are listed; choose an animation and Play PMC. Standalone rotates at the origin. On a wrestler choose wpn_pw.pmc and an actor record; the Show prop checkbox appears when a matching PMO and mesh are available, enabled by default. For the belt select VICPOSE in base_pw.pmc. Existing Compare pair is retained for other records. No automatic prop on response-only records.

Reproducible user-supplied input tests:

```
MayhemPmcWeaponAudit retail DATA.BIG MOTEX.BIG SLUS_009.63
MayhemPmcWeaponAudit prototype DATA.BIG MOTEX.BIG PSX.EXE
python tools/verify_pmo_native.py SLUS_009.63 PSX.EXE
```

Each real-asset audit verified 27 tracks, seven response records, 2,048 integer and half-tick pose checks including prop-only and combined geometry, plus 54 textured combined GPU draw-stream checks (first/last tick). Synthetic test covers parser bounds, ID matching, angles and wrap, rigid matrix, joint midpoint, merging and unmapped material handling. Existing PMC motion, catalogue and GPU scene synthetic tests passed locally; Windows interactive/pixel parity remains for testing on hardware. No game asset bytes or executable are committed.
