# P3O model inspection — 2026-12-21

## Existing viewer and evidence

The original bounded parser in commit 92f7174 uses the little-endian signature 0x0163, three header words at +2/+4/+6, five 32-bit section offsets at +8 through +24, and signed 16-bit X/Y/Z in eight-byte records between the first and second offsets. The old screen projection draws each record as a 3-by-3 white dot on dark grey. It ignores the fourth word and does not decode faces, joints, pose or UVs.

The retail disc index `resources/disc-index/bigf_members.csv` has 228 case-insensitive `.p3o` entries (letter O), all in MOTEX.BIG. All 228 indexed first eight bytes begin 63 01, all +6 little-endian words are divisible by three, and all file sizes are 1 modulo 4. These are observations from the existing index, not a new read of the disc; the significance of +6 and the trailing byte is not established. The 2026-12-17 asset investigation also records 226 PTL packages and model-to-texture links via FILESYS.BIG.

| Example | Indexed bytes | Header +2 | Header +4 | Header +6 |
|---|---:|---:|---:|---:|
| noaccess.p3o | 349 | 1 | 1 | 6 |
| arena4.p3o | 1,033 | 1 | 1 | 18 |
| ring.p3o | 3,669 | 1 | 1 | 51 |
| mayhemh.p3o | 35,517 | 10 | 2 | 495 |
| AA_psx.p3o | 57,345 | 19 | 2 | 360 |
| lu_psx.p3o | 54,949 | 19 | 2 | 357 |

The Backstage Assault project's `native/vulkan/animation/wcw_v3o.hpp` uses a distinct 0x7130 header, a different group table and explicit 8-byte index records linking 40-byte triangle and 52-byte quad GPU packets. Its format cannot be substituted for Mayhem. The prior USA PSXRecomp research listing was inspected for potential header and graphics routines; no confirmed P3O loader or topology semantics were isolated. No translated game source or original assets are included in this change.

## Implementation

- Retain the original fixed projection, add a centered rotation-invariant orthographic point preview with yaw/pitch/zoom, preserve the fourth coordinate word, improve bounds errors.
- Add opt-in candidate wireframe and depth-buffered solid views using a strictly checked BSA-style hypothesis. Section 1 through 2 is tested as an 8-byte index table; sections 2 through 3 and 3 through 4 must be a complete pair of matching textured triangle/quad packet families (0x34–0x37 / 0x3C–0x3F), with 40/52-byte record lengths, one index row per packet, valid distinct corners, and one unambiguous index divisor among 1/4/8.
- The candidate may be wrong even when all checks pass. No nearest-neighbour geometry, unverified group transforms or material/texture guesses are applied. If the hypothesis fails, the candidate views display the point preview with a diagnostic, not arbitrary polygons. Quad strip order is also a hypothesis.
- Per-model Report shows header words, offsets, section lengths, a length-only packet hypothesis, coordinate bounds, fourth-word value counts and the topology rejection/acceptance reason. The **Audit P3O** button runs the same read-only parser for all model entries in the loaded disc's MOTEX.BIG and writes a TSV report, one row per file, including rejected files. No disc bytes are changed.
- The model controls replace the sprite playback controls only while a P3O is selected; existing model/PTL grouping, textures, fonts, sprites and video paths remain in place.

## Test status

G++ C++20 local builds of MayhemP3OTest, MayhemP3OAudit and MayhemAssetSmoke passed. The tests exercise synthetic signed coordinates, preservation of the fourth word, direct/4-byte/8-byte indices, ambiguous/bad indices, paired packet mismatches, invalid padding, geometry projection/zoom, line and filled raster output, fallback dots, truncated inputs, bad header/offsets/stride, no input mutation and tab-separated diagnostics. A synthetic BIG containing a valid and an intentionally truncated member produced a complete 16-column report and a nonzero status for the truncated member. AddressSanitizer/UBSan passed the core tests with leak detection disabled because the sandbox cannot run LeakSanitizer. The unchanged smoke test passed. Windows GUI build is separately checked by GitHub Actions; actual model rendering is not yet independently verified.

## Run against the real retail and prototype discs

Open the disc in the new Windows build, click **Audit P3O**, and save a new TSV filename. Repeat once for the other edition, if available. Upload or share the two text reports rather than original game assets. For a selected model, compare Original dots and Orbit points, then Candidate wireframe and Candidate solid; use Report for the exact reason if the candidate fails.

Command-line equivalent (PowerShell):

```powershell
.\MayhemP3OAudit.exe "C:\path\to\Mayhem.cue" > Mayhem-P3O-Audit.tsv
```

The CLI also accepts a local MOTEX.BIG or individual P3O; exit 0 means all inspected coordinate layouts passed, not that topology or model identity is verified. Exit 1 means no models or one or more layout failures; exit 2 is a usage/read error.

Focus next on the section sizes, fourth-word distributions, actual polygon structure and correct joint transforms. PTL material and UV mapping, skeletal assembly, texture rendering and animation are outstanding. No claim of a complete Mayhem model renderer is made.
