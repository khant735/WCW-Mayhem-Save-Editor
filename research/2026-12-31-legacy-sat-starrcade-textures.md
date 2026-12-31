# Legacy Saturday Night and Starrcade texture audit — 2026-12-31

Read-only inspection of the original private Drive MOTEX.BIG archives, USA retail SHA-256 `64d7896c54cb6b1ef127b4620d503965644a65ec164986d43a9671c80af4c047` and July prototype SHA-256 `8644da52e841714b7953c700db919ffab39f088ee3100ce25b9f8c5e4b21ec7f`, using the same P3O and TIM decoders as Build 191.

The two meshes are byte-identical between revisions:

| Model | Bytes | SHA-256 | Vertices | Faces | Material table offset |
|---|---:|---|---:|---:|---:|
| sat.p3o | 12109 | 8f92bd3b188d2a148152ae4d9359a2152c0718836718767204e15e3224f06534 | 126 | 84 | 11948 |
| starrcade.p3o | 9381 | 20e5c6f26d3b882c1a3d956604e2bdee924ca6cd0b209975feb11d5a4ac6ae58 | 120 | 61 | 9252 |

The offsets equal the end of the paired polygon packet streams, not the auxiliary-tail layout corrected in Build 190. Every face uses a textured packet, and all alternate IDs index valid material names. UV bounds start at (0,0) for each group:

| Model | Primary slot | Alternate ID | Material | Faces | Max UV |
|---|---:|---:|---|---:|---|
| sat | 0 | 0 | walkway | 26 | 62,62 |
| sat | 1 | 8 | topdoor | 2 | 62,62 |
| sat | 2 | 2 | doorleft | 1 | 62,62 |
| sat | 3 | 3 | logo | 4 | 62,62 |
| sat | 4 | 4 | panel | 22 | 62,62 |
| sat | 5 | 6 | striplft | 4 | 62,30 |
| sat | 6 | 7 | striprgt | 4 | 62,30 |
| sat | 7 | 5 | side | 16 | 30,62 |
| sat | 8 | 9 | toplite | 4 | 62,14 |
| sat | 9 | 1 | doorigt | 1 | 62,62 |
| starrcade | 0 | 5 | ST_topleft_psx | 2 | 62,62 |
| starrcade | 1 | 6 | ST_topright_psx | 2 | 62,62 |
| starrcade | 2 | 1 | ST_botleft_psx | 2 | 62,62 |
| starrcade | 3 | 2 | ST_botright_psx | 2 | 62,62 |
| starrcade | 4 | 7 | ST_wood_psx | 34 | 14,62 |
| starrcade | 5 | 4 | ST_sidelite_psx | 6 | 14,62 |
| starrcade | 6 | 0 | ST_walk_psx | 12 | 62,62 |
| starrcade | 7 | 3 | ST_logo_psx | 1 | 62,62 |

All 226 retail and 225 prototype PTL directories were scanned. Neither sat.ptl nor starrcade.ptl exists; no loose top-level TIM exists in MOTEX. Of sat's ten names, only generic logo occurs, in unrelated suprbrwh.ptl. Of starrcade's eight names, only ST_walk_psx occurs, in starcade.ptl and starcadh.ptl. These two 64x64 indexed 8-bit TIMs with CLUT (flags 9) differ in full TIM SHA-256: 563a31dc18a121bb46249a9e56bbb3a930c527c730501b07928ee857097fba67 and 04f5ea0ad83803ae8dba4fca8d353d71a61eb90353f48ccfa77adbbf80664760 respectively, identical across revisions for each package. Their names alone cannot establish the older model's original texture. No automatic alias is safe.

Related models and matching-basename package checks in both revisions:

| Model | Available PTL faces | Unresolved textured | Native untextured |
|---|---:|---:|---:|
| saturdah | 112 | 0 | 0 |
| saturdal | 86 | 0 | 0 |
| saturday | 102 | 0 | 0 |
| saturdfx | 18 | 0 | 0 |
| sat | 0 | 84 | 0 |
| saturdab | 0 | 0 | 92 |
| starcadh | 103 | 0 | 0 |
| starcadl | 89 | 0 | 0 |
| starcade | 87 | 0 | 0 |
| starcafx | 18 | 0 | 0 |
| starrcade | 0 | 61 | 0 |
| starcadb | 0 | 0 | 84 |

The H/L Saturday packages and saturday each have eight indexed 8-bit TIMs, seven 64x64 and one 32x128; the H/L Starrcade packages and starcade each have five 64x64 indexed 8-bit TIMs. They have their own verified numeric slot ordering. Using those libraries wholesale for the legacy models would bind disparate material layouts and omit slots.

Build 191 first uses a registered nonzero-texture-count PTL link from FILESYS.BIG/linkinfo.pln; failing that, it searches for a matching basename in MOTEX. The loose Drive copies of both MOTEX archives were available, but FILESYS.BIG/linkinfo.pln was not present in the inspected Drive folders or Library search. Therefore the actual native registry entries and runtime usage are not established. The models are candidate leftover variants, not proven unused or definitively missing from every disc archive. No exact original full texture set is recoverable from the inspected MOTEX files alone.

## Verified viewer correction

Previously the preview showed only linked-face counts and OBJ MTL comments labelled every missing image as intentionally untextured. They now distinguish linked faces, unresolved textured faces, and native untextured faces. No decoder, PTL binding, texture slot, UV, preview raster, or raw asset is altered; MTL changes are comments only. Coverage tests cover fully missing, fully mapped, and mixed cases. Read-only same-basename audit of all 455 P3O entries (228 retail, 227 prototype) matched Build 191's mapped-face count for every model; native registry overrides were not audited. No synthetic replacement textures or game assets are bundled.
