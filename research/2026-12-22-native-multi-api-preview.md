# 2026-12-22 — Native multi-API 3D preview

The existing renderer selector now offers Vulkan Direct (default in Vulkan
builds), OpenGL Direct (4.5), DirectX 11 Direct, DirectX 12 Direct and Software
renderer. Every GPU implementation receives the same decoded P3O geometry,
PTL colour data, camera projection, draw stream and options. A fresh Win32
child window is created when changing backend (WGL pixel formats and graphics
swapchain lifetimes cannot safely be shared). Failure falls back to the software
renderer; the reason and active device are shown in the model report.

## Implementation

* OpenGL: WGL 4.5 core context, runtime-loaded modern GL entry points, VAO/VBO,
  SSBO material/texel storage, UBO options and RGBA8/depth FBO. The GLSL is
  derived at CMake configure time from the existing Vulkan shaders, adapting
  binding qualifiers, clip-depth convention and the final presentation Y flip.
  SwapBuffers presents to the child window.
* Direct3D 11: hardware D3D11 device, DXGI swapchain, vertex/structured buffers,
  constant buffer, RGBA8 intermediate render target, D32 depth, and separate
  model and display shaders. Present interval 1.
* Direct3D 12: native hardware D3D12 device and direct command queue, DXGI
  flip-discard swapchain, explicit render-target/depth/SRV descriptors, graphics
  PSOs, resource state transitions and fence synchronization. This is not
  D3D11-on-12. The conservative implementation waits after each frame.
* Both Direct3D implementations share shader model 5 HLSL for material wrapping,
  alpha-aware filtering, Colour Wash and display filtering; D3DCompile runs on
  initialization, and a Windows CTest compiles the four entry points independently
  of hardware. No shaders or media must be downloaded separately at runtime.

The model pass always renders at 512x512; the second GPU pass applies the chosen
display filter. No software-rendered bitmap is uploaded for normal GPU preview.
All existing 2D preview functions and export behavior are retained. PNG export
still uses the CPU reference path. GPU frame timing, native anisotropic
filtering, mipmaps, and PMC animations are not part of this change.

## Hardware verification required

Compare each renderer on a wrestler, a ring or cage, and a static object.
Check all three model modes, each texture and display filtering selection,
Colour Wash, camera controls, resizing, minimizing, switching API repeatedly
and returning to 2D textures. Report GPU name/driver errors and any orientation,
depth, filtering or transparency discrepancy. Windows CI is compilation and
shader validation, not evidence of actual RX 580 presentation or pixel parity.
