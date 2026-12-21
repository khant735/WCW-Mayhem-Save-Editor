# Cage restoration — apron-fit visual probe
21 December 2026 — USA retail SLUS-00963.

Follow-up to [original mounting research](2026-12-21-cage-mounting-trace.md) and [floor-mounted scaling experiments](2026-12-21-cage-scale-trace.md).

The user observed that the stock cage appears too wide, with excessive overhang beyond the ring apron/canvas and turnbuckles. Their reference illustration shows an open-top cage whose lower rail sits on the apron top and whose corner supports are immediately outside the turnbuckles. This is the target of this separate experiment, not a claim about the developers' original intent.

## Target geometry

| Axis | Target local coordinates (world coordinates with stock object X/Y/Z=0) |
|---|---|
| X | -950..949 (span 1,899) |
| Y | 394..394 + original cage height (100% vertical scale) |
| Z | -949..948 (span 1,897) |

These X/Z bounds are measured from the unmodified high-detail Nitro ring. The top of its apron is Y=394; the turnbuckles range from Y=391 to 831 and the rope anchors are at Y=520/648/776. The patch fits the *outside vertex envelope* of the cage to the ring envelope, not the inner faces of individual rails. This is deliberately a flush-fit first test: if wall thickness intersects a corner post, a separate small-clearance variant may be necessary. The original cage extent, wall thickness, topology, roof/door geometry and exact attachment points remain unmeasured, because the original cage payload was not available here. The code fits either wider or narrower stock meshes to the target; it does not assume a specific shrink percentage. Other arena/low-detail geometry dimensions have not been established independently.

## Applying the test

Use a backed-up USA retail MODE2/2352 BIN. Keep the user-confirmed direct-loader patch installed (or the separately proven loader cheat).

1. If the previous 150% or 200% scale add-on is installed, apply [Scale-Undo](../patches/Mayhem-USA-Cage-Scale-Undo.ppf).
2. If the Y=-394 or Y=-128 positioning add-on is installed, apply [Position-Undo](../patches/Mayhem-USA-Cage-Position-Undo.ppf). The new fit requires the stock fence-slot position of zero.
3. Apply [Apron-Fit](../patches/Mayhem-USA-Cage-Apron-Fit.ppf). Cold boot DuckStation and enter a fresh Monday Nitro singles match. Do not load an old save state.
4. Inspect all four corners and the lower rail from multiple camera angles. Compare any post/rope clipping or gap, rail height and wrestler movement. This is a visual test only; it does not add cage rules or collision.

To reverse: apply [Apron-Fit-Undo](../patches/Mayhem-USA-Cage-Apron-Fit-Undo.ppf) before installing any older sizing add-on. This restores the stock executable bytes at both hooks and the entire overwritten routine, retaining the independent direct-loader patch. Reapply the older Y=-394 and Y150 patches if desired. **Do not stack Apron-Fit and Scale-Y150/Y200 or apply Scale-Undo on top of Apron-Fit.** They reuse the same hook/candidate executable region.

## Runtime fitting

The two loader calls at 0x8001D980 and 0x8001E6E4 now call a 420-byte cage-only wrapper occupying 0x80048DE0..0x80048F83. This is exactly the candidate region previously audited for the scale probes; it is an apparently unreferenced stock routine, not guaranteed dead code. It calls the original loader at 0x8004BDC0, forwarding all five arguments, preserving its result and returning normally. The original loader ID replacement is not changed.

The wrapper requires ID 175, a non-null model, the indexed first-eight-byte signature, one group with 120 vertices, matching vertex offsets, alignment and a bounded array ending before the next section. It scans each signed axis separately to find minimum and span before touching any geometry; rejects a zero span or a span exceeding 32,373 on any axis (ensures new Y fits in a signed halfword). It then maps each coordinate with integer floor division on nonnegative differences:

- X' = -950 + floor((X - minX) * 1899 / spanX)
- Y' = 394 + (Y - minY)
- Z' = -949 + floor((Z - minZ) * 1897 / spanZ)

The MIPS loop uses unsigned multiply/divide; for Y, numerator and denominator use the original height, giving exact translation, not vertical scale. Endpoints map exactly and original intra-axis order is preserved with quantization. Only 360 signed coordinate halfwords are written; UV bytes, texture pixels, primitive records, fourth vertex halfwords and all non-cage objects are untouched. Texture appearance may compress horizontally; normals are not recalculated. A fitted mesh is idempotent. The code does not alter collision, AI, scripted motion, ring, ropes, turnbuckles or match rules.

## Verification

- Clean retail EXE SHA-256 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a verified, including original loader-call words.
- Exact forward bytes, idempotency and undo on the stock EXE and direct-loader EXE.
- Verified the exact executable switch from previous Y=-394/150% to apron-fit and back, byte for byte.
- MIPS instruction-level tests with explicit load and branch delays, HI/LO unsigned arithmetic and two-instruction MFLO-to-next-multiply/divide hazard check. Tested shifted and asymmetric bounds, randomized vertex order, signed inputs, exact endpoint mapping, preserved relative Y heights, 360 intended writes and no other model changes, already-fitted idempotency, rejected wrong ID/null/header/count/offset/section and degenerate/oversized axes without any model write.
- Existing scale instruction tests also pass.
- Actual retail disc and cage model payload were not available for independent testing. No full DuckStation test or in-game screenshot of this variant yet. PPF1 data-only, no raw sector EDC/ECC repair; not for prototype/other regional images.

Patch SHA-256 (504 bytes each):
- Apron-Fit: 604790447c58efda0a181570f230e06cfff2ddb7627dd985dae929c3a0cd232b
- Apron-Fit-Undo: a14c4f5b29d02131e75b74a9b8dab0f43bb015908441a333d7efc91bd587626c

[Builder](../tools/build_cage_apron_fit.py) · [Instruction tests](../tools/test_cage_apron_fit.py)

## Subsequent corner research

The stock post shafts have now been isolated from the complete turnbuckle models. They reach the apron edge rather than being recessed. See [post measurements and the separate 32-unit inward trial](2026-12-21-cage-post-recess.md). The apron-fit patch remains unchanged.
