# 2026-12-22 — Vulkan Direct preview migration, stage 2

The Win32 asset browser now contains the direct Vulkan backend, using the
stage-1 draw streams and SPIR-V shaders. Runtime GPU behavior still requires
validation on Windows hardware.

- Load the Windows Vulkan runtime dynamically; no installed SDK is required
  when running the generated executable. Missing runtime, incompatible GPU,
  surface format or draw failure returns to the software renderer with a
  reason in the model report/status. Select Software renderer then Vulkan
  Direct (auto) to retry.
- Prefer a discrete GPU with graphics and presentation support on one queue.
  A Win32 child window owns the surface and FIFO (V-Sync) swapchain. Children
  are transparent to mouse hit testing so the existing camera controls stay
  on the parent window.
- GPU rasterization of the model goes into a 512×512 UNORM colour attachment
  and depth image. A second GPU render pass scales the image to the square
  preview via the selected display filter. No frame readback or GDI
  presentation occurs on this path. All three model modes, texture filters
  and the experimental Colour Wash use the previous draw-stream/shader
  contract. The P3O/OBJ/texture decoders and 2D previews are unchanged.
- The bottom backend selector defaults to Vulkan Direct (auto) in Vulkan
  builds; Software renderer can be selected for comparison. The model
  report identifies the active backend and Vulkan GPU name.
- Shader compilation and SPIR-V validation run on Linux CI. Windows CI
  consumes the shader artifact, uses pinned Vulkan-Headers and embeds the
  shader words into the EXE. The runtime loads the OS Vulkan loader without
  linking a Vulkan import library. CPU-only CMake builds remain possible.
- Model PNG export on the Vulkan path explicitly renders one software
  reference image using the same camera, material filter and effect phase.
  It is not a Vulkan framebuffer capture; raster edge/rounding differences
  are possible. OBJ and raw exports are unaffected.

This is a deliberately conservative single-queue, single-frame implementation:
the next frame waits for previous GPU work; buffer allocations are reused
but decoded draw data is currently repacked and uploaded on redraw. No
generated mipmaps, trilinear or anisotropic sampling, PMC animation playback,
benchmark claims, or changes to model format parsing are included. GPU
presentation uses a non-sRGB swapchain format with sRGB nonlinear color space
to preserve the existing byte values; unsupported display formats fall back.

## Test checklist on Windows

1. Open a wrestler, ring/cage and other static model; verify the report says
   Vulkan Direct and identifies the physical device.
2. Compare wireframe, untextured and textured mode to Software renderer.
3. Check mouse orbit, pan, roll, wheel zoom, keyboard controls and reset;
   resize, minimize and restore the window, switch to a texture and back.
4. Independently select the display and material filters; test Colour Wash
   on a wrestler and a static model.
5. Export PNG, OBJ and raw data; confirm software fallback selection works.
6. Record any driver/format failure from the report. Hardware validation is
   still needed before claiming equivalent output or speed gains.
