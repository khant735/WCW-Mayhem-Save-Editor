# 2026-12-23 — Raw prototype MOTEX.BIG: Classic Nitro and Mayhem development comparison

Follow-up to the [retail arena geometry comparison](2026-12-23-classic-nitro-mayhem-arena-comparison.md). The user supplied the original prototype MOTEX.BIG, allowing raw prototype-vs-retail model comparisons and direct inspection of the prototype texture packages. The earlier derived Mayhem H OBJ finding is now confirmed directly from original model bytes.

## Provenance and archive scope

The supplied prototype archive is BIGF, 13,305,573 bytes, 452 directory entries, CRC32 `ca687aa7`, MD5 `f9f39beb6756ec3b37cd39c50fbcefce`, SHA-256 `8644da52e841714b7953c700db919ffab39f088ee3100ce25b9f8c5e4b21ec7f`. Compared to the [retail member index](../resources/disc-index/bigf_members.csv), all 452 names occur in retail (454 members total), 368 have identical SHA-256, 84 differ, and two members appear only in the retail index (`mr_psx.p3o` and `mr_psx.ptl`). Case-folded names are unique for these archives/indexes. All six original retail model samples were independently SHA-256 checked against the retail index. Raw retail MOTEX.BIG itself was not available; the four retail PTL hashes are from the verified member index and retail Mayhem H pixels are from the preserved native PNG export.

## Retail-exclusive character assets

The user confirmed that `mr_psx.p3o` is the Masked Rey Mysterio character model and `mr_psx.ptl` is its associated texture package. Both are absent from the supplied prototype MOTEX.BIG directory and present in the retail member index. These are late-development character asset additions, consistent with the previously observed missing or incorrect masked appearance in the prototype. This establishes the addition of the dedicated assets between the two snapshots, not the date of implementation of the character code or unlock logic.

## Model comparison across versions

| Asset | Prototype offset | Prototype bytes | Retail bytes | Prototype vertices / faces | Retail vertices / faces | Identity |
|---|---:|---:|---:|---:|---:|---|
| `nitrob.p3o` | `0xC5DD08` | 5,329 | 5,329 | 93 / 86 | 93 / 86 | Exact bytes |
| `nitroh.p3o` | `0xA42908` | 32,493 | 32,493 | 429 / 262 | 429 / 262 | Exact bytes |
| `nitrol.p3o` | `0xA4A7F8` | 10,877 | 10,877 | 171 / 84 | 171 / 84 | Exact bytes |
| `mayhemb.p3o` | `0xC5D528` | 2,009 | 2,009 | 39 / 32 | 39 / 32 | Exact bytes |
| `mayhemh.p3o` | `0x9EA5D0` | 50,557 | 35,517 | 603 / 417 | 495 / 290 | Reworked |
| `mayheml.p3o` | `0x9F6B50` | 12,013 | 12,013 | 192 / 99 | 192 / 99 | 66 primary slot bytes differ |

All six prototype/retail pairs use the same static 0x0163 layout and are decoded using the established read-only parser, with bounded directory/packet checks. Full hashes, counts, UV/material correspondences and 17-family controls are included in [aggregate comparison JSON](arena-build-comparison-2026-12-23.json).

![Prototype to retail polygon reduction and Classic Nitro geometry correspondence](images/arena-build-comparison-2026-12-23.png)

### Mayhem H was simplified before retail

- 603 → 495 vertices (108 fewer, 17.9% reduction); 417 → 290 original polygons (127 fewer, 30.46% reduction).
- 54 triangles and 363 quads → 52 triangles and 238 quads. Ten geometry groups and nine named materials remain in both.
- 479 vertex records have exactly shared XYZ (477 unique positions); 4 complete geometry-group coordinate multisets match.
- 272 of 290 retail polygon keys match prototype geometry exactly. Of those, 268 retain corner-associated UV coordinates and the alternate-packet material name; 203 retain both numeric IDs as well. Four exact geometric face keys lack an exact UV match.
- There are 145 prototype-only and 18 retail-only exact face keys; these counts include possible retessellation and do not establish physical removal/addition of whole surfaces.
- The most substantial reductions by alternate material name are `maymetal` 223 → 161 polygons, `maygirder1` 70 → 29, `maygirder2` 24 → 12, and `maylogo2` 25 → 15. `mayentrance` remains at 48, `wcwtext` at 5, and the animated jumbo material at 2.

H CRC32 prototype `cf36b616`, retail `f2f51153`; MD5 prototype `49b8ddd1f16465511a1c626754716a8a`, retail `14a305e9bd934e96e36f9ac2f1dca6ec`. Strict same-offset byte equality is 10,279/50,557 (20.3315%), not a geometric similarity measure.

### Mayhem L: exactly 66 changed bytes, no geometry changes

Both builds retain all 192 vertex records, 99 polygon keys, three complete group-coordinate multisets, and the same 85 textured + 14 untextured face records. Every textured face retains its exact corner UVs and alternate material name; all 14 untextured faces also retain identical paired packet bytes. Both files are 12,013 bytes; 11,947/12,013 (99.4506%) of bytes match at the same offset. All 66 mismatches are one byte at primary textured packet +8, representing these slot substitutions:

| Alternate material name | Prototype primary ID | Retail primary ID | Faces affected |
|---|---:|---:|---:|
| `maygirder2` | 2 | 3 | 30 |
| `mayboilerplate` | 3 | 2 | 22 |
| `Anim_jumbo_may` | 4 | 5 | 2 |
| `mayentrance` | 5 | 4 | 12 |

The other 19 textured faces retain both IDs. The comparison validates the complete byte-difference set against decoded packet starts, not only the count. No vertex, polygon index, alternate packet, UV, or material-name bytes changed. L CRC32 prototype `55492683`, retail `2cabab80`; MD5 prototype `50c1b5dd46b1c64e355115a2f39bcac6`, retail `f13f24d5c036532cc90212b433612230`.

## Prototype versus retail relationship to Classic Nitro

| Model component | Prototype shared exact faces (Nitro ↔ Mayhem) | Retail shared exact faces | Prototype shared XYZ records | Retail shared XYZ records |
|---|---:|---:|---:|---:|
| B | 3 | 3 | 34 | 34 |
| H | 91 | 49 | 215 | 156 |
| L | 54 | 54 | 142 | 142 |

In prototype H, 38 of 91 shared geometry keys also share corner UVs; in retail H, 22 of 49 do. In both versions, all 54 shared L polygon keys retain matching UVs with distinct Nitro/Mayhem material names. The B footprint raster overlap remains 99.856152% at 4096 × 4096 because both B files are byte-identical across builds. As in retail, among the 15 other non-Classic-Nitro controls all H comparisons share zero exact XYZ positions/faces; L controls share at most one position and no exact faces. For B the next-best control has 20 shared distinct positions and at most one shared face. This corroborates a specific relationship rather than merely a generic arena layout.

The Classic Nitro supplementary `nitro.p3o`, `nitro.ptl`, `nitrofx.p3o` and `nitrofx.ptl` also match the retail member index by SHA-256. Classic Nitro's inspected model and texture resources were already stable at the supplied prototype snapshot, while Mayhem H was still more complex and more directly shared Classic Nitro's polygon geometry. Mayhem B and L geometry were already settled. This strongly supports Classic Nitro as a likely basis for the Mayhem stage, followed by Mayhem-specific retexturing and H geometry optimization. **It does not establish that Nitro was authored first**: both assets already coexist in the supplied prototype, and either may descend from a common source. The archive alone contains no reliable creation chronology for individual assets.

## Texture package comparison

| Package | Prototype offset | Bytes (both builds) | Entries | Retail identity |
|---|---:|---:|---:|---|
| `nitroh.ptl` | `0x40F900` | 32,708 | 7 | Identical SHA-256 |
| `nitrol.ptl` | `0x4178C8` | 32,708 | 7 | Identical SHA-256 |
| `mayhemh.ptl` | `0x3B15F0` | 40,004 | 9 | Different SHA-256 |
| `mayheml.ptl` | `0x3BB238` | 32,708 | 7 | Identical SHA-256 |

Prototype `mayhemh.ptl` SHA-256 `2a7625ca1f7dda6f265e59a8d4ddfe98091185aea817536f1e4b66382a968df0`; retail index `fbe4ed3746db7f1a8063ac1db194cf23b82f46ff64f5234e81927bfdcce883ba`. All nine prototype H TIMs decoded directly from the raw archive match the previous retail native export's corresponding RGBA pixels exactly (including alpha); however, four slots were reordered:

| Name | Prototype H slot | Retail H export slot |
|---|---:|---:|
| `maygirder2` | 2 | 3 |
| `mayboilerplate` | 3 | 2 |
| `Anim_jumbo_may` | 4 | 5 |
| `mayentrance` | 5 | 4 |

Other H slots 0, 1, 6, 7 and 8 retain their names/positions. This is the same permutation that accounts for every changed byte of the L P3O. Retail H raw TIM/CLUT/index-plane equality and any other PTL directory metadata changes cannot be asserted without its original package. Decoded image equality alone does not prove original palette or index bytes were equal.

### New evidence about native texture mapping

Both versions' Mayhem L primary slot values map to their corresponding **H** package name order for all 85 textured faces (prototype H raw directory, retail H export order). They agree with the same-name **L** package directory for only 53/85 prototype faces and 19/85 retail faces. The L PTL is byte-identical across builds, and the high/low prototype Mayhem PTLs share all seven L TIM payloads exactly, despite different directory order. This is evidence that the primary ID namespace is aligned to the H package sequence, or a reordered equivalent, even on the L model. It is not proof of which PTL is actually loaded at runtime. Keep the alternate name table as an independent reference and trace the native model loader/link registry before altering the viewer's L material binding.

### Direct prototype Classic Nitro ↔ Mayhem TIM comparison

All 30 TIM entries across the four target packages are 8-bit indexed (flag 0x9), with one 256-entry RGB555/STP CLUT. Six semantic Nitro/Mayhem stage texture pairs have different TIM bytes, palettes, index planes and decoded pixels in both detail variants. The seventh H pair, `Anim_jumbo_nit` ↔ `Anim_jumbo_may`, has **the same entire TIM payload** (including palette and index plane), despite the different material names. The corresponding Nitro L placeholder differs from the Mayhem L placeholder. This compares static placeholder TIMs, not the animated PSH frames from DATA.BIG.

| Corresponding H TIM | Identical RGBA pixel positions (out of 4096) |
|---|---:|
| Logo 1 | 6 |
| Logo 2 | 2 |
| Girder 1 | 380 |
| Girder 2 | 177 |
| Boilerplate | 443 |
| Entrance | 70 |
| Animated jumbo placeholder | 4,096 |

A matching-pixel count measures exact decoded pixels at corresponding positions; it is not a perceptual similarity metric. Within Classic Nitro, six of seven H/L TIM records match exactly; within Mayhem, all seven L TIMs match H. Direct prototype DATA.BIG was not supplied, so the animated PSH comparison remains retail-only.

## Reproduce and validate

- [Original comparator](../tools/compare_arena_assets.py) for the within-build B/H/L geometry, PTL payload hashes and 17-family controls.
- [Cross-build comparator](../tools/compare_arena_builds.py) for raw prototype, retail-index verification, raw model differences, material slot proof, TIM decoding and aggregate comparisons. Optional raw retail MOTEX argument enables direct H package comparisons once available.
- [New tests](../tools/test_compare_arena_builds.py) plus [previous tests](../tools/test_compare_arena_assets.py): ten passing in total.

```sh
python tools/compare_arena_assets.py --motex /path/to/prototype/MOTEX.BIG --controls --floor-grid 4096 > prototype-result.json
python tools/compare_arena_builds.py --prototype /path/to/prototype/MOTEX.BIG --retail-index resources/disc-index/bigf_members.csv --retail-models /path/to/extracted/retail/MOTEX --retail-h-pngs /path/to/previous/retail/MayhemH/export > build-results.json
# Alternatively supply --retail-motex /path/to/retail/MOTEX.BIG instead of --retail-models.
cd tools && python -m unittest -v test_compare_arena_assets test_compare_arena_builds
```

The published chart and JSON contain only aggregate analysis, metadata and hashes, not original model vertices/texture payloads or newly reconstructed assets. Original game files, existing patches and renderer code are unmodified.
