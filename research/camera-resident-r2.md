# Resident Camera R2 — persistent heap reservation and P2 test

Status: **offline verified; user confirmed that R2 works in-game on 20 December 2026.**
R1 has passed the user's eleven gameplay checks. R2 retains V8E unchanged.
The user did not separately report each R2 regression step or send a new RAM dump; extended stability and memory-card functionality have not been independently confirmed.

## Reservation, rather than temporary allocation

The original memory-card buffers are temporary: cleanup at 800275A0 and
8002766C releases them using 80072148. They are present in Mayhem.bin and
absent in Nitro.bin/slow.bin. R2 does not borrow these buffers.

The resident native heap constructor at 800152FC calls 80071628, which
calls 80071AF0 and aliases arenas 0 and 1 to the same result. The original
base calculation is (800FD70B & ~3) + 0x400 = 800FDB08. The original
exclusive upper bound is 801FF800. The three supplied RAM snapshots agree:
the arena's address at 800AE1A0 is 800FDB18; header base = 800FDB08 and
end-sentinel address = 801FF7E0. This is actual allocated heap space,
not a guessed zero-filled cave.

R2 adjusts the upper bound to 801FF000 (exactly 2048 bytes smaller).
The new end sentinel is below that boundary. The reserved buffer
801FF000–801FF7FF is excluded from both native arenas, so ordinary
allocation, free, and memory-card cleanup cannot reclaim it. The separate
BIOS InitHeap at 80057594 has an end near 801F8000, well below the buffer;
its unchanged arguments were verified in the instruction-level bootstrap test.
The original stack top (80200000) and native heap start stay exactly the
same. The original 2 KiB upper stack gap is not reduced.

Direct literal pointer and J/JAL scans of SLUS and both overlays find no
references into the reserved addresses or the interiors of the two rewritten
initialization blocks. This does not prove the absence of all computed
addresses or stack overruns, hence live testing is still necessary.

## Implementation

- 80057508–80057557 (80 bytes): equivalent aligned BSS clear, clear
  only the reserved buffer, install the known test override, restore the
  same initial stack/BIOS setup registers. The original fixed stack table
  entry at 800575B8 is 0x00200000.
- 800152FC–8001531F (36 bytes): retain the native constructor and original
  base, reduce its upper bound and publish the RAM pointer at 80016BC8.
- 80016B00–80016BCB (204 bytes): reproduce the already-confirmed R1 code
  unchanged, to ensure the new pointer is never written over a stock
  instruction even if R2 is accidentally installed without R1.
- 801FF000–801FF7FF (2048 bytes): private camera override buffer;
  initialized once per cold boot, never allocated or freed by the game.
- Only mask 2 at payload offset 14 and Y word at offset 140 are nonzero.
  This is a trusted built-in RAM-only table using the DBGC body layout, not
  a serialized memory-card note; the first twelve bytes are still zero.
  No memory card access or writing is added.

Original P2 raw Y 904416 (0x000DCCE0) >> 9 = 1766. Test Y
1126400 (0x00113000) >> 9 = 2200. The P2 position is absolute, so the
ordinary P2 view should sit higher. The game can still select other
presets during animations and transitions; this does not lock the camera.

## Offline verification

Run from the repository workspace containing the user's supplied original
retail executable, overlays, RAM dumps and V8E patch:

    PYTHONPATH=tools python -m unittest test_camera_resident_r2 test_camera_resident_decoder test_camera_override_note -v

18 tests passed. The R3000 subset interpreter executes the original and
replacement bootstrap including load/branch delays, compares BIOS
heap arguments and stack, and executes native heap constructor instructions
including actual block headers and free-list insertion. Standard string,
formatting and zero-fill functions are stubbed faithfully for the
constructor, so this is not a full PS1 emulation. New free-block size is
exactly 2048 bytes smaller than stock and the initialized payload survives
constructor execution byte-for-byte. All 76 records tested at the actual
published address: only P2's Y base word differs; the earlier R1/DBGC
4,864 preset/mask tests still pass. PPF application, reapplication and
undo were tested against R1, and neither patch overlaps V8E.

## Test procedure

Use a backup of your working USA MODE2/2352 BIN with V8E + R1 already
installed. Apply the R2 P2 Test PPF and cold boot, not an old save state.
Disable the Secret Areas GameShark code before match loading.

1. Start a normal match in the ring. When HUD displays P2 in a settled
   view, look for Y around/exactly 2200 rather than 1766.
2. Move ringside, onto the ramp and backstage (if permitted); other
   preset IDs should still use their normal coordinates.
3. Return to the ring, change arenas, play a new match after returning to
   main menu, and confirm P2 returns to 2200. Check CPU attacks,
   entrances, handicap matches, DBGMNU and normal pause.
4. If testing with RAM dumps, the word at 80016BC8 should be 801FF000,
   byte 801FF00E = 02, and word 801FF08C = 00113000; the new arena end
   sentinel should be 801FEFE0. Take one dump in P2 and another after
   returning to the main menu and loading a new match.

If necessary apply R2 P2 Test Undo to the same test copy and cold boot.
It restores the two stock bootstrap ranges while leaving R1 installed;
it intentionally writes the same R1 bytes. No V8E changes.

This is a data-only PPF derived from the verified extracted SLUS and
disc index LBA 112332; no untouched raw BIN was available to recompute
EDC/ECC. Emulator use only. Patches are 391 bytes each (320 record
data bytes, of which 116 are R2 changes and 204 are identical R1 data).
Memory card load/save and DBGMNU editing controls remain outstanding
until the live test confirms stability.
