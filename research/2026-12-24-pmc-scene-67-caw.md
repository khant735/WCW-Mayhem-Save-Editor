# 2026-12-24 — 67-character scene and CAW template sources

## Capacity and controls

This extends the earlier [60-instance scene](2026-12-24-pmc-multi-wrestler-scene.md) without changing the native PMC/PMO decoder or GPU backends. Use **Scene (67)** with a skeletal primary model selected in MOTEX.BIG. All 66 additional slots share the 30 Hz scene clock and have independent model, mode, manual bank/record, response variant, position, yaw, visibility, prop attachment and root travel.

| Role | Slots | Default |
|---|---:|---|
| Primary | 1 | Selected MOTEX character |
| Opponent | 59 | Unused; optional original automatic first response |
| Commentary | 4 | Mean Gene Okerlund, Eric Bischoff, Jimmy Hart, Doug Dellinger |
| Referee | 3 | Reserved CAW REF template (unassembled / hidden) |
| Total | 67 | Independent desktop preview slots |

Support roles start hidden, idle, with root travel and prop attachment off. Users explicitly enable Visible or choose a different character. Auto-arrange gives each role non-overlapping preview grid positions; these are model-space placements, not native arena coordinates. Clear all hides the support-role defaults and clears the opponents. Fill opponents copies the chosen available model/settings to the opponent slots only; the position and yaw of each slot are retained. Fill roster does not modify any support role, and disables the implicit duplicate first opponent.

## Wrestler identity and roster fill

The roster filter uses the 56 PCH codes in both original DATA.BIG archives, excluding MG, DD, EB, JH, SO (commentary/manager/official roles); both Sting variants count as one wrestler. Goldberg GO/BG, Stevie Ray SY/SR, masked/unmasked Rey MR/RM, and Sting WS/ST share their canonical identities. Meng (ME) and Tokyo Magnum (TM) are hidden wrestler assets, while FU is a shared texture link rather than a new identity. Unknown CAW geometry variants and unidentified character models remain manual choices but are not automatically counted as real wrestlers.

The model choices are not consumed by assignment. The default unique fill excludes the primary and does not cycle when it runs out. Both actual archives produce 51 distinct opponent identities with Goldberg selected; the other eight slots stay unused. Include available CAWs adds the existing skeletal wireframe WF model (not a claim that its entire appearance is the GRID preset). Allow duplicates explicitly permits repeating eligible choices, allowing 59 populated opponent slots. The actual archive names are retained so users can manually choose either costume.

## Developer model identifications (user-confirmed)

| Model | Character | Category |
|---|---|---|
| `TA_psx.p3o` | Tom Angus | Developer |
| `nn_psx.p3o` | Nolan Nelson | Developer |

The user identified the TOM badge on the Tom Angus model. Both names are user-confirmed identifications. The requested future roster policy includes alternate costumes and hidden WCW wrestlers by default, with separate opt-in filters for jobbers, developers, CAWs and duplicate models. Developer models should remain manually selectable in every slot. These changes to application behavior are pending implementation and testing.

## Commentary model verification

Both original MOTEX archives contain these four skeletal meshes and eight same-stem PTL texture slots each.

| Model | Identity | Prototype vertices / faces | Retail vertices / faces |
|---|---|---:|---:|
| mg_psx.p3o | Mean Gene Okerlund | 363 / 504 | 363 / 508 |
| eb_psx.p3o | Eric Bischoff | 387 / 536 | 387 / 536 |
| jh_psx.p3o | Jimmy Hart | 354 / 503 | 354 / 507 |
| dd_psx.p3o | Doug Dellinger | 360 / 518 | 360 / 518 |

Playback uses the existing revision-specific FEIDLE2 prototype / FEIDLE1 retail idle on each support character unless the user selects another mode. Commentary slots are desktop preview roles, not simulated speech or game logic.

## CAW template status

Existing verified retail [preset dispatcher and selectors](caw-static-preset-trace.md) and [archive audit](caw-archive-audit-2026-12-21.md) are reused. The thirteen preset IDs are shown in the scene selector as explicitly unavailable assemblies (including NONE, which has no independent fixed appearance). The reserved REF key is not an archive filename and is not associated with RF, Ric Flair. Users may inspect source texture records by selecting **Preset sources (retail): [name]** in the CAW archive filter: the verified retail base package is included, together with exact scoped references from the decoded selector replay. The prototype filter only exposes identical decoded retail-equivalent records previously established by the archive audit. It does not assert equivalent native preset composition.

| Preset | Retail base | Native override pairs |
|---|---|---:|
| NONE | Current base | 0 |
| WASP | skin8.psh | 2 |
| BIONIC | skin9.psh | 2 |
| INVISIBLE | skin10.psh | 2 |
| GRID | skin11.psh | 2 |
| MAYHEM | skin1.psh | 5 |
| SAMURAI | skin1.psh | 5 |
| DEATH | skin1.psh | 5 |
| DIABLO | skin1.psh | 5 |
| HILLBILLY | skin1.psh | 4 |
| NUKE | skin1.psh | 5 |
| CICLOPE | skin1.psh | 4 |
| REF | skin1.psh | 5 |

There is no complete REF-named skeletal P3O in either original MOTEX archive. The earlier native static trace verifies base selector, 103 layer selectors, parameter overrides and short texture keys, not the final material/P3O composition or palette assignment. Prototype skin packages are absent. This pass had the original retail/prototype MOTEX, DATA and executable inputs but not loose original CAW archives (the previous audit records and generated metadata were available). Consequently no assembled template, including REF, is falsely rendered as another wrestler. Named templates cannot yet be enabled or selected as a primary model; the regular available full wireframe model remains usable. Remaining work is verified native composition, geometry family/material bindings, palettes, and the prototype dispatch. Source files and game assets are unchanged.

## Actual archive audit

Run the existing audit with the appropriate user-owned revision:

```sh
MayhemPmcSceneAudit prototype DATA.BIG MOTEX.BIG PSX.EXE
MayhemPmcSceneAudit retail DATA.BIG MOTEX.BIG SLUS_009.63
```

The real-asset audit decoded all 86 prototype / 87 retail named _psx assets, including 85 / 86 animated meshes and one static model per revision. Both revisions passed the existing 2/4/8/16/32/60 counts and new 67-character count in distinct/duplicate configurations. At 67, the four commentary slots use their real defaults and revision idle; the three referee slots use explicitly selected ordinary skeletal models for the stress test only. The primary BATSWNG and native FRHDHIT response/PMO remain synchronized as previously documented. The audit samples four ticks per configuration (including the final response tick), validates all indices, packs GPU geometry/textures and renders a 256x256 software preview for the two-character case.

| Revision | 67 distinct vertices / faces | Warm CPU ms | 67 duplicate vertices / faces | Warm CPU ms |
|---|---:|---:|---:|---:|
| Prototype | 24,018 / 34,132 | 12.67 | 24,174 / 34,965 | 5.26 |
| Retail | 24,003 / 34,383 | 12.79 | 24,174 / 35,099 | 5.69 |

Cold material processing was 64.88 / 64.65 ms (prototype / retail distinct case). Warm timings are three local CPU samples, not actual GPU presentation or a 4K/16K FPS measurement. Companion regression tests check role boundaries; default commentator and hidden REF IDs; unique actual-wrestler fill, primary and costume exclusion, optional available CAW and duplication; support-slot preservation; 67 merged geometries, materials and cache invalidation; scoped preset source filter, base inheritance and prototype gating. Windows build and hardware presentation are separate verification steps; native contact alignment and attachment limitations from the earlier work remain.
