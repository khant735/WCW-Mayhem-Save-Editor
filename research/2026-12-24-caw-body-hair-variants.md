# 2026-12-24 — Selectable body and hair on composed CAW templates

This extends the previous [composed CAW preview](2026-12-24-caw-composed-previews.md)
and [native model selector](2026-12-24-caw-native-model-selector.md) research.
Templates select indexed appearance layers; they do not uniquely determine a body.
The original geometry and original texture sources are read from the mounted disc.

## Native evidence

Retail SLUS_009.63 routine 0x8003C6B0, parameter 3, applies the selected
preset; parameter 6 applies hair style. The existing native geometry table
(retail 0x8008AC80, prototype 0x8008F094) maps body and hair to 24 model slots:
Small (LU), Large (AT), Powerful (PO), and eight hairstyles. Bald and
close-shaven share the same physical mesh but use different head selectors.

The bounded retail MIPS trace was replayed for every preset and hairstyle
against both original CAW_PSX.BIG archives. It compares group layer state
before/after parameter 6 (no changes outside head/hair), follows the actual
head and hair compositor (0x80056A50), checks the output SHA-256, and
records only source keys, layer operations and CRC32 values in the generated
header. The palette remains the existing fixed-preset working CLUT. This is
not a full PS1 GPU or independent prototype appearance-dispatcher emulation.

| Selector | Style | Retail | Prototype retail-reference |
|---:|---|---|---|
| 0 | Bald | Verified | Identical replay |
| 1 | Close-shaven | Verified | Identical replay |
| 2 | Short hair | Verified | Identical replay |
| 3 | Flat top | Verified | Identical replay |
| 4 | Long hair | Verified | Identical replay |
| 5 | Mohawk | Verified | Unavailable |
| 6 | Ponytail | Verified | Identical replay |
| 7 | Afro | Verified | Identical replay |

For every preset the retail Mohawk hair plane is `heads.psh/hg17`,
32 x 64, CRC32 D41F2BE5. The prototype key `hg17` instead decodes
to 64 x 96, CRC32 5E6767A8. Its dimensions do not match the hair PTL
slot; the viewer will not stretch, substitute or claim a verified native
prototype Mohawk. Other seven styles have identical final indexed planes
in the retail-reference replay on prototype assets.

## Viewer

- Open MOTEX.BIG > Create a Wrestler > Composed CAW templates; expand a
  preset and select a body/hairstyle. The original large/bald preview
  remains the default ID (e.g. `caw:ref`).
- Character scene: select any composed preset for any of 66 additional
  slots. CAW body and Hair are independent per slot; Apply slot or Save
  scene commits the selection. Fill opponents copies the selected variant.
  Primary CAW body/Hair also select the primary preview variant.
- Existing non-CAW characters, optional roster filters, animation modes,
  props and renderer controls are unchanged. Fill roster still includes
  CAWs only when explicitly enabled, with one default appearance per preset.
- Variant keys (e.g. `caw:ref@0-2`) keep mesh, pose, and texture cache
  identities separate; original archive extraction remains unchanged.
  The tree lists only available variants and the dialog labels unsupported
  hairstyles unavailable. No asset data or replacement texture is committed.
- The ten-material base geometry and eleven-material hair geometry both
  validate original UV/material indices against the shared AT_psx.ptl,
  including the separate 32 x 64 hair slot.

## Verification

Original-file tests passed 12 x 3 x 8 = 288 retail configurations and
12 x 3 x 7 = 252 matching prototype-reference configurations. All checked
the native replay CRCs, prototype pixel equality, and original P3O face/UV
material slot dimensions. Prototype Mohawk is rejected for all 12 presets.
The scene audit assembled a textured, animated 67-character scene of
67 distinct CAW variant IDs in each revision and passed the existing
2/4/8/16/32/60/67 mixed and duplicate scene cases with synchronized PMC
and weapon playback. These exercise CPU pose and render-scene preparation,
not an interactive Windows GPU visual test or a new PS1 match mode.

Reproduce locally with the supplied original archive/executable files:

```sh
python tools/generate_caw_hair.py SLUS_009.63 FLUFF.OVR retail-CAW_PSX.BIG prototype-CAW_PSX.BIG native-cpp/caw_hair_recipes.hpp
MayhemCawCompositionTest retail-CAW_PSX.BIG prototype-CAW_PSX.BIG retail-MOTEX.BIG prototype-MOTEX.BIG
MayhemPmcSceneAudit retail DATA.BIG MOTEX.BIG SLUS_009.63 CAW_PSX.BIG
MayhemPmcSceneAudit prototype DATA.BIG MOTEX.BIG PSX.EXE CAW_PSX.BIG
```

Hair colour, arbitrary custom CAW layers, native prototype Mohawk mapping,
and exact on-console animation appearance remain future research.
