# Revision-specific roster idles and native Q12 transforms — 23 December 2026

## Reference and default policy

The user identified the Goldberg captures `Screen Recording 2026-12-23 223819.mp4` as USA retail and `Screen Recording 2026-12-23 223622.mp4` as the July prototype. Contact sheets sampled every two seconds show the retail wrestler predominantly front-facing, hands near the waist, and the prototype periodically looking sideways, down and up while the torso and arms follow. This is not evidence for a female-only animation or a cut female roster member.

Both DATA.BIG archives contain the same 1,516-byte fluff.pmc, SHA-256 `5f8f356a40f077adbb1bd7ef88d048bf440dc71d15d5fa27f6dfbb665958b6cb`. Both records have mode 0 and an independent local ID namespace:

| Label | ID | Ticks | Keys | Viewer loop at 30 ticks/s |
| --- | ---: | ---: | ---: | ---: |
| FEIDLE1 | 0 | 175 | 10 | 5.833 s |
| FEIDLE2 | 1 | 165 | 14 | 5.500 s |

The retail FLUFF.OVR trace explicitly initializes actor+0x48 to zero (0x800CD43C), calls the selector (0x800CD474), sets the speed argument to 4096 (0x800CD480–84), and resets the selector to zero on the observed wrap path (0x800CDA2C–48). The prototype overlay is not supplied, so a native July selector address, transition chain and precise front-end cadence are not asserted. The prototype capture appears to include extended forward-facing stretches between turns; an alternating or state-driven idle sequence is possible. The editor intentionally loops the user's chosen revision default, not an inferred alternating sequence.

Initial selection now uses the mounted disc revision and checks **both** the local ID and exact label in fluff.pmc. It starts playback at tick zero; a missing or invalid default falls back to the suggested wrestler gameplay bank / base bank and bind pose. The wrestler-specific bank suggestion remains labelled; all banks, both FE idles, bind pose, pause, stepping, all filters, paired preview, optional root motion and existing rendering options remain available. Changing a bank or filter does not silently restart the default idle.

## Native matrix and time evidence

| Routine or data | Retail SLUS_009.63 | July PSX.EXE |
| --- | --- | --- |
| Local Euler matrix | 0x8005D1A0 | 0x80060000 |
| Parent × child matrix | 0x8005C440 | 0x8005F2A0 |
| Root X helper | 0x8005C780 | 0x8005F5E0 |
| Root Z helper | 0x8005CAC0 | 0x8005F920 |
| Root Y helper | 0x8005C920 | 0x8005F780 |
| 4096-entry sin/cos table | 0x80091820 | 0x80095C00 |
| Angle wrap + weighted sum | 0x8005590C–0x80055AC8 | 0x8005889C–0x80058A58 |

The relocated local, composition and root routines have matching instruction shapes. The tables are byte-identical and all 4,096 entries exactly equal mathematically rounded sin/cos × 4096. Generate the table locally, rather than storing game data. Native non-root matrices are Rz·Ry·Rx with intermediate GTE GPF product shifts before additions/subtractions; joint 1 instead pre-multiplies X, Z, Y in that order (Ry·Rz·Rx). The former floating-point preview already used the same mathematical order, but did not reproduce intermediate integer rounding. Parent-child matrices now use Q12 dot products and signed halfword saturation, and anchor/vertex transforms use arithmetic shifts rather than final nearest-integer rounding. Parent-side and child-side anchors retain the previous traced hierarchy. The static V6 model and OBJ export are unchanged.

Time selection locates the key bounds with tick << 12 (retail 0x80055524), divides the fractional elapsed time by the key spacing (0x8005572C–0x80055768), and forms complementary Q12 weights. On a signed angle difference above 2048, add 4096 to the negative endpoint (the same-sign out-of-range native branch logs an error; the preview retains a linear fallback). The weighted sum is arithmetically shifted by 12, not floating-point shortest-arc interpolation. Exact key ticks remain unchanged. The two executable wrap/sum paths differ only in relocation and stack offset in the compared region. Root translation is still the optional relative raw-track approximation, not a native world-space trajectory.

The editor retains a monotonic, elapsed-time 30 ticks/s clock with integer frame indices; a delayed timer skips stale draws, and pause/resume and one-tick stepping remain unchanged. This is the requested 30 FPS preview rate, not a measurement of every native FE/NTSC update or video capture speed.

## Verification

- `python tools/verify_pmc_matrices.py SLUS_009.63 PSX.EXE` executes a bounded MIPS subset plus the GPF operation directly on the original code. It compares 1,000 independently generated XYZ angles for each local and root matrix and 1,000 signed interpolation vectors **per revision**, with zero mismatches. All 4,096 trig entries per revision match generated values. The harness tests the wrap/weighted-sum section after the native division, not the full runtime including mirror and diagnostic branches.
- Real DATA.BIG + MOTEX.BIG: `MayhemPmcPoseAudit [--retail] DATA.BIG MOTEX.BIG executable` selects the correct default, tests both Goldberg clips at every integer and half tick with and without relative root motion (700 FEIDLE1 poses + 660 FEIDLE2 poses per revision), and exercises 4,945 wrestler-bank records over 56 skeletal models per revision (29,670 sampled poses each, zero failures). These are topology and non-bind checks, not proof of equivalent gameplay.
- Local CPU textured Goldberg contact sheets using each revision's GO_psx.p3o and GO_psx.ptl show the forward-facing waist-level stance in retail and the sideways, lowered and raised head/torso motion in prototype; the pose silhouettes and direction broadly agree with the user recordings. Camera perspective, cropping, exact timing/phase and texture seams were not pixel-matched. No original assets or reference video frames are committed.
- Portable tests check revision ID/label selection (including reordered rows and missing/invalid defaults), signed wrap and floor, native local/root matrix fixtures, clock wrap, identity/anchor/child propagation, stable camera, raw-data preservation, and existing rendering/export/catalogue regressions.

Remaining work: end-to-end Windows visual confirmation, native world root scaling/placement and ground locking, actor mirroring, transition/blending rules (including potential front-end sequence scheduling), alternate compact/legacy loader paths, per-move contact alignment for paired poses, exact GTE projection and full native actor/runtime equivalence. The Q12 changes do not establish that every move is visually identifiable. The hypothesis of a female idle is unverified.
