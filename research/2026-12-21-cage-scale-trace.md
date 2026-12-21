# Cage restoration — 150% / 200% vertical scale probes
21 December 2026 — USA retail SLUS-00963. Follow-up to [positioning research](2026-12-21-cage-position-trace.md).

## Confirmed floor placement

![User-confirmed cage floor-alignment test, Nitro, Sting vs Goldberg](images/cage-floor-aligned-nitro-2026-12-21.webp)

The user tested Y=-394 and confirmed that the cage now sits flat on the arena floor. The screenshot (03:41:09) shows the original cage walls surrounding the ring, but their top rail is only modestly above the turnbuckles. The user requested testing approximately double the height. This is runtime evidence for the positioning patch, not for a scale patch or original cage mechanics. The existing direct-loader and Y=-394 positioning patches are preserved.

## Original geometry and native scaling investigation

The stock Nitro RAM captures and previous trace establish that type-1 object translation is stored in signed halfwords at object+0/+2/+4 and rotation at +8. The model reference is +0x10 and the ordering-table reference is +0x14. The renderer computes camera-relative translation at 0x80044C50, initializes a 12-bit fixed-point identity matrix at 0x80044E0C..0x80044E34, applies object rotations via 0x8005C780, 0x8005CAC0 and 0x8005C920, then composes matrices via 0x8005C560. These are generic rotation/matrix routines, not evidence of a native cage-only scale field. The type-1 projection path 0x80045BEC reads the model vertex group and projects it via 0x80048A04. Changing the common identity diagonal or its matrix composition globally would affect unrelated arena meshes, so it is not used.

The original cage member is ID 175 / 0xAF, file cage.p3o, indexed decoded size 12,253, indexed eight-byte prefix 63 01 01 00 01 00 78 00. It indicates one vertex group, one primitive group and 120 vertices; these values are candidate header interpretations based on the stock ring/fence layout, not independently inspected actual cage bytes. The original full disc or a cage-enabled RAM dump is still unavailable. We cannot report the true original cage min/max, width or height. Instead the probe guards the model header and calculates the minimum and maximum from the loaded signed Y coordinates at runtime. If any guard fails, the mesh remains unchanged.

## Cage-only loader hook

The original loader 0x8004BDC0 is still called with its original arguments, including the fifth stack argument. Only the two cage/fence-slot call sites at 0x8001D980 and 0x8001E6E4 are redirected. The original model-ID replacement, ordering setup, and existing position instructions are untouched. The loader returns the loaded model in v0 (0x8004C9E8). The wrapper forwards the return value, preserves callee-saved registers, restores the original return address and stack, and runs its scaler only when the incoming ID is exactly 175.

Guards:

- Non-null returned pointer, first eight header bytes match the indexed cage prefix.
- First descriptor at +36 has 120 vertices; model-relative vertex data offset at +40 equals header+8, is aligned, is at least 60, and is no later than 11,293.
- The 960-byte array fits before the header+12 next-section offset and within the indexed 12,253-byte asset length.
- Compute min and max across exactly 120 signed Y halfwords at record+2, stride 8. Check that the new maximum fits a signed 16-bit halfword before making any writes.
- Pass 2 writes only Y halfwords. The old lowest vertex remains unchanged.

For 150%, Y' = Y + floor((Y-minY)/2). For 200%, Y' = Y + (Y-minY). With the confirmed object Y=-394 still applied, the floor alignment is preserved by construction if the stored mesh follows the expected layout. X, Z, the fourth halfword, existing primitive data and UVs are not edited. The physical chain-link dimensions might visually stretch; the original texture pixels and UVs are unchanged. Normal vectors are not recalculated; vertical/horizontal normals are unaffected by axis scaling, but any slanted shaded surfaces could look different. Collision systems, match rules, camera framing and original lowering behavior are not restored by this test.

## Experimental executable space

The wrapper is placed at 0x80048DE0, within stock routine 0x80048DE0..0x80048F84, an apparent unreferenced file/graphics-loading routine (not an established empty code cave). The previous function returns at 0x80048DD0 and the next function starts at 0x80048FA0. The candidate routine returns at 0x80048F7C; its original length is 420 bytes, and the new wrapper fits within it. A raw aligned scan of original SLUS_009.63, GAME.OVR and FLUFF.OVR found no external direct jumps/calls, immediate branches or literal pointers into the candidate range. A 64-instruction lookback scan for LUI plus ADDI/ADDIU/ORI address constructions also found none. All three unmodified gameplay RAM captures retain the stock bytes in the candidate region. This supports using it experimentally; it does not prove that dynamically computed indirect calls cannot reach it. Do not treat the reused routine as proven dead. The previously tested DBGMNU R4 standalone PPF's record ranges were checked and do not overlap these new edits, but combined runtime testing is not performed.

## PPF files

Apply on a backup of the USA retail MODE2/2352 image with the existing cage loader and confirmed Y=-394 position patch (or the proven loader cheat and the position PPF). Use only one scale variant. Cold boot and enter a new Nitro match rather than an old save state.

- [150% height PPF](../patches/Mayhem-USA-Cage-Scale-Y150.ppf)
- [200% height PPF](../patches/Mayhem-USA-Cage-Scale-Y200.ppf)
- [Undo either scale PPF](../patches/Mayhem-USA-Cage-Scale-Undo.ppf)
- [Builder](../tools/build_cage_scale_probe.py)
- [Instruction-level test](../tools/test_cage_scale_probe.py)

The undo restores the two original loader call words and the original overwritten routine bytes, leaving the original direct-loader and positioning patches exactly as they were. Undo and cold boot before changing scale or restoring the baseline. PPF1 data-only; no raw-sector EDC/ECC repair. Do not apply to a different regional or prototype executable.

## Verification

- Verified stock SLUS_009.63 SHA-256 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a and original instruction words at both hooks (0x0C012F70).
- Forward results compared with directly constructed expected full executable bytes on stock, loader-only and loader+Y=-394 stages. Undo returns each stage byte-for-byte and forward reapplication is idempotent.
- Executed generated wrapper machine words in a limited Python MIPS instruction interpreter with branch and load delay slots, a stubbed original loader, and synthetic 120-vertex models. Tested 150% and 200% for minima -100, 394 and 901, exact geometry/UV-adjacent byte preservation, lowest-vertex retention, proper stack/return/callee-saved registers, and rejection of non-cage ID, null return, incorrect header/count/offset/section boundary and signed Y overflow. Only the intended 120 halfwords were written for each accepted test. This is not full PS1 emulation or a test against actual cage data.
- No actual cage-enabled RAM dump, original model payload, full retail BIN or DuckStation gameplay run was available for independent validation. Subsequent user testing confirms that the 150% variant at Y=-394 looks about right for a floor-mounted cage. This is user-reported runtime evidence; no 150% screenshot was supplied. The 200% variant remains unconfirmed. See [mounting and animation research](2026-12-21-cage-mounting-trace.md) for the distinction between a floor-mounted test and possible original apron mounting.

If a scale patch does not change the cage, capture a cage-enabled RAM dump and the exact patch combination, so that we can verify whether the model-header guard matched and inspect original vertex bounds before making a new test.
