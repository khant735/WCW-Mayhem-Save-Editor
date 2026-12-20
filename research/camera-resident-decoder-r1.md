# Resident camera decoder R1 — emulator regression test (USA retail)

## Purpose

This additive test patch is for the user-confirmed V8E DBGMNU build. It tests replacing
the retail resident preset decoder without making any visible camera changes yet.
The DBGC payload pointer is zero at boot. No RAM is allocated, no memory-card I/O is
performed, and no real-time camera controls or DBGMNU changes are introduced.
A future loader must fully validate a 2048-byte DBGC note and publish a long-lived,
aligned pointer; do not manually point this at arbitrary memory.

## Code space

| Address | Purpose | Bytes |
|---|---|---:|
| 80016B00–80016B3F | Compact native RLE decompression | 64 |
| 80016B40–80016B8B | Masked DBGC override and return | 76 |
| 80016B8C–80016BC3 | Preserved wrapper entry, table lookup, jump | 56 |
| 80016BC4–80016BC7 | Unreachable padding | 4 |
| 80016BC8–80016BCB | Null-initialized resident payload pointer | 4 |
| Total | Existing decoder and wrapper only | 204 |

The original 140-byte decoder at 80016B00 and 64-byte wrapper at 80016B8C
are replaced together. The packed table at 800885C0 and 76 unsigned 16-bit
offsets at 800891DC are unchanged. The original wrapper is the only direct
caller of 80016B00; three direct callers of 80016B8C were identified at
800180A8, 80018A18 and 80019468. Their output addresses are stack-relative
aligned (sp+16, sp+24, and fp=sp+456 respectively). Raw J/JAL and aligned
absolute pointer scan of the verified main and both overlays found no additional
external references into the replaced region. This is static evidence, not
a proof against dynamically constructed addresses. The three known callers
use preset IDs accepted by the original unchecked table lookup. As before,
the routine is not a general-purpose API accepting arbitrary preset IDs.

The compressed records are 156 bytes each. The code preserves the native
return pointer, does not modify any callee-saved register or stack, handles
R3000 load and branch delays, and caps the optional override mask to six bits.
Each set bit overrides only the corresponding base 32-bit word at record
offset 0,24,48,72,96,120. Other bytes (including modes, clamps and tracking
metadata) remain as decoded. The pointer must refer to an entirely validated
aligned DBGC payload, not a native memory-card note of an unknown layout.

## Tests completed offline

- All 76 retail presets, with null pointer and with an empty validated payload:
  byte-for-byte decoded record equivalence, matching source-end return.
- 76 × 64 = 4,864 integrated instruction-level mask/preset cases, including
  signed extreme and zero test values (not suggested gameplay values).
- Previous 8 DBGC note, native wrapper, and memory-card-copy tests also pass:
  13 tests total.
- PPF patch/undo applied to the original executable data in memory:
  exact original SHA-256 restored; no other executable bytes modified.
- User-supplied V8E patch and undo have no overlap with R1.
- Original executable SHA-256:
  967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a.

## PPF delivery and emulator test

USA retail SLUS_009.63: disc LBA 112332, based on the verified disc index.
R1 changes only 204 normal data bytes at raw BIN offset 0x0FBFF5F8
(LBA 112346), and the undo restores those same bytes. The full disc was not
available, so this data-only PPF does not regenerate sector EDC/ECC. Use a
copy of the original MODE2/2352 image in an emulator, not a burned disc.

1. Keep the working V8E patch installed. Apply the R1 Test PPF to a copy
   of that BIN, with the Secret Areas GameShark code disabled before the
   match starts.
2. Restart emulation from boot (no old save state). Test entrances, normal
   CPU attacks, ring/ringside, backstage, pause/DBGMNU and handicap matches.
   Presets and camera coordinates should behave exactly as in V8E.
3. If anything regresses, apply the R1 Test Undo PPF to the test BIN and
   restart. V8E remains installed because the changes occupy different files.

Pending: actual emulator confirmation; heap allocation and lifetime across
overlay changes; card-loading integration and validation; UI editor controls.
No menu space or arbitrary zero-filled RAM was claimed in this patch.
