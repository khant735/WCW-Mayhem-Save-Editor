# 2026-12-31 — Ring Colour Editor (preview)

The native USA retail and July prototype MOTEX.BIG originals were inspected read-only. The corresponding seven P3O files have identical bytes between the revisions. The editor identifies the source by its exact name, length and FNV-1a 64-bit fingerprint (layout guard, not a cryptographic provenance guarantee).

| Source | Vertices | Faces | Function |
| --- | ---: | ---: | --- |
| ring.p3o | 51 | 28 | Mat/apron, no corners or ropes |
| ringhigh.p3o | 153 | 112 | Higher-detail mat/apron, no corners or ropes |
| ringpsx.p3o | 240 | 181 | Legacy apron, untextured mat, four built-in posts/pads; no rope spans |
| tbuckle1–4.p3o (each) | 57 | 43 | Four position-authored native corner assemblies, each with three pads |

The retail/prototype MOTEX SHA-256 values are documented in the earlier [material-table audit](2026-12-31-p3o-material-table-offset.md). Original ring source bytes are not included in this repository or in tests.

## Editor design

Select an original ring model in MOTEX.BIG, then **Graphics / F9 > Ring Colour Editor**. Also supports the exact original models imported externally; for ring/ringhigh, import all four original tbuckle P3O files and their corresponding PTL files to display native corner textures. Unknown/changed geometry is not guessed or edited. Ringpsx contains its own corner meshes. A missing PTL can leave native material surfaces untextured.

The original asset is the default. Choosing a preset or a swatch creates a transient assembled preview. The original button restores the standalone model and its unchanged texture table. Selecting another asset closes the editor and restores default preview state; save a portable .ringcolours preset to reuse it on another ring. Closing the editor retains the current preview.

| Corner | Position | Side starting at corner |
|---|---|---|
| 1 | +X,+Z | 1 → 2 (+Z) |
| 2 | −X,+Z | 2 → 3 (−X) |
| 3 | −X,−Z | 3 → 4 (−Z) |
| 4 | +X,−Z | 4 → 1 (+X) |

All levels are top/middle/bottom. Every rope side spans two adjacent native pad anchors. Each rope is a small original procedural eight-sided cylinder preview, not a reconstruction of the game's runtime rope data. Twelve pad face groups are identified by bounded native corner/height ranges and expected counts: nine faces per legacy pad, nine per lower/middle separate native pad, ten per upper separate native pad. Connecting hardware and posts are excluded. The native textured pads retain their UVs and source texture detail/alpha via an independent RGB tint. The untextured legacy pads receive a flat RGB material. No mat, apron, unselected pad, or other original face is recoloured.

Twelve preset menu entries include original and native-pad preview, NWA/JCP inspired red/white/blue, 1989-inspired blue/white/yellow, early WCW blue/black/yellow (mixed, blue or yellow pads), 1995-inspired mixed pads, 1996-style yellow pads, 1998-inspired red pads and two custom white/red ropes with black pads. These are illustrative palette approximations based on dated photos and user research, not exact colour measurements or verified corner-by-corner layouts for every event. Native runtime ropes/colour assignments were not traced; default preview ropes are neutral black. Original game files and native raw/OBJ exports are unchanged; PNG renders reflect the active composition.

The editor uses 24 swatches with the Windows RGB picker, bulk rope/pad assignments, native pads reset, original reset and strict versioned portable .ringcolours files. The shared texture/model inputs feed software and GPU scene paths, including Vulkan, OpenGL and both Direct3D backends. Textured mode is selected automatically on a colour edit.

## Verification

The portable MayhemRingColoursTest exercises independent edits for all 24 components, untouched non-pad faces, unchanged geometry/UVs, native pad reset, all built-in presets, portable preset round trips, malformed preset rejection, alpha preservation, software image changes and shared GPU draw inputs. An optional read-only invocation against the original loose MOTEX archives checks all three ring variants per revision. The six actual model cases passed. The existing Windows modeless GUI smoke test additionally exercises all 24 individual button commands and reset on a synthetic layout with no game assets. Windows CI and physical GPU visual checks are separate from the portable tests.
