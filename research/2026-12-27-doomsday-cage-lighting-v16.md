# Doomsday Cage V16 lighting preview — 2026-12-27

Import the V16 P3O/PTL pair in External Assets → Arenas. Leave the same-stem .lights file next to the .p3o. The viewer checks the actual asset's face count and FNV-1a-32 hash, then reads six base and six head faces per fixture. No P3O/PTL writes. F9 → Arena lighting provides enable, pause, synchronization, visible beams, RGB cycle/white/blue-gold/red-purple, speed, intensity, haze, and reset. A 34 ms timer targets 30 FPS. The heads use runtime-only duplicated vertices, fixed base geometry and stable camera reference. The common scene path supports CPU, Vulkan, OpenGL (generated GLSL), D3D11/12 (HLSL). Beam opacity is ordered screen-space stipple and illumination is approximate per-face RGB gain, not true volumetric scattering, shadow maps or physically based illumination. Original asset export stays unchanged. Standalone and arena both expose six existing V15 floor fixture designs and four provisional scaffold locations. The archival images show coloured lighting around the structure but do not establish mount count, type, dimensions or movement. Source footage: https://www.youtube.com/watch?v=NnTkBOQJ9Co (official WCW full-event upload; source listing located, playback not independently inspected). The user's supplied reference photos are the actual visual evidence used.

Native C++ synthetic test and both actual V16 model tests passed locally, as did existing GPU scene, OBJ and mipmap regressions. Windows and actual 4K graphics hardware FPS are not yet verified. No PS1 compatibility or playable PPF claimed.

## Downloads
- [V16 asset ZIP](https://drive.google.com/file/d/1RYl7JTsteGoY6WalTuylsL33o7g4XfgX/view?usp=drivesdk) — SHA-256 `0b29a91496c9219d47ccc07bf19f7a012012ce2d8552450eb1cfa5264be3591e`
- [30 FPS offline native lighting preview](https://drive.google.com/file/d/1k8-e1YtMyqgPQzNs6ghMbTEbfoit8hTc/view?usp=drivesdk)
- [Native software render still](https://drive.google.com/file/d/10Iyz5w9wYUBYSBYMuGGSi_SPUGHq62Zj/view?usp=drivesdk)

[Windows build and test workflow](https://github.com/khant735/WCW-Mayhem-Save-Editor/actions/runs/52085688132)

## Windows CI result
Windows build and test job and Vulkan shader compilation/validation both passed for commit `31adc5ea2442089554bb3e3ae8d9a361aca2d97c`. [Download WCW-Mayhem-Native-Windows](https://github.com/khant735/WCW-Mayhem-Save-Editor/actions/runs/52085688132) from the workflow artifacts. The CI result does not establish GPU runtime FPS on the user's hardware.
