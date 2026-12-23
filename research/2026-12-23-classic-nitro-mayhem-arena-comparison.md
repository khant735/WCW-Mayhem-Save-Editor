# 2026-12-23 — Classic Nitro and Mayhem arena geometry comparison

The user's observation that `nitrob.p3o` and `mayhemb.p3o` appear almost identical is supported by the original USA retail assets. These are **not byte-identical meshes**, and Mayhem is more than a simple texture replacement. The strongest evidence is the nearly identical floor footprint, the highly specific vertex reuse, and the exact low-detail entrance polygons with corresponding reskinned material names. The evidence supports a shared design/mesh lineage (likely a modified Classic Nitro design); the direction of derivation is not established by the final assets alone.

> **Raw prototype follow-up (23 December 2026):** [The supplied prototype MOTEX.BIG has now been analyzed directly](2026-12-23-prototype-nitro-mayhem-build-comparison.md). It confirms the derived H counts, proves B/Nitro models are unchanged, and identifies the exact Mayhem L slot permutation. The prototype-derived section below records the original investigation; the follow-up supersedes its earlier access limitation.

## Source and validation

The six original P3O members previously extracted from `MOTEX.BIG`, and the two PSH members freshly read from the retained original `DATA.BIG`, all match the SHA-256 values in the [USA retail BIGF member index](../resources/disc-index/bigf_members.csv). The parser follows the existing [native P3O decoder](../native-cpp/p3o_obj.hpp) (static/raw XYZ, 0x0163, paired face packets, /4 indices and native triangle/quad counts). The native C++ reader independently reproduced all six vertex, face, group and material counts; the standalone Python comparator checks directory, packet, index and extent bounds. No game archives, models or patches were edited.

## B, H and L components

Counts below are original polygon records (triangles plus quads), not triangulated GPU draw counts. The name “B” is retained because the native suffix expansion and exact runtime role still need proof.

| Component | Classic Nitro bytes | Mayhem bytes | Nitro vertices / faces | Mayhem vertices / faces | Shared XYZ records | Exactly matching polygon records |
|---|---:|---:|---:|---:|---:|---:|
| B | 5,329 | 2,009 | 93 / 86 | 39 / 32 | 34 | 3 |
| H | 32,493 | 35,517 | 429 / 262 | 495 / 290 | 156 | 49 |
| L | 10,877 | 12,013 | 171 / 84 | 192 / 99 | 142 | 54 |

| Model | Triangles | Quads | Untextured faces | Geometry groups | Named materials |
|---|---:|---:|---:|---:|---:|
| `nitrob.p3o` | 38 | 48 | 86 | 1 | 0 |
| `mayhemb.p3o` | 21 | 11 | 32 | 1 | 0 |
| `nitroh.p3o` | 20 | 242 | 0 | 2 | 7 |
| `mayhemh.p3o` | 52 | 238 | 0 | 10 | 9 |
| `nitrol.p3o` | 4 | 80 | 0 | 2 | 7 |
| `mayheml.p3o` | 2 | 97 | 14 | 3 | 7 |

![Colour-coded aggregate face comparison and B footprint overlap](images/arena-comparison-2026-12-23.png)

The chart is an aggregate diagnostic, not a new or reconstructed 3D game asset. A face key is the cyclic sequence of its exact signed XYZ corner positions, canonicalized over rotations and both winding directions. Multiset intersections preserve duplicate records. No scaling, translation, tolerances or approximate nearest-neighbour matching were used. “Nitro-only” and “Mayhem-only” mean unmatched exact face keys, not necessarily literal missing or added surface area; retessellation can change these counts dramatically. Shared UV keys additionally attach raw primary packet UV bytes to their corresponding XYZ corners. Numeric material IDs and alternate packet material names are counted separately; this is not a proof of native VRAM/CLUT bindings.

## B component: virtually the same footprint, different subdivisions

Both B meshes have **all vertices at Y = 0**, with signed raw ranges X −4236…4236, Z −1914…5120. Both have no material-name table entries and every face is an untextured PS1 polygon packet. This explains why no corresponding B PTL exists; it is not a missing texture file. Mayhem uses 58.1% fewer vertex records and 62.8% fewer original polygon records (32 vs 86). Of Mayhem's 39 records, 34 share coordinates with Nitro; 34 of its 37 distinct locations match. Only three complete polygon keys match (all three also have identical paired packet bytes), which indicates a changed subdivision rather than a straightforward copy.

Union raster masks of the planar XZ faces, sampled at a common bounding rectangle, give:

| Grid | Nitro covered samples | Mayhem covered samples | Intersection / union |
|---|---:|---:|---:|
| 1024 × 1024 | 617,909 | 617,023 | 99.856613% |
| 2048 × 2048 | 2,469,360 | 2,465,810 | 99.856238% |
| 4096 × 4096 | 9,872,209 | 9,858,008 | 99.856152% |

The Mayhem mask is contained in the Nitro mask at all three grid sizes. The estimate is approximate raster coverage (not exact polygon Boolean area or proof of collision). It supports a substantially simplified floor component with essentially the same footprint.

## H/L entrance geometry and material changes

All four H/L meshes share identical overall bounds X −1927…1927, Y 1…1661, Z 2036…5111, in raw model units. Mayhem H increases from 2 to 10 geometry groups and from 262 to 290 faces; Mayhem L increases from 2 to 3 groups and 84 to 99 faces. Exact-coordinate group multisets do not match as complete groups; this is regrouped/reworked geometry, not merely identical groups with renamed materials. No unchanged group transform is inferred.

- H: 49 identical polygon keys (22 with identical corner-associated UVs and 27 without); 213 Nitro-only and 241 Mayhem-only exact keys. Mayhem H uses nine material names, including `maymetal` (161 faces, alternate material-name candidate) and `wcwtext` (five faces).
- L: 54 of Nitro's 84 polygon records (64.29%) have matching positions and UV bytes in Mayhem. 30 Nitro-only and 45 Mayhem-only exact keys. All 54 shared textured faces have different material names; 10 retain both numeric material IDs. Mayhem L adds 14 untextured face records.
- H and L names support direct texture redesign. Among matched geometry+UV keys, the L material pairings are `ntgirder2l → maygirder2` (20), `ntgirder1l → maygirder1` (12), `ntentrancel → mayentrance` (10), `ntboilerplatel → mayboilerplate` (9), `ntlogo2l → maylogo2` (2), `ntlogo1l → maylogo1` (1). H matches similarly pair `ntgirder1 → maygirder1` (16), `ntboilerplate → mayboilerplate` (3), `ntlogo2 → maylogo2` (2) and `ntlogo1 → maylogo1` (1). These refer to the alternate-packet name mapping in the existing decoder, not an independently verified native palette/page link.
- Cross-detail exact face matches: Nitro H → Mayhem L, 34; Nitro L → Mayhem H, seven. B has zero intersections against the other's H/L components.

### Control against the other arena families

Compared Mayhem with all 16 other indexed B/H/L arena families, including the **New** Nitro `nnitro*` family. Classic Nitro is the clear outlier: Mayhem B matches Classic Nitro at 34 unique XYZ locations and three full polygon keys, vs at most 20 locations and one full polygon key in any other B. For Mayhem H all **15** other non-Classic-Nitro H models have zero shared XYZ positions and zero exact faces; Classic Nitro H has 156 and 49. For Mayhem L those controls have at most one shared XYZ location and zero exact faces; Classic Nitro L has 142 and 54. This rules out the ordinary reuse of generic arena components as the sole explanation for these unusually strong correspondences.

## PTL texture packages and PSH TitanTron animations

Raw H/L PTL packages were not retained in the accessible scratch or found in connected Drive in this pass. The retail archive index establishes the following distinct package SHA-256 values, sizes and entry counts from the original header. Model material names above establish specific correspondences but do not substitute for direct TIM payload/palette comparison.

| PTL | Bytes | Entries | SHA-256 |
|---|---:|---:|---|
| `nitroh.ptl` | 32,708 | 7 | `8b891345ceb474972aec8658210dbf916f05b18c9425175f6629775233393fc7` |
| `mayhemh.ptl` | 40,004 | 9 | `fbe4ed3746db7f1a8063ac1db194cf23b82f46ff64f5234e81927bfdcce883ba` |
| `nitrol.ptl` | 32,708 | 7 | `d32f7ea059454c381aefd8ed3676c61228ff665523ea6efb3f063fc4f5ce6f09` |
| `mayheml.ptl` | 32,708 | 7 | `74431833ab2efeb99a666e70c8a808d707d39feb411ef016db010dfa40b4be1c` |

PSH members were read in full from retail DATA.BIG. Both have ten SHPP image records, each 64 × 64 and compressed indexed mode 0xC1 (8-bit). The archive labels are 1.bm through 9.bm and `10  `. None of the ten complete encoded frame records match across the two animations. Nitro's PSH is 20,984 bytes; Mayhem's is 39,272 bytes. This confirms distinct encoded animations, not a renamed identical file; it does not determine the in-game frame schedule.

| Pair | Identical bytes at same offsets / larger file length | Percentage |
|---|---:|---:|
| B | 739 / 5,329 | 13.8675% |
| H | 9,081 / 35,517 | 25.5680% |
| L | 4,474 / 12,013 | 37.2430% |
| PSH | 291 / 39,272 | 0.7410% |

This strict positional byte metric penalizes shifted data and includes header/padding coincidences. It is not a measure of shape similarity. Full CRC32, MD5, SHA-256, frame record hashes and the control-family results are in [the aggregate JSON](arena-comparison-2026-12-23.json).

## Prototype evidence (partial, derived)

The previous preserved 22 December retail/prototype model audit includes exported Mayhem H geometry and decoded textures for both USA retail and the earlier disc. In that audit's identified prototype export, Mayhem H has 603 vertex records and 417 polygons versus 495 and 290 for retail. Comparing the prototype OBJ's position/face records directly with the raw retail P3O yields 479 shared XYZ records, 477 shared distinct positions and 272 identical polygon keys. The nine corresponding named decoded RGBA textures from the two previous exports (Mayhem logo1/logo2, girder1/girder2, entrance, boilerplate, metal, WCW text and animated jumbo placeholder) match pixel-for-pixel, despite their different slot order. This is a comparison of prior exports, not of the original prototype binary PTL/P3O members. It supports substantial reworking/simplification of the Mayhem high-detail geometry before retail, not a chronological proof that Nitro was authored first.

At the time of this initial pass the raw prototype members were not available. The [raw prototype MOTEX follow-up](2026-12-23-prototype-nitro-mayhem-build-comparison.md) now supplies direct B/H/L and prototype PTL evidence; the original retail Mayhem H PTL and prototype DATA.BIG remain unavailable.

## Reproduce

The [read-only comparator](../tools/compare_arena_assets.py) uses the previously verified static layout and emits aggregate JSON, without writing or exporting proprietary model/texture records.

```sh
python tools/compare_arena_assets.py --models /path/to/extracted/MOTEX --data /path/to/DATA.BIG --controls --floor-grid 1024 --floor-grid 2048 --floor-grid 4096 > arena-results.json
# Or load original archives directly to include TIM member hashes:
python tools/compare_arena_assets.py --motex /path/to/MOTEX.BIG --data /path/to/DATA.BIG --controls --floor-grid 4096 > arena-results.json
# Optional --prototype-h-obj /path/to/previous/prototype/asset.obj records derived H comparison.
cd tools && python -m unittest -v test_compare_arena_assets
```

Pillow is optional and required only for floor raster overlap; six synthetic tests pass (including reordered corners/material changes, retriangulated identical surfaces, byte denominator, bounds and TIM/SHPP directories). The comparator's real full-PTL branch awaits the original archive, not just metadata. For original discs, run the same comparator separately on each build. No original disc or game bytes are included in this research update.

See also [arena ring texture override/B-model loader research](2026-12-22-arena-ring-texture-links.md) and the existing README playable Mayhem arena V6 restoration. These results explain the visual resemblance and the shared design lineage, but do not imply that Mayhem's original native arena selection or B collision behaviour is completely understood.
