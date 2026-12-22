# 2026-12-22 — Vulkan Direct preview migration, stage 1

The existing 3D CPU preview is still the runtime renderer. This stage prepares
the data contract and shader programs for its replacement, not a Vulkan
presentation implementation. No P3O format, V6 wrestler reconstruction,
PTL decoding, OBJ export, camera input, UI or 2D preview behavior is changed.

## Render data

`native-cpp/p3o_gpu_scene.hpp` converts the existing decoded model and camera
to a triangle-list or line-list stream. It preserves the CPU camera's
orthographic projection, quad fan and wire perimeter (no quad diagonals),
front/back shade, source pixel UVs, material slot order including missing
textures, alpha and original model-space height. Depth is reversed into
Vulkan's 0–1 interval so that the same nearest surface wins.

GPU buffers and pipeline layouts:

- 32-byte vertex stride, locations 0–4: R32G32B32_SFLOAT at 0,
  R32G32_SFLOAT at 12, R32_SFLOAT at 20, R32_UINT at 24, R32_SFLOAT at 28.
- Set 0 binding 0: storage buffer of 16-byte material entries (texel offset,
  width, height, reserved); binding 1: packed RGBA8 uint storage buffer.
  Invalid and missing materials use an explicit no-material sentinel.
- Fragment push constants: 16 bytes, uint filter, uint wash, float phase,
  uint reserved. Filter values 0/1/2 are nearest/bilinear/bicubic.
- Use double-sided triangle-list fill, depth clear 1, depth test and write
  with LESS, and a positive-height viewport. Line-list wire mode has depth
  disabled to match the existing all-edges view. No optional non-solid-fill
  feature is required.
- Use an opaque R8G8B8A8_UNORM intermediate image at 512×512 to retain the
  existing independently adjustable display filtering and pixel-color behavior.
  Clear to RGB 24/255. Handle surface format/color-space conversion explicitly
  in the eventual swapchain implementation.

`shaders/p3o.vert`/ `p3o.frag` perform hardware rasterization and manual
per-fragment wrapped nearest, bilinear or bicubic texture sampling,
premultiplied-alpha cutout, and the experimental animated Colour Wash for any
textured surface. GLSL implementation uses normalized float arithmetic; exact
8-bit parity with the CPU path is not yet verified.

`shaders/preview_present.vert`/ `preview_present.frag` form a full-screen
triangle and independent clamped nearest/bilinear/bicubic display resampler.
They require a sampled intermediate image (set 0 binding 0, combined image
sampler) and a 4-byte fragment push constant for display filter mode.
No generated mipmaps, trilinear or anisotropic filtering is implemented.

## Verification and next phase

The portable draw-stream test checks topology, camera, depth, UVs, PTL holes,
material selection, RGBA packing, Colour Wash flags and invalid-face rejection.
CMake optionally compiles all four shaders to Vulkan 1.0 SPIR-V with glslang;
a Linux CI job requires this tool and validates the outputs with SPIR-V Tools.
The existing Windows job remains in place.

Next: create a real Win32 Vulkan child surface and swapchain, select a
graphics/present device, allocate descriptor and vertex buffers, render the
512×512 color/depth pass and present using the display shader. Wire this into
asset selection, mouse/keyboard, resize and effect refresh, preserving the
CPU fallback and indicating the active backend. Validate against the working
CPU preview and user hardware before enabling Vulkan by default. Neither a
Vulkan device nor a swapchain is created by stage 1; no GPU acceleration is
claimed yet.
