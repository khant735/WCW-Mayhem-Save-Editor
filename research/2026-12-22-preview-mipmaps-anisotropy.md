# 2026-12-22 — Model mipmaps and anisotropic filtering

The 3D preview supplies independent texture, mip and anisotropy controls in
Vulkan Direct, OpenGL Direct, DirectX 11 Direct, DirectX 12 Direct and the CPU
reference renderer. The display filter (the second 512x512-to-window
presentation pass) is unchanged.

- Texture filtering: nearest, bilinear, bicubic.
- Mipmaps: Off (default), Nearest level, Blend levels. Bilinear plus Blend
  levels is trilinear filtering; bicubic/nearest can also blend mip levels.
- Anisotropic: Off (1x), 2x, 4x, 8x, 16x. The selected number is a maximum
  number of major-axis samples, not a forced number for every fragment.
  The controls are independent; anisotropy with mipmaps off samples the base
  level only. Mip level selection is recommended for distant/oblique surfaces.

## Implementation

The original decoded PTL/TIM image is retained as level zero. Additional
ceil-halved sizes are area-box reduced to 1x1, in premultiplied alpha to avoid
bleeding invisible RGB into visible texels. Odd dimensions cover the entire
source. Levels are generated lazily and cached for the selected model; changes
in model/PTL selection invalidate the cache. Nothing is written back to the
disc, archive, texture or OBJ export.

GPU storage retains PTL slot identity. Each material includes the base offset,
width, height and level count. Lower levels are packed sequentially in the same
storage buffer; all shader backends calculate the level offsets identically.
The existing 16-byte option block packs the mip mode and anisotropy cap.
No new API-specific descriptor layout is required.

The GPU fragment programs evaluate the pixel's UV derivatives before any
material/alpha branch; the software reference calculates analytic UV
gradients once per triangle. Singular values of the UV Jacobian estimate the
major/minor footprint axes. Sample count is bounded by the anisotropy cap.
The residual footprint selects log2 LOD; samples are taken along the major
direction, with nearest or blended mip levels. This is **shader-based
anisotropic filtering**, not a hardware sampler anisotropy toggle. It works
with the existing per-PTL packed pixel UV/wrap convention on every API.

Filtered alpha is combined before cutout; original nearest with both
enhancements off retains its existing nonzero-alpha rule. Filtered samples
use the existing half-alpha cutout rule. This can alter fine translucent
or cutout details at distance. CPU/GPU rounding and rasterization-edge
differences remain possible. Software rendering at 16x with bicubic and
mip blending is computationally expensive; use a GPU backend.

## Verification

A portable synthetic test covers even/odd mip dimensions, alpha bleed,
base preservation, isotropic/rotated/diagonal UV footprints, tap caps,
magnification, level blending, retained perpendicular detail, legacy
off behavior, CPU model minification and packed GPU offsets/flags.
Existing C++ tests still cover model/OBJ and rendering data. Windows CI
compiles the shared HLSL, GLSL and Vulkan SPIR-V and the native application.
Actual appearance/performance across graphics APIs still requires testing on
hardware. Compare a distant ring canvas or arena floor at a steep angle,
with bilinear + blend levels and 16x versus both options off.
