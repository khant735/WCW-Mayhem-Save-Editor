# 2026-12-24 — Roster fill, Goldberg idle and CAW source verification

## Roster and selection corrections

The scene editor has 67 slots (one primary, 59 opponents, four commentators and three referees). The new automatic-fill options are independent and unchecked by default. They do not restrict manual selection or modify support-role assignments. Retain true wrestler identities separately from appearance keys: WS/ST and RM/MR are separate appearances, BG/GO and SR/SY remain aliases; animated meshes take priority over static alternatives. ME and TM remain ordinary eligible hidden wrestlers. The actual prototype lacks MR.

| Goldberg primary | Default distinct opponents | With CAWs | With jobber candidates | With developers | With duplicates |
|---|---:|---:|---:|---:|---:|
| July prototype | 52 | 53 | 54 | 54 | 59 |
| USA retail | 53 | 54 | 55 | 55 | 59 |

The supplied FILESYS.BIG (SHA-256 `942d3807a78615afc8eaa0c6e948b52bb9e5810b8d3209c35693bc94a582a0ed`) contains 192 LINKINFO entries. Rows 1–4 map to SJ, TF, TA and NN, respectively. The earlier retail NGGDYNLN handler trace writes values 1, 2, 3, 4 (see [password dispatch](password-dispatch-mips.md)). This is consistent with a test-case group; the runtime appearance-override reads have not been completely traced. SJ/TF are therefore classified as **jobber/test-case candidates**, not as named real wrestlers. User-confirmed: TA is Tom Angus (TOM badge), NN is Nolan Nelson. Their original archive filenames and texture associations are preserved. Meng/Tokyo Magnum are considered hidden wrestlers rather than test-case candidates, irrespective of their real-world booking roles.

## Goldberg

Both archives decode GO as a skeletal P3O, whereas BG is a static P3O. The Goldberg tree group previews GO by default, puts GO first, and preserves explicit BG selection with an explanatory label. The automatic idle matches both ID and label in fluff.pmc (retail ID 0 FEIDLE1, 175 ticks; prototype ID 1 FEIDLE2, 165 ticks). It runs on the existing 30 Hz playback clock. A missing idle is reported rather than silently selecting an unrelated gameplay bank. Changing category/type/participant filters preserves the current record, elapsed clock, props and paired pose if the record remains visible; changing banks or deliberately selecting bind pose is still supported.

## Native CAW ordered source audit (REF first)

The three supplied CAW archives passed full native SHPP decoding: retail CAW_PSX.BIG 890 records, prototype CAW_PSX.BIG 804, prototype CAW.BIG 788. All seven palettes per archive were validated. The new read-only tool replays the hash-gated retail preset parameter dispatch against the original SLUS_009.63 and FLUFF.OVR; resolves each active group/layer in order; checks the actual source archives and compares decoded pixels and CLUTs. First-layer base-package preference and group-directory fallback are supported by 0x80056BE4–0x80056C54 in the retail compositor. Numeric resolver emissions such as 9 are reported separately, not invented as texture keys. NONE inherits previous state and is not a fixed template.

| Preset | Retail base | Actual ordered texture refs found retail | Prototype PSX found / identical | Prototype CAW found / identical |
|---|---|---:|---:|---:|
| REF | skin1.psh | 21/21 | 21 / 21 | 20 / 15 |
| WASP | skin8.psh | 14/14 | 14 / 14 | 10 / 6 |
| BIONIC | skin9.psh | 14/14 | 14 / 14 | 10 / 6 |
| INVISIBLE | skin10.psh | 14/14 | 14 / 14 | 10 / 10 |
| GRID | skin11.psh | 14/14 | 14 / 14 | 10 / 6 |
| MAYHEM | skin1.psh | 16/16 | 16 / 16 | 16 / 12 |
| SAMURAI | skin1.psh | 24/24 | 24 / 24 | 20 / 13 |
| DEATH | skin1.psh | 24/24 | 24 / 24 | 20 / 14 |
| DIABLO | skin1.psh | 24/24 | 24 / 24 | 20 / 14 |
| HILLBILLY | skin1.psh | 19/19 | 19 / 19 | 19 / 16 |
| NUKE | skin1.psh | 23/23 | 23 / 23 | 19 / 13 |
| CICLOPE | skin1.psh | 20/20 | 20 / 20 | 20 / 17 |

REF has ten base body group layers and eleven additional clothing/neckwear layers (21 ordered texture references; mirrored arms are counted for each group). Hair group has no active texture. The six numeric selector emissions are separate from the texture references. Its source keys are:

| Group | Ordered keys | Dimensions |
|---|---|---|
| Head | hd10 | 64 × 96 |
| Chest | ch1, chcY, chn6 | 64 × 64 |
| Back | bk1, bkcY, bkn6 | 64 × 64 |
| Upper arms (each) | amu1, acu5 | 32 × 128 |
| Lower arms (each) | amd1, acd5 | 32 × 128 |
| Front leg | lgf1, lf12 | 64 × 128 |
| Back leg | lgb1, lb12 | 64 × 128 |
| Boot | bot1, bc20 | 64 × 64 |

All ordered retail source references are available in the uploaded archives; prototype CAW_PSX.BIG has decoded-equivalent group-directory records even though separate skin packages are absent. The alternative prototype CAW.BIG is not interchangeable: some keys are missing or decoded content differs. These are comparisons of **retail selector outputs**, not a verification of prototype dispatch or runtime CLUT assignment. The LINKINFO table confirms model families LU6–LU (24–30), PO6–PO (31–37), AT6–AT (38–44), all pointing to AT_psx.ptl. The exact body family, height variant, UV-to-composited-atlas mapping, palette translation and compositor pixel operations have not been established. REF and other named CAW scene entries therefore remain explicitly unavailable rather than substituting a different character or fabricating composition; existing WF and individual geometry remain inspectable. This is a source-assembly prerequisite, not a completed native CAW preview.

Reproduce from user-owned files:

```sh
python tools/audit_caw_presets.py SLUS_009.63 FLUFF.OVR CAW_PSX.BIG proto-CAW_PSX.BIG proto-CAW.BIG FILESYS.BIG
python -m unittest discover -s tools -p test_audit_caw_presets.py -v
MayhemCawAuditTest CAW_PSX.BIG proto-CAW_PSX.BIG proto-CAW.BIG
MayhemPmcSceneAudit prototype DATA.BIG MOTEX.BIG PSX.EXE
MayhemPmcSceneAudit retail DATA.BIG MOTEX.BIG SLUS_009.63
MayhemPmcPoseAudit DATA.BIG MOTEX.BIG PSX.EXE
MayhemPmcPoseAudit --retail DATA.BIG MOTEX.BIG SLUS_009.63
```

## Verification

Native C++ scene regression and two Python audit regression tests pass. Both actual scene archives decoded every named model (86 prototype, 87 retail), and passed 2/4/8/16/32/60/67-instance tests with distinct and duplicate models. The 67-instance probes used regular wrestler selections for referees, not reconstructed REF. Pose audit verifies the revision default is non-bind and moves through its timeline, checks both FE clips with half-tick sampling and validates 29,670 gameplay pose checks in each revision. This does not certify native in-game visual parity, GUI presentation or actual playback FPS. No game asset bytes are included in the changes.
