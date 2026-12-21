# Cage restoration — measured post geometry and 32-unit recess trial
21 December 2026 — USA PS1 retail SLUS-00963.

Follow-up to [apron fit](2026-12-21-cage-apron-fit.md). The user clarified that the intended traditional cage should surround the turnbuckles closely while its lower bar sits on the outer apron lip. They suggested that the corner posts might be recessed. We can now test that hypothesis against stock geometry.

## Verified stock Nitro post dimensions

The four type-1 turnbuckle objects referenced by 0x80099FF8..0x8009A004 each have zero translation. Their model headers agree (one vertex group, two primitive groups, 57 vertices; first vertex array at +72, eight bytes per record). Vertex indices 48–56 form a rectangular vertical shaft: four distinct X/Z corner combinations at Y=391 and the same four at Y=831 (one duplicated base vertex). That identifies the post separately from the much wider complete turnbuckle assembly. Vertices 0–29 form the inward group of three pad-like shapes; vertices 30–47 form three narrow diagonal connector-like groups. These latter names are geometric interpretations, not yet verified texture/material labels.

| Slot / ID | Post X | Post Z | X/Z span | Post Y |
|---|---|---|---|---|
| 0 / 171 | 889..948 | -949..-889 | 59 / 60 | 391..831 |
| 1 / 172 | -949..-889 | -948..-889 | 60 / 59 | 391..831 |
| 2 / 173 | -948..-889 | 889..949 | 59 / 60 | 391..831 |
| 3 / 174 | 889..949 | 889..948 | 60 / 59 | 391..831 |

For slot 0, candidate pads span X=713..827, Y=487..809, Z=-826..-712, while candidate connectors span X=799..907, Y=506..786, Z=-906..-797. The physical post is only ~60 units wide, 440 high. The ring apron is 394 high and extends X=-950..949, Z=-949..948. The four posts' outer faces thus occupy the apron edge (0–2 units inset depending on side/corner), not a meaningful pre-existing recess.

A perfectly flush cage outer envelope can intersect these posts if its frame has nonzero inward thickness. The original cage payload is still unavailable, so actual frame thickness and minimum clearance remain undetermined. Do not infer the original developers intended to move the posts. This is a separate experiment.

[RAM inspector](../tools/inspect_cage_post_geometry.py) reproduces the measurements from the existing stock Nitro raw RAM capture.

## Experimental inward translation

Trial: move every corner 32 units toward the ring centre on **both** X and Z, approximately half a post width on each axis, keeping Y and all model geometry unchanged. The resulting outer post edges are 32–34 units inward of the apron (not a verified exact rail clearance). The full turnbuckle assemblies move as rigid objects; pads and connectors do not change their relative positions.

| Slot | X translation | Z translation |
|---|---:|---:|
| 0 | -32 | +32 |
| 1 | +32 | +32 |
| 2 | +32 | -32 |
| 3 | -32 | -32 |

The rope lookup at 0x80089D28 is updated from (768,736,768,736,-768,-736,-768,-736) to (736,704,736,704,-736,-704,-736,-704). Both X and Z endpoints follow the post assembly movements, retaining their relative attachment offsets. Y=520/648/776 and the following word 12 remain unchanged. The table is read not only by rope creation (0x8001F244) but by multiple subsequent routines (e.g. 0x8001FED8, 0x8001FF40, 0x80020130, 0x80020374, 0x800206B8). The new table changes the standard ring rope coordinates globally, not conditionally on cage presence; further play testing is needed for collision, move animations, rope breaks, ring-out logic and corner interactions. No independent gameplay collision fix is claimed.

## Hook and reversibility

The two turnbuckle creation loops at 0x8001D9F0..0x8001DA80 and 0x8001E754..0x8001E7D0 carry the current global slot address in s0. Both call the tiny flag setter 0x80044760 at 0x8001DA5C and 0x8001E7AC (delay slot sets a1=0). The new 56-byte leaf wrapper at 0x80047EBC derives the corner's signs from the low address bits of s0, writes signed X/Z translations at object+0/+4, and executes the original flag byte store at object+28 in the return delay slot. It leaves Y, a0/a1/v0, all callee-saved registers and all other object data unchanged. No model geometry or texture bytes are edited.

The candidate space 0x80047EBC..0x80047F5C is a 160-byte stock routine with no proven callers. It computes the difference between object positions and another vector. An aligned scan of stock SLUS_009.63, GAME.OVR and FLUFF.OVR found no external direct jumps, immediate branches, aligned literal pointers or LUI+ADDI/ADDIU/ORI constructions (64-instruction lookahead) into the candidate region. All three stock RAM snapshots retain the original region. The predecessor ends with jr ra/delay at 0x80047EB4/80047EB8. This supports an experimental code slot, not a proof that computed indirect calls never use it. Undo restores only the overwritten 56 bytes, both original call words and the eight original rope words.

### Installation

Keep the working cage direct loader and [Apron-Fit](../patches/Mayhem-USA-Cage-Apron-Fit.ppf) on a backup USA retail MODE2/2352 BIN. Apply [Post-Recess32](../patches/Mayhem-USA-Cage-Post-Recess32.ppf) as a separate add-on. Cold boot and start a fresh Nitro match. Inspect the gap from above, all four corner posts, rope connections and corner climbing/attacks, then apply [Post-Recess32-Undo](../patches/Mayhem-USA-Cage-Post-Recess32-Undo.ppf) if needed. It is not necessary to remove Apron-Fit to undo the recess.

### Verification

- Original executable hash, hook calls/delay words, full original rope table and candidate first instruction verified.
- Seven limited instruction-level and model-fitting tests pass, including four actual slot addresses, exact signed shifts, original flag store, register preservation and unchanged Y.
- Exact full-EXE patch/undo/idempotency, plus combined direct-loader + apron-fit + recess patch-order independence and exact staged undo.
- No PPF record overlap with the locally available other cage, camera and DBGMNU patches (not a universal compatibility guarantee).
- Stock ring and measured posts remain unchanged in X/Z dimensions; only new object translations/rope lookup are modified.
- No full-disc or DuckStation runtime test. Original cage frame thickness unknown, so 32 is a deliberately provisional clearance, not a confirmed final number. No attempt is made to restore cage climb or escape mechanics.

PPF1 data-only, no raw-sector EDC/ECC changes; USA retail only. Both files are 172 bytes.
- Forward SHA-256: 38eb51267b876fe2ce6a1877ff47bcce33f0724804aac7908109d95aec16bc8d
- Undo SHA-256: 37a7c37d2a061dbec813a9fa87d5fbf9651da3ba13f731e48315e0e75ce42b57

[Builder](../tools/build_cage_post_recess.py) · [Instruction tests](../tools/test_cage_post_recess.py)
