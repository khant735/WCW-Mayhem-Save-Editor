# Native PMC rotation mirroring (2026-12-29, WIP)

Baseline: df5aab1cc6f2ea2d215de1bb33fdb2328d4a7afe. Both original USA revisions were read from the research archive; original fingerprints remain intact.

## Verified executable paths

| Operation | USA retail SLUS_009.63 | July PSX.EXE |
|---|---|---|
| Actor +0x51 bit 0 selects descriptor map | 0x800554CC–0x80055500 | 0x800584BC–0x800584F0 |
| Normal map | 0x8008F3A0 | 0x800937A0 |
| Mirrored map | 0x8008F3B4 | 0x800937B4 |
| Exact-key Y/Z negation | 0x8005567C–0x800556AC | 0x80058634–0x80058660 |
| Interpolated Y/Z negation | 0x80055ACC–0x80055AEC | 0x80058A5C–0x80058A7C |

Normal is identity; mirrored descriptor ordering in both revisions is 0,1,12,13,14,15,16,17,8,18,10,11,2,3,4,5,6,7,9,19. Joint 1 retains its distinct scaling. X rotation is unchanged. Y/Z are negated as signed halfwords **after** the Q12 interpolation, not before; this preserves negative rounding and wrapping.

The separate transition routines use another flag path (actor +0x54); transition blending is not implemented by this change. The root sampling routine does not receive the same rotation-mirror flag. World placement and the full world-space mirror trajectory remain unverified.

## Editor

Scene (67) has independent **Mirror primary rotations** and **Mirror slot rotations** controls, off by default and disabled if an executable mirror map is unavailable. Select a slot, set its control, Apply slot or Save scene. The side-by-side Compare pair track stays normal; use the Character scene for independent response rotation control. F8 reports each active rotation setting. No stored keys, record IDs, fingerprints, root travel, actor positions, yaw, playback clock or native game files are rewritten. This is deliberate manual inspection, not a rule to infer actor mirror flags from moves, facing or wrestler identity.

## Validation

- Bounded MIPS interpreter: six actor flag combinations, 1,200 exact and 1,200 interpolated sign vectors per revision (all exact); existing native matrix, interpolation and root tests also pass.
- Six portable C++ regression suites passed, including post-interpolation sign rounding, signed-halfword limits, unsupported-profile rejection and independent slot controls.
- Real archive pose audit: 56 wrestler models and 4,945 records per revision; 29,670 ordinary/root poses and 14,835 mirrored poses per revision, zero rejected poses. The FE idle tests still pass (July 680 cycle poses, retail default unchanged). Geometry topology checks are not a visual/contact comparison.
- SHA-256 of the eight core archive/executable inputs and both FLUFF.OVR files still matches the private manifest.

Reproduce with the supplied original executables using `python tools/verify_pmc_matrices.py <retail-exe> <proto-exe>` and the existing `pmc_pose_audit.cpp` probe. No game files included.

## Remaining work

No live emulator actor-state trace is available in this workspace. The native flag-setting path, cross-actor contact/placement, state transitions, submission and chained moves, and contextual Hogan Running Leg Drop, Kidman Shooting Star Press and Sting Scorpion Death Lock dispatch still require verification. This is a verified rotation branch, not a claim that gameplay animations now match the original game visually.
