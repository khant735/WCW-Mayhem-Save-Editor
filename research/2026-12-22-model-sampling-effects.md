# 2026-12-22 — P3O preview texture sampling and experimental colour wash

The existing native viewer's filtering selector previously resampled the completed
512×512 software-rendered image instead of filtering the PTL materials. The
selector now operates on the interpolated, native pixel UV per triangle sample:

- Nearest neighbour uses the existing floor-and-wrap lookup.
- Bilinear interpolates four neighbouring texels.
- Bicubic uses a 4×4 Catmull–Rom kernel.
- Filtered transparency uses premultiplied colour and a 50% cutout threshold.
  Nearest retains the original nonzero-alpha cutout. The original TIM and
  decoded texture are not changed. Filtering the model no longer also applies
  the bitmap scaling filter; 2D texture and sprite preview behaviour is unchanged.

The three existing model modes and navigation are retained. For structurally
identified skeletal P3O models in Textured model mode, a separate effect selector
offers None or Colour wash (experimental). This independent preview tint cycles
smoothly over four seconds, refreshed at 10 Hz, with no modifications to the
source texture or model. Selecting another asset or render mode resets it.
OBJ exports remain based on the original decoded materials.

## Original electrocution effect research

A case-insensitive literal-name scan over the supplied WCW-Mayhem-USA-PSXRecomp-
Code-Research.zip textual disassembly, generated C, symbol lists and analysis
files found no matches for taser/tazer, electrocution, electric, shock, rainbow,
LoadClut, LoadImage or SetRGB0/1. This is only a name scan, not a completed
data-flow trace; the generated code is largely address-labelled. No conclusion
about whether the game's effect uses CLUT updates, draw-packet modulation,
additional polygons or another mechanism can be drawn from that result.
The colour wash is not a verified reproduction of the original game effect.

## Verification and outstanding work

All six portable C++ regression executables (asset smoke, CAW audit, palette,
P3O layout, dotGrx and OBJ) built with g++ C++20 and exited successfully.
Additional tests cover UV interpolation, wrapping, alpha preservation, effect
phase, background and untextured-mode isolation. The Win32 UI still requires
the Windows build and interactive confirmation. Rendering remains the existing
CPU path; direct Vulkan, mipmaps, trilinear/anisotropic sampling and PMC
animation playback are not implemented by this change.
