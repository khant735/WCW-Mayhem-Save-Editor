# 2026-12-31 — P3O material-name offsets and sparse static texture slots

## Original inputs and findings

Read-only comparison of the July 1999 prototype and USA retail original MOTEX.BIG files. Retail archive SHA-256: `64d7896c54cb6b1ef127b4620d503965644a65ec164986d43a9671c80af4c047`; prototype: `8644da52e841714b7953c700db919ffab39f088ee3100ce25b9f8c5e4b21ec7f`.

P3O 0x0163 has two observed header sizes (32 and 36 bytes). The final header word contains the count in its high byte and a 24-bit independent material-name directory offset. The paired polygon packet boundary is not necessarily that directory's start. Two original static models have intervening auxiliary records, identical in both revisions:

| Model | Packet boundary | Name directory | Gap | Textured faces | Named materials |
|---|---:|---:|---:|---:|---:|
| entrance.p3o | 0x54B4 | 0x54D8 | 36 bytes | 151 | 8 |
| bg_psx.p3o | 0xC284 | 0xC298 | 20 bytes | 438 | 5 |

The existing static OBJ/preview decoder assumed the packet boundary was the name directory. It read invalid or empty names. The legacy entrance model also uses sparse primary packet IDs; indexing the original nine-entry PTL directly selected the unused DELETE entry for 66 faces and left 85 faces without a texture. All eight alternate material names resolve uniquely against the original entrance.ptl.

| Raw face slot | Correct PTL texture | Faces |
|---:|---|---:|
| 0 | many2 | 66 |
| 30 | sidgirdr | 22 |
| 31 | topgrdr | 10 |
| 32 | entback | 8 |
| 33 | bplate | 40 |
| 34 | nitbplat | 2 |
| 36 | bannrdwn | 2 |
| 37 | nitro | 1 |

The BG model names resolve to GOarmP, GObackP, GOchestP, GOheadP and GOlegfoP. Its original numeric slots already correspond to the five correct PTL entries; this change repairs its material-name directory (and corroborates the bindings), rather than claiming a changed rendered texture. The static one-group Goldberg model is not the registered 19-group playable GO model.

## Implementation

- Respect the independent, bounded 24-bit name offset for 32- and 36-byte headers, including existing skeletal models. Retain the legacy zero-pointer fallback for non-skeletal external/synthetic models; reject malformed nonzero offsets.
- For non-skeletal models with an auxiliary gap and materials, bind raw primary packet slots to *unique* alternate-name PTL matches in a sparse preview/export slot array. Do not substitute a wrong texture for missing, duplicate or contradictory names. Preserve raw slot IDs, original per-corner UVs, winding, coordinates and original PTL data. Other models retain the existing numeric binding and arena ring texture overrides.
- The mounted-disc and external model texture loaders, scene/prop preview, shared CPU/Vulkan/OpenGL/Direct3D draw inputs and OBJ/MTL export use the bound slots. Explicit external raw-slot overrides are applied afterwards. No game-file changes; no claim of fixing the original game's renderer or physics.
- The read-only Python arena comparator also respects the header pointer. Synthetic tests cover both headers, zero-pointer legacy compatibility, malformed pointers, sparse and in-range misleading IDs, missing/duplicate names, conflict handling, CPU and shared GPU scene inputs, OBJ and unchanged normal numeric slots.

## Verification

A local native C++ read-only before/after audit of the original loose MOTEX archives decoded **228 retail** and **227 prototype** P3O entries, with zero decode failures in both revisions. All 455 per-model geometry/UV/raw-material-ID signatures matched the old decoder. Comparison used identical same-stem PTL selection in both passes, not a claim about prototype-specific LINKINFO. The sole change in mapped-face counts was entrance.p3o: 66 previously linked to DELETE, now 151 linked to their expected named PTL textures in each version. BG remains 438/438, with corrected names. Both exceptional models passed decoded-texture, software-render execution, shared GPU draw-stream material and in-memory OBJ/MTL checks. No raw model, texture, screenshot or exported game asset is included here.

Local C++ P3O/OBJ, layout, dotGrx, GPU scene, mipmap, PMC motion and external asset test executables passed; the native OBJ disc audit compiled. The Python comparator tests also passed. Use the native disc audit (`MayhemP3OObjAudit <disc>`) to inspect mapped-face counts for the two models. Windows CI and interactive backend/visual testing are separate from these local validations. This does not verify the exact native PS1 UV/CLUT behaviour or establish the original developmental purpose of either model.
