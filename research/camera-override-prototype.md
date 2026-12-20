# DBGMNU camera parameter override prototype (USA retail)

This is an offline, instruction-tested integration prototype, not a new PPF.
It does not install a memory-card task or make any current debug-menu
version read WCWCAM. It does not reconstruct the original camera.dat
serializer.

## Six editable parameter channels

The native decoder at 0x80016B8C produces a 156-byte record. 0x800189E4
consumes six consecutive 24-byte channels and the final 12 bytes.

| Channel | Record offset | Interpretation |
|---|---|---|
| 0 | 0x00 | X base/offset |
| 1 | 0x18 | Y base/offset |
| 2 | 0x30 | Z base/offset |
| 3 | 0x48 | Yaw base/offset |
| 4 | 0x60 | Pitch base/offset |
| 5 | 0x78 | Projection-distance base/offset |

The leading four bytes of each channel are signed native 32-bit values.
For the first three, 0x80018E84–0x80018EB0 shifts right by nine and stores
the resulting signed coordinates at camera pointer +0x24/+0x26/+0x28.
The shipped P2 values 0, 904416, -1572864 therefore display as
0, 1766, -3072 exactly as seen in the user-confirmed HUD screenshot.
P2's three positional modes are 0 (absolute). Other presets may add the
base value to a tracked point or rotate a relative offset.

At 0x80018DB4–0x80018E40, the upper halfwords of channels 3/4 supply angles
to fixed-point sin and cos functions 0x80070960/0x800709E0 (the underlying
0x80071084 lookup has endpoints 0 and 65536). These calculate the direction
vector. Channel 3 is yaw in the X-Z plane, channel 4 is pitch. A full
angular cycle uses 65536 upper-halfword angle units; do not treat these
as degrees or as the older ASCII xFacing/yFacing/zFacing fields.

At 0x80018ED8–0x80018EE8 the signed high halfword of channel 5 is increased
by 300 and passed to 0x8005C760; its actual CTC2 instruction writes the GTE
H (projection screen distance) register. Thus this is a projection zoom
parameter, not a physical distance between two positions. Some records
calculate it relative to the tracked target. Preserve native clamping.

Channel offset +4 is mode, +5 is target ID, other bytes describe
tracking, clamp and smoothing behaviour. At 0x8001848C, flag 0x02000000
in the word at +4 activates range clamping against +0x0C/+0x10;
0x01000000 activates dead-zone behavior using +8. These are deliberately
not writable through this prototype. The six base values are not
necessarily the final current camera values.

The 12-byte record tail and transition timing have not been mapped
completely, so Transition is not exposed by this codec. The actual
transition timer is also supplied by callers such as 0x80019098 and
0x80019100 (global camera state +4/+0x1B0/+0x1B4). Do not assign a
camera.dat field to a tail offset merely because a value looks similar.

A surviving initialization path 0x8001C904–0x8001C918 writes constants
500, 670, 9180 (matching the M004 facing triplet in the supplied
camera.dat). This links the older data to the code's history but does
not prove the 30 ASCII rows map to 76 retail presets.

## Versioned DBGC payload

A new body within the original camera save envelope. Fixed-size slots
are intentional: they allow O(6) lookup per decoded preset with no
variable-length parsing or per-frame allocation.

| Payload offset | Length | Content |
|---|---:|---|
| 0 | 2 | Native CRC-16, over bytes 2–2047 |
| 2 | 2 | Native save version 0x0138 |
| 4 | 4 | DBGC magic |
| 8 | 1 | Custom format version 1 |
| 9 | 1 | Preset count 76 |
| 10 | 2 | Reserved zero |
| 12 | 76 | Per-preset six-bit edit masks |
| 88 | 1824 | 76 x 6 signed 32-bit values (24 bytes per preset) |
| 1912 | 136 | Reserved zero |

Unselected value slots are canonical zero; a selected zero is a real
override. The fixed table stores only requested overrides logically,
although the fixed-size native card note always consumes 2048 bytes.
All 456 primary words fit; 136 bytes remain reserved for later metadata.
A new body format version is required to add fields.

`tools/camera_override_note.py` creates and reads this custom envelope,
can evaluate overrides against the verified retail records, and can
create a disposable card copy by adding an experimental WCWCAM note
to a canonical free block. It refuses to overwrite an existing WCWCAM
or destination file. The game-derived icon template stays local. No
working memory-card entry or game asset is committed.

```sh
# Example input JSON is raw native integers, not degrees or HUD units.
# Use only in an offline test until safe UI conversion/range checks exist.
printf '{"2":{"x":65536}}' > edits.json
python tools/camera_override_note.py pack edits.json test-payload.bin
python tools/camera_override_note.py verify-defaults SLUS_009.63 test-payload.bin
python tools/camera_override_note.py test-card-copy Mayhem.mcd test-payload.bin Mayhem-test.mcd
```

## MIPS prototype and code budget

`tools/camera_override_apply_mips.py` emits a 104-byte MIPS-I leaf function
which accepts preset ID, decoded record pointer and validated payload
pointer. A null pointer or invalid preset ID returns immediately.
It writes only requested channel base words at offsets 0/24/48/72/96/120.
It assumes the payload was validated once before publication; it does
not validate CRC per camera frame.

The separate 96-byte wrapper reproduces the original index table lookup
and calls the original 0x80016B00 unpacker before invoking the leaf.
Total wrapper+leaf: 200 bytes, plus a proposed 8-byte redirection at
the old entry. This is a code-size measurement, not a verified free
code region. No fixed payload address or patch cave is assigned.
The wrapper preserves the native unpacker's return pointer and stack.

Offline verification: `python tools/test_camera_override_note.py`.

- Eight test groups pass.
- 4,864 preset/mask combinations (76 x 64) execute the emitted leaf
  instructions with modeled R3000 load and branch delay slots.
- Every actual decoded retail record is checked for write confinement.
- The integrated wrapper executes the original unpacker for all 76
  presets with overrides both on and off (152 wrapper runs); stock bytes
  and return pointer are preserved when off.
- Invalid header/CRC/format fields, nonzero reserved bytes, inactive
  slots, disabled state and out-of-range IDs are rejected or no-op.
- The supplied Mayhem.mcd is independently inspected, then an experimental
  note is added in memory to block 3. All stock save bytes and CRCs remain
  identical; only its directory entry and free block change. The original
  file is not modified. A second insertion is rejected.

## Payload storage candidate

The general allocation function 0x80071ED8 accepts a name, size and
flags. The low four flag bits select an arena from 0x800AE1A0;
0x10 changes allocation direction and 0x20 selects an alternative
search routine. The task creator 0x800157B8 already uses this allocator.
Use a genuine named allocation, not an arbitrary apparently empty RAM
address, after the allocation lifetime is established. The data buffer
is separate from reclaimed executable code.

`tools/inspect_mayhem_heap.py` walks the allocator's free list starting
at the arena-0 sentinel (0x800FDB28 in the supplied dumps). The low
16-bit tags 0x4253 and 0x4246 identify the sentinel and free blocks.
Forward/reverse links, block sizes and RAM bounds are checked.

| Dump | Total free-list block bytes | Largest block size |
|---|---:|---:|
| Nitro | 207296 | 200848 |
| Mayhem | 207000 | 201064 |
| Slow | 72976 | 60336 |

All snapshots have ample space for a 2048-byte allocation (even allowing
allocator overhead). This is not proof that a particular allocation
survives arena/menu transitions or future peak memory usage. A safe
allocation lifecycle, persistent pointer slot, and resident code
location still need verification. Never use snapshot free addresses
as permanent storage.

## Remaining before an in-game PPF

1. Establish stable resident allocation and pointer lifecycle through
   game transitions; do not alias the existing options/career data.
2. Establish card task setup, entry enumeration, completion/failure
   handling and atomic validated pointer publication. The load/save
   task callbacks exist in retail, but no active camera-type caller
   has been proved.
3. Map safe UI conversions/limits and transition control. Invalid
   extreme raw values used in offline tests must never be sent to a
   running game.
4. Integrate with the user-tested DBGMNU version and verify the exact
   original patched bytes. Publish a reversible PPF only after the
   memory placement and actual game integration have been tested.
