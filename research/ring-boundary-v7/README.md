# Ring Size Modifier V7 — weapon placement (125% user-confirmed; WIP)
2027-01-01 · PlayStation USA retail SLUS-00963 · GameShark RAM codes only

## User-confirmed baseline
The project owner reported after the recommended 125% V6 visual test: "Works. The only thing I can possibly see wrong now is weapon placement." This confirms the reported V6 setup at the contextual 125% test size, not every arena, match type, percentage or optional group. No change is made to any V1–V6 code. No PPF.

## V7 gameplay confirmation — 2027-01-01

After the recommended 125% Ringside Weapon Spawn test, the project owner reported: **"Works."** This records successful weapon placement in the tested 125% gameplay configuration with the prior ring-size changes. The exact arena, enabled optional entries and individual pickup/drop/throw scenarios were not specified in the confirmation. Treat 125% as the recommended playable preset, not an exhaustive compatibility certification.

| Code group / preset | Verification status |
|---|---|
| 125% Ringside Weapon Spawn | User-confirmed working in gameplay; also offline verified |
| 125% Weapon Drop Boundaries | Offline tested; no separate gameplay confirmation |
| 125% alternate on-mat spawn and ramp | Experimental; offline tested; gameplay unconfirmed |
| 150% and 200% (all V7 groups) | Offline verified; gameplay unconfirmed |
| 100% restoration | Byte-exact original overlay restoration verified offline; live restoration not independently confirmed |

## Install / restore
Use matching V1–V6 codes and the following new independent supplements. Begin with the confirmed **Ringside Weapon Spawn at 125% alone**, before starting a fresh normal singles match. Once spawn placement is confirmed, optionally add Weapon Drop Boundaries if dropped weapons still move or land at the old boundaries. The alternate on-mat spawn and ramp code are experimental and independent; only test if needed. Use a CPU interpreter if possible; do not switch sizes in a running match. Disable modified entries before applying their own restoration entries, then cold boot/reload. Full stock reset also requires restoring/disabling V1–V6. Existing spawned objects will not retroactively move solely by changing the spawn routine.

| Width & length | Ringside Weapon Spawn | Weapon Drop Boundaries | Alternate on-mat spawn (experimental) | Ramp (experimental) |
|---|---|---|---|---|
| 125% | [Code](GS_125_Ringside_Weapon_Spawn.txt) | [Code](GS_125_Weapon_Drop_Boundaries.txt) | [Code](GS_125_In_Ring_Weapon_Spawn_Experimental.txt) | [Code](GS_125_Weapon_Ramp_Experimental.txt) |
| 150% | [Code](GS_150_Ringside_Weapon_Spawn.txt) | [Code](GS_150_Weapon_Drop_Boundaries.txt) | [Code](GS_150_In_Ring_Weapon_Spawn_Experimental.txt) | [Code](GS_150_Weapon_Ramp_Experimental.txt) |
| 200% | [Code](GS_200_Ringside_Weapon_Spawn.txt) | [Code](GS_200_Weapon_Drop_Boundaries.txt) | [Code](GS_200_In_Ring_Weapon_Spawn_Experimental.txt) | [Code](GS_200_Weapon_Ramp_Experimental.txt) |
| 100% restore | [Restore](GS_100_Ringside_Weapon_Spawn.txt) | [Restore](GS_100_Weapon_Drop_Boundaries.txt) | [Restore](GS_100_In_Ring_Weapon_Spawn_Experimental.txt) | [Restore](GS_100_Weapon_Ramp_Experimental.txt) |

## Native placement trace
GAME.OVR base 800B08E0, guard D00B08E0 0006 per write. Four 52-byte runtime records start at 800FA040; +04 type, +05 state, +06 proximity flag, +08/+0A signed X/Z, +0C vertical coordinate and +10 owner pointer. Active count 800D8A08. Native model table 800B0930 is consumed by loader at 800B2140–800B2164; free render path 800B23EC -> 80044708 copies +08,+0C,+0A to entity X,Y,Z, confirming the stored axes. The held path at 800B22F4–800B23D8 uses joint midpoint and PMO rotations, untouched (see [weapon PMC/PMO research](../2026-12-23-pmc-weapon-props.md)).

- 800D3E64 (initialization, caller 800B6888) calls 800D3ADC at 800D403C for ordinary floor props. 800D3D5C calls it at 800D3E18 on re-entry from backstage and state 5 respawn invokes it at 800D4934. The function draws two unsigned random values from 80070F40. The first's low two bits select: 0 = X−1392, 1 = X+1392, 2 or 3 = Z−1392; the fourth selector duplicates the third edge. The perpendicular coordinate is RNG % 2528 − 1264. Y=0. The positive-Z entrance side is not a distinct fixed spawn edge in this routine.
- V7 rescales the fixed anchor and both modulo spans. 800D3AFC, 800D3B04, 800D3B08 contain the three signed fixed-position immediates. The reciprocal modulus blocks at 800D3B14..800D3B40 and 800D3B54..800D3B80 are replaced with direct unsigned DIVU and MFHI to get the resized range exactly. No extra RNG draws, no new code cave, no changed model IDs or weapon size. Division uses a nonzero immediate and enough intervening instructions; real PS1 HI/LO timing is not measured.
- The alternate mode-3 placement 800D3B9C (calls 800D3E08, 800D418C) draws two coordinates RNG % 944 − 472 and sets Y=400; likely on-mat mode. Its two independently resized moduli are optional. Match-rule semantics are not exhaustively confirmed. Backstage arrival 800D3C40 (call 800D2CE0, sets wrestler state/region 8) uses different X/Z ranges and Y=400 and remains unchanged. State 6 off-map sentinel −25536 is also untouched.

| Size | Ringside anchor | Perpendicular random range | Alternate on-mat random range |
|---|---:|---:|---:|
| 100% | ±1392 | −1264..1263 | −472..471 |
| 125% | ±1740 | −1580..1579 | −590..589 |
| 150% | ±2088 | −1896..1895 | −708..707 |
| 200% | ±2784 | −2528..2527 | −944..943 |

## Pickup / carried / dropped objects
800D41CC–800D42C8 tests availability state 0 and both axes against actual current weapon coordinate ±160 inclusive, after actor eligibility tests. 800D42CC–800D43F4 updates proximity flags with the same ±160 distance; 800D43F8–800D4500 selects closest free weapon by Manhattan distance with a height condition. No need to enlarge pickup range: enlarged positions are used automatically and wrestler size is unchanged. 800D4504 attaches pointer to wrestler+178h; 800D453C sets drop states, and 800D0158 writes current skeletal joint coordinates into weapon X/Z/Y. These and hitboxes, damage, swing animations and speeds are not modified.

The native drop movement path 800D3804 uses independent limits, while 800D4634–800D4774 chooses landing height and 800D47D4–800D48C4 nudges the dropped object at the ring edges. The optional Weapon Drop Boundaries entry changes 20 signed/unsigned immediate halfwords. It preserves fixed weapon clearances, inclusive edge tests, Z +150 offset, and all per-frame movement amounts ±19/38/40/48, vertical −48/−16, 400 height and timing.

| Parameter | Retail | 125% | 150% | 200% |
|---|---:|---:|---:|---:|
| In-ring nudge limit R−53 | 707 | 897 | 1087 | 1467 |
| Outer nudge limit B−65 | 1639 | 2065 | 2491 | 3343 |
| Inner apron exclusion A+128 | 1080 | 1318 | 1556 | 2032 |
| Apron landing gate A−1 | 951 | 1189 | 1427 | 1903 |
| Drop side nudge R−48 | 712 | 902 | 1092 | 1472 |

R=V1 logical ring 760, A=V2 apron 952, B=V5 outer floor 1704, all scaled with size. The positive inclusive comparisons use limit+1. The original Z+150 asymmetry is retained as a fixed local offset rather than scaling the object or its animation.

## Separate ramp experiment
800D38FC/3914 and 800D3930/3950 bound weapon X in the ramp/landing zones (400−129 and 550−129 stock). 800D4728..800D474C computes the ramp drop height with original signed fixed-point arithmetic: q=trunc(((Z−1405)*256)/1145), Y=trunc(q*200/256). V7 optional ramp entry retains the stock 300-unit offset from the V5 near-ramp boundary, 200 height factor, signed truncation and nudges, and adjusts denominator to farZ−nearZ. Original farZ=2850 and nearZ=1705; at 125% near=2131, far=3562, denominator=1431, start=1831. This is a weapon-only hypothesis: live ramp floor/contact positions, stage/backstage transition and vertical alignment are not verified. Requires matching V5 scaled region data; do not start with this group.

## Original provenance
Private Drive retail bytes independently retrieved and hashed, matching V6:
- SLUS_009.63 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426
- DATA.BIG 9bc84905477c232adce31721d3e8e173b54048aae73b32861976d847bc693816

Previous user-supplied 6550-byte LINKINFO.PLN workspace copy SHA-256 ff0af581e0bfb67b2fa562b7a54a8dd7140d5306d3757ca46000154a0048f492 confirms native model slot names 74 belt, 75 tazer, 76 noaccess, 77 trashcan, 78 sink, 79 table, 80 grate, 81 halli, 82 crutch, 83 cane, 84 pipe, 85 bat, 86 bat2, 87 chair. Native type 6 points to slot 87 (chair), not 81; no change. No original binary or game asset distributed.

## Verification
[Exact original and replacement halfwords and disassembly](Address_Audit.csv) · [Offline test log](Verification.txt)

The isolated MIPS interpreter executes the retail and patched instruction paths with branch/load delay handling; only RNG is stubbed for the spawn test. 10,608 ordinary spawn tests, 2,652 alternate spawn tests, 5,616 boundary-nudge cases, 840 height selection cases, 980 ring-drop nudge cases, 400 pickup query cases passed across stock and all three scales. 122 distinct changed halfwords; no overlap with earlier audited V1–V6, exact overlay restoration, guard rejects FLUFF, all 16 code files match audit. Tests execute individual routines, not a full PS1 game. The code does not resize weapons or alter damage, actor dimensions, ring height, native movement/animation timings, held-object transforms or pickup reach. The above counts are offline tests, separate from the reported successful 125% weapon placement gameplay test. In-game pickup edge cases, individual drop/ramp/on-mat tests, throw trajectory, weapon-camera behaviour, AI pursuit, all match modes and 150/200% remain unverified.
