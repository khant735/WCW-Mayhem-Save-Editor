# PMC playback correction — 22 December 2026

## Reproduction

The user's 320-frame, 30 FPS recording (10.666 seconds) shows a recurring, mostly fixed raised-arm pose instead of a wide strike. For ID 379, the first record in BB_pw.pmc, the footer declares 20 ticks and 14 keys (0, 2, 3, 4, 5, 7, 8, 9, 10, 12, 13, 15, 18, 19). The downscaled grayscale recording has recurrent minima of pixel difference at lags 20, 40 and 60 frames; in particular the mean absolute pixel difference at lag 20 is 1.57 versus 2.36 at 19 and 2.46 at 21. This is consistent with a correctly looping 20-tick preview, not a stopped frame clock. The clip label is likely Double Axe Handle; the exact name is not independently verified.

## Root cause: branch delay slots, not the timer

The supplied retail executable's bit decoder at 0x80055BC0 reads the descriptor's widths, flags, offset and mode, calculates the starting bit from key index and per-key stride, and invokes 0x80055CEC for unsigned LSB-first fields. The critical branches at 0x80055C04 and 0x80055C10 execute their following instruction even when taken:

| On-disc mode | Actual shift | First implementation | Packed delta consequence |
| --- | ---: | ---: | --- |
| 00 | 12 | 10 | Was 4x too large |
| FF | 11 | 11 | Unchanged |
| FE | 10 | 12 | Was 4x too small |

The multiply constant is 46603. The signed low word is shifted arithmetically, truncated to a halfword, then added to the signed scaled base. Base scaling remains 336 for normal joints, 364 for the root and the four traced special IDs. The shift table is confirmed by instruction execution rather than assumed from the surrounding comparisons.

All 84 BB records contain mode FE; all 117 base records contain mode 00. A standalone bounded, delay-slot-aware MIPS instruction interpreter executed the actual code at 0x80055BC0–0x80055D9C on supplied records with independently initialized signed base vectors. The old implementation failed at ID 379 / key 0 / joint 0. The corrected implementation matched every scalar output:

| Bank | Keys | Angle components compared | Mismatches |
| --- | ---: | ---: | ---: |
| BB_pw.pmc | 2,260 | 135,600 | 0 |
| base_pw.pmc | 1,850 | 111,000 | 0 |
| Total | 4,110 | 246,600 | 0 |

The interpreter ran locally and no executable, motion bytes or derived original animation samples are distributed. Testing the named banks covers all 14 keys of the target clip, not only the first and last poses.

## Alternate packing

All 96 unnumbered anim01 records have mode 2. This is not the numbered native bank form; applying the numbered native branch literally is not established as the correct runtime pathway. Comparing 26 uniquely matched records (identical timeline, closely matching base vectors, greater than 0.99 correlation of packed values) against corrected mode-0 base records gives the following mean absolute delta error in PSX angle units: shift 12 = 561.47, shift 13 = 189.23, shift 14 = 3.10, shift 15 = 90.08. At shift 14 the median error is 3 and maximum 9. Thus shift 14 is the supported alternate-format interpretation. Mode 1's corresponding shift 13 is not confirmed by real data.

## Timeline and joint transform trace

The key-count and timeline accessors at 0x80054AA8/0x80054A7C use footer+5 and footer+6 for numbered records. The current native time is a 12-bit fractional tick field (+64 in the wrestler state), with an increment at +68; 0x80043730–0x80043744 adds that increment. At 0x80055524–0x80055568 the renderer locates the bounding timeline entries by comparing tick << 12 with the time accumulator. The adjacent interpolation path uses fixed-point weights. The preview's clock already loops and advances; its approximate shortest-angle floating interpolation is retained for now instead of claiming bit-exact native interpolation. Thirty ticks/s is a viewer convention, not proof of game speed in every context.

The native pose call chain at 0x80044A2C calls the animation routine at 0x80054F1C, then hierarchy processing at 0x80045788. The latter invokes 0x800537F8 and 0x80053754. The recursion at 0x80053830 calls 0x8005C440, loading parent rotation into the GTE and multiplying by child rotation. Translation processing at 0x80053464 transforms the parent-side anchor by its accumulated matrix, adds the parent position, then transforms and adds the child's second anchor by its accumulated matrix when nonzero. This supports the existing V6 candidate forward-kinematics structure. The root rotation path around 0x800556B4–0x800556D8 invokes the separate X, Z and Y helpers; other joints use 0x8005D1A0. No new hierarchy or pivot guess was needed to correct the observed amplitude issue. Native GTE rounding, world placement, mirroring, blending/transition rules, and root scaling remain separate investigations.

## Pose validation and regression

- Fixed-shift synthetic regression failed before the repair and passed after it, including both packed widths across byte boundaries and signed base plus unsigned delta.
- Actual BB model: 348 vertices, 503 faces. Local solid render comparison on ticks 0, 3, 6, 9, 12, 15, 19: the original pose remains mostly raised-arm; corrected pose starts neutral, raises both hands overhead, leans into the downward strike and returns to stance. No screenshots or original asset bytes are committed. This is an offline geometric visual inspection, not a comparison against an in-game animation capture.
- All 17,849 integer ticks in all three supplied banks produced valid in-place and relative-root poses; one GPU draw stream per clip was accepted. Static V6 and OBJ export code were not changed.
- User confirmation is still required in the Windows viewer. No claim is made that every animation, paired grapples, root travel, or the remaining 64 retail banks are visually correct.
