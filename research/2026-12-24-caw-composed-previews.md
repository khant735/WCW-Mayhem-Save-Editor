# CAW composed preset previews — 2026-12-24

This implements the next step from [native CAW geometry and working palettes](2026-12-24-caw-native-model-selector.md) and supersedes the unavailable-template status in earlier dated reports. No game files are changed or added to the repository.

## Native indexed replay

The bounded MIPS tracer in `tools/trace_caw_compositor.py` replays retail
preset dispatch at 0x8003C6B0 and material composition at 0x80056A50.
It uses the exact retail SLUS_009.63 and FLUFF.OVR hash gates of the
existing selector research. It hooks only archive I/O, logging, format
construction and RefPack decoding to supply original local archive data.
The actual group/layer control flow, index-plane operations and active
palette selection execute from the user's original executable in the
bounded tracer. GPU upload is intentionally disabled. Original asset
records remain unchanged and no texture output is emitted by the script.

The 12 fixed presets all select ten body material planes and no hair
plane. NONE is inherited state, not a fixed appearance. The executed
operations for these fixed selections are:

- first layer initializes the group buffer from the skin package or the
  group directory fallback (0x80056BE4);
- 0x800564F4 copies source indices other than 1 into the destination;
- 0x8005666C clears a selected range of rows to index 1 before overlay.
  REF's clear-row ranges are empty; other fixed presets may have nonempty
  ranges. Index 0 is not the skip value.
- Other branches for custom user combinations, including masked
  intersection, mirroring and restoration, are not guessed or enabled.

The metadata-only generator `tools/generate_caw_composition.py` rejects
traces outside the supported operations and translates the observed
source order, clear-row ranges, dimensions and output CRC32 values into
`native-cpp/caw_composition_recipes.hpp`. The native viewer reads every
texture from the mounted original CAW_PSX.BIG, composes indexed planes
and checks each result against the replay CRC before showing it.

## Palette correction

The palette setter is retail 0x8003D9AC and prototype 0x80041124.
Both add 1 to the zero-based skin palette selector before indexing the
seven-pointer table (retail 0x8009EA50, prototype 0x800A2430).
For all 12 fixed retail dispatches selected in the bounded fresh record,
selector 0 therefore means **working palette 1**, not palette 0.
The tracer now executes the native retail palette setter using synthetic
palette pointer addresses to measure the active table entry. Palette 0
contains zero for all skin colour words 2–33 and is the base palette used
to build the six skin-colour working CLUTs. A software REF render using
palette 0 was visibly missing its head and bare arms; using the verified
palette 1 restores visible skin and the original blue referee shirt and
black trousers. The regression test checks that the REF head plane has
no fully transparent pixels. No missing skin pixels are painted in.

## Verified presets and material binding

All 12 original retail recipes were also replayed against prototype
CAW_PSX.BIG, which uses group directory records instead of separate
skin packages. **All 120 final indexed planes and the selected working
CLUT match retail byte-for-byte**. The prototype is labelled a
*retail-reference composition*, not independently verified native preset
dispatch.

| Preset | Body groups | Source loads (retail) | Native overlays |
|---|---:|---:|---:|
| WASP | 10 | 14 | 4 |
| BIONIC | 10 | 14 | 4 |
| INVISIBLE | 10 | 14 | 4 |
| GRID | 10 | 14 | 4 |
| MAYHEM | 10 | 16 | 6 |
| SAMURAI | 10 | 24 | 14 |
| DEATH | 10 | 24 | 14 |
| DIABLO | 10 | 24 | 14 |
| HILLBILLY | 10 | 19 | 9 |
| NUKE | 10 | 23 | 13 |
| CICLOPE | 10 | 20 | 10 |
| REF | 10 | 21 | 11 |

For all three base family meshes in both MOTEX revisions, every textured
face's primary packet PTL slot and alternate material-table index agree
on the same named group. Shared AT_psx.ptl slots are:

| Slot | Material | Dimensions |
|---:|---|---|
| 0 | CW_armdl | 32 × 128 |
| 1 | CW_armul | 32 × 128 |
| 2 | CW_boot1 | 64 × 64 |
| 3 | CW_armdr | 32 × 128 |
| 4 | CW_armur | 32 × 128 |
| 5 | CW_legb1 | 64 × 128 |
| 6 | CW_legf1 | 64 × 128 |
| 7 | CW_head1 | 64 × 96 |
| 8 | CW_chest1 | 64 × 64 |
| 9 | CW_back1 | 64 × 64 |
| 10 | cw_hair | 32 × 64 (not used by the base meshes) |

The renderer uses these original model faces and UVs, not new geometry.
Fixed preset dispatch does not fix a body size; the desktop preview
deliberately defaults to original Large / bald AT_psx.p3o for all twelve.
All three base geometries passed independent material binding tests.
An individual body/hair selector for the composed previews remains future
work. The existing source models remain accessible.

## Usage

1. Open a user-owned audited retail or July prototype disc in the viewer.
2. Select MOTEX.BIG → Create a Wrestler → Composed CAW templates (virtual
   previews), then choose a fixed preset. It is now a primary character
   with the usual revision-specific FE idle and manual animation controls.
3. In Scene (67), choose any composed template for any additional slot.
   For the three referee slots select REF and check **Visible** (support
   slots remain hidden by default). Existing referee slot default IDs
   remain `caw:ref`.
4. Fill roster includes actual wrestlers by default. Enable **Include
   available CAWs** to include the composed characters and the existing
   wireframe CAW. Duplicates, developers and jobbers remain separate.

Virtual preview nodes are separate from the actual resource tree; raw
and OBJ exports are disabled for them so they cannot be mistaken for
disc files. Original P3O/PTL exports remain unchanged, and software
reference PNG preview export is available. Unsupported or changed
archives do not display recipes whose exact data cannot be verified.
INVISIBLE is a texture preview, not an emulation of game-specific
invisibility logic.

## Verification

`MayhemCawCompositionTest` verifies overlay and row-clear semantics,
invalid extents, fixed preset IDs and recipe metadata without commercial
game data. With original local files it checks 120 planes per revision,
resulting RGB555/STP pixels, all three body-family bindings per preset
and revision, REF skin visibility and unknown-archive rejection:

```sh
MayhemCawCompositionTest retail-CAW_PSX.BIG prototype-CAW_PSX.BIG retail-MOTEX.BIG prototype-MOTEX.BIG
MayhemPmcSceneAudit retail DATA.BIG MOTEX.BIG SLUS_009.63 CAW_PSX.BIG
MayhemPmcSceneAudit prototype DATA.BIG MOTEX.BIG PSX.EXE CAW_PSX.BIG
```

Both original revisions passed 2/4/8/16/32/60/67 character audit cases
with native weapons and response playback; the 67 case used actual REF
in all three referee slots plus the existing four commentary defaults.
The CPU render was inspected for REF after correcting the palette offset.
Native PS1 visual comparison, hardware presentation and independent
prototype selector tracing remain outstanding. These are editor previews,
not added playable match characters or a 67-player PS1 game mode.

Reproduce the recipes (repeat for N=1..12 in both revisions, using the
same retail executable and overlay):

```sh
python tools/trace_caw_compositor.py SLUS_009.63 FLUFF.OVR retail-CAW_PSX.BIG --preset N > traces/caw-retail-N.json
python tools/trace_caw_compositor.py SLUS_009.63 FLUFF.OVR prototype-CAW_PSX.BIG --preset N > traces/caw-prototype-N.json
python tools/generate_caw_composition.py traces native-cpp/caw_composition_recipes.hpp
```
