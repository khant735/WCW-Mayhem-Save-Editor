# 2026-12-24 — Read-only External Asset Tester

The Asset Browser has an **External Assets** menu and a separate workspace entry. The loader is independent of an ISO image; it reuses the existing Mayhem decoders, material/UV mapping, PMC/PMO preview pipeline, CPU and GPU renderers. No game assets are bundled or changed.

## Workflow

1. Select External Assets → External Asset Tester → Import files, choose a category (Wrestlers, CAW Parts, Arenas, Backstage Areas, Weapons / Props), then multiselect files. Dropping files on the window opens the same category picker.
2. Select a model in the External Assets tree. Same-stem .ptl, .pmc and .pmo files already imported are automatically associated. Use the menu's explicit association choices for different names. Associate a rigid external prop to a wrestler for PMO attachment; for a rigid model not named like a known native prop, select its B/C/T family manually.
3. Use the normal 3D camera, Vulkan/OpenGL/DirectX 11/12 or software backend, sampling, resolution, animation bank, clip, play/pause and frame-step controls. External animation banks are marked separately. External models are manually selectable for all scene roles, including while viewing MOTEX.BIG. For external scene actors, choose Manual mode and the compatible external PMC bank/clip; use Bind for static models. Automatic fill treats external models as opt-in CAW choices. The primary model must be skeletal for the 67-slot character scene UI.
4. Select a standalone .tim, .shpp record or .psh container (also .shpp containers), or expand a .ptl. The menu's CLUT selection chooses the embedded TIM CLUT or a loaded raw .pal row. The .pal preview is a raw RGB555/STP swatch; it accepts 32-byte 16-colour or 512-byte rows (up to seven). A raw palette does not contain original image indices.
5. Material overrides use zero-based PTL slot, texture record, embedded CLUT, palette row and indexed-overlay flag (0/1). Use 0 for standalone record/CLUT. A blank optional palette choice uses embedded CLUT. Native CAW recipe mode requires a mounted, CRC-audited retail/prototype CAW_PSX.BIG and compatible CAW geometry/PTL. If no imported PTL is associated it uses mounted AT_psx.ptl. Native recipe replay is verified before optionally applying an external same-size 8-bit indexed overlay (index 1 skip, no inferred clear bands); this is an experimental user-defined layer, not a recovered native preset/selector. Fixed-template palette restrictions remain unchanged. Reconstructed recipes permit working CLUTs 1–6.
6. Reload rereads imported files transactionally; malformed changes preserve the previous snapshots. Toggle original/modified switches between first-import bytes (with material overrides disabled) and latest bytes (with overrides applied), using the same associations; this is a toggle, not a side-by-side compositor. Diagnostics lists changed bytes, source format and associations. Export PNG or OBJ/MTL/PNG using existing controls; sparse/unmatched material slots stay untextured. Source paths are protected from normal exports. Clear workspace releases in-memory snapshots only.

Extensions use lowercase labels: .p3o (letter o), .ptl, .tim, .shpp, .psh, .pmc, .pmo, .pal. Matching is case-insensitive and source filename case is preserved. Import rejects unsupported format signatures/structures, duplicate basenames from different paths (rename one), empty files and files over 64 MiB; the workspace admits up to 256 files and 128 MiB of source bytes. No writing into BIGs/discs, no automatic game injection and no new asset format encoder.

## Compatibility limits

- Existing model decoder and candidate material/UV mapping limitations still apply. Unknown geometry variants are rejected or diagnostic-only; external CAW geometry must match the audited material layout. Arenas/backstages and rigid props are static unless compatible PMO data is supplied. No game logic, collision, or native runtime validation is implied.
- PMC uses the currently mounted revision's profile; without a disc it uses the verified retail default, not an automatically identified prototype profile. External banks are not given native roster identity/response metadata. Manual clip selection is the reliable path.
- PMO is a rigid rotation bank with no independent timing; synchronization requires a compatible matching PMC ID, label and track extent. Native B/C/T family attachments remain approximate. No arbitrary PMO-only timing or arbitrary skeleton retargeting.
- Native fixed templates and existing game archives are unchanged. The tester does not create missing game art or assets.
- Import/scene/decoder regression covers real archives with the local audit; the Win32 UI and actual GPU device rendering require hands-on verification.

## Test

```sh
g++ -std=c++20 -O2 native-cpp/external_assets_test.cpp -o external_test
./external_test
./external_test retail-MOTEX.BIG retail-CAW_PSX.BIG retail-DATA.BIG prototype-MOTEX.BIG prototype-CAW_PSX.BIG prototype-DATA.BIG
```

The synthetic test checks mixed-case extensions, source read-only protection, baseline and atomic malformed reload, invalid formats, and raw palettes. The optional archive audit checks original models/PTL, SHPP/PSH and CLUTs, native CAW assembly, material override/baseline, OBJ mapping, native PMC idle and 67-slot assembly plus matching PMO timelines. Local results: retail and prototype both passed, including 26 matching weapon PMC/PMO records each. These are CPU decoder/scene tests, not a Windows GUI or PS1 game playback test.
