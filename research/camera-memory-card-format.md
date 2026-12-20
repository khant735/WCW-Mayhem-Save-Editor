# USA retail WCWCAM memory-card research — 20 December 2026

Status: native envelope and CRC confirmed, activation and actual camera data
encoding not established. No PPF or modified memory card is supplied by this
research step. Keep the tested debug menu patch unchanged.

## Native camera-note path

The retail main executable contains the name at 0x800114A4 (WCWCAM), title
at 0x800114AC (WCW Camera Note), and a memory-card camera-loading message
at 0x800110C4, pointed to by 0x8008AFB0. The save and load branches below are
actual MIPS code, not merely strings. All addresses are PS1 runtime addresses.

| Address | Observed behaviour |
|---|---|
| 0x800283FC | Save task: a0 type, a1 supplied payload, a2 auxiliary argument |
| 0x800285EC–0x80028660 | Type 4: set length 0x800, copy name/title, set version at payload +2, compute CRC over payload +2 through +0x7FF, store checksum at +0 |
| 0x80028780 | Dispatch shared memory-card writer 0x80049DB4 |
| 0x80028858 | Load task: a0 type, a1 directory-entry selection, a2 destination payload, a3 auxiliary argument |
| 0x800114C0 | Load type jump table; index 4 points to 0x8002893C |
| 0x8002893C–0x80028964 | Type 4: 2048-byte payload, no section offset, loading message selector 12 |
| 0x8002899C | Start shared read 0x800497F4 with destination supplied by caller |
| 0x80028A04–0x80028A3C | Validate version 0x0138 and CRC |
| 0x80028AE4 | Type-4 error branch; status 16 if no status already set |
| 0x80028B20 | On success, only type 0 gets additional filename handling; type 4 has no camera-data parsing here |

The save writer at 0x80049E00–0x80049E24 copies the runtime regional prefix
at 0x800A354C and appends the supplied note name. All three supplied memory
dumps contain BASLUS-00963 at that address. Thus the expected full filename
is BASLUS-00963WCWCAM. The writer generates the ordinary SC save header
and chooses the number of icons from the supplied icon descriptors. Existing
retail notes use three icons and a 512-byte header/icon area; an actual
WCWCAM file has not been captured, so its exact on-card icon header remains
an inference from the shared writer, not a direct observation.

The 2048-byte camera envelope is independent of that outer header:

| Relative to payload | Size | Meaning |
|---|---:|---|
| 0x000 | 2 | Stored CRC, little endian |
| 0x002 | 2 | Version 0x0138, little endian |
| 0x004 | 2044 | Caller-prepared camera data (original encoding unknown) |

Neither the type-4 save nor load routine fills/interprets the opaque camera
data. It is not safe to assume an ASCII camera.dat file is the intended
payload simply because it fits.

## Activation and task callers

The callbacks are passed to the task-creation function 0x800157B8, rather
than direct JAL calls to 0x800283FC or 0x80028858. The first argument to
the callback is subsequently written to the task argument block by the
0x80015C10/1C/2C family. Treating the task ID as a save type would be wrong.

Split-address scan of original SLUS_009.63, FLUFF.OVR and GAME.OVR plus the
three supplied memory dumps found these static callback references. Checked
the subsequent argument stores in the PSXRecomp assembly.

| Save callback pointer low-half instruction | Type |
|---|---:|
| SLUS 0x80027E44 | 1 |
| SLUS 0x80028298 | 1 |
| FLUFF 0x800C67CC | 1 |
| FLUFF 0x800C6938 | 1 |
| FLUFF 0x800C7A58 | 0 |
| FLUFF 0x800C8410 | 0 |

| Load callback pointer low-half instruction | Type |
|---|---:|
| FLUFF 0x800C5DB0 | 0 |
| FLUFF 0x800C6660 | 2 |
| FLUFF 0x800C8344 | 5 |
| FLUFF 0x800CBDDC | 3 |
| FLUFF 0x800CC024 | 3 |

No direct jump target or aligned literal pointer to either task entry
was found in these binaries. No split-address callback reference was
found in GAME.OVR. The above identified front-end calls never pass type 4.
This is strong evidence that camera-note activation was disabled/removed
from the retail UI, but does not rule out an unrecognized indirect
dispatch or an earlier development build. No retail camera-loading
trigger or original serializer has been demonstrated.

## Checksum is fully reproduced

At 0x80072780 the game uses a reflected CRC-16 with polynomial 0xA001,
initial value 0xFBEA, and no final XOR. The two 256-byte tables start at
0x800976C0 (EXE file offset 0x87EC0). All 256 reconstructed table entries
match exactly. Unlike standard CRC-16/ARC or MODBUS, this game's seed is
0xFBEA; the check value for ASCII 123456789 is 0x28C4.

Verified against the supplied raw 128 KiB Mayhem.mcd. It has 13 free
blocks and two active Mayhem notes, each with three icons. None is WCWCAM.

| Note section | Size | Stored CRC | Calculated CRC | Version |
|---|---:|---|---|---|
| WCWOPT options | 128 | 9BB8 | 9BB8 | 0138 |
| WCWOPT created wrestler data | 5504 | A040 | A040 | 0138 |
| WCWGAM.A career | 384 | 4710 | 4710 | 0138 |

Read-only verification:
```sh
python tools/inspect_mayhem_camera_note.py Mayhem.mcd --exe SLUS_009.63
```
An isolated 2048-byte synthetic envelope passes the native checksum and
version rules; changing one data byte makes it fail. This is only a
checksum test, not a camera file accepted by the game.

## camera.dat versus the shipped camera engine

The supplied camera.dat is 1122 bytes, 30 named rows, and an eight-number
header layout; M005 has nine numeric fields. No original parser or
mapping from its names/rows to retail indices was established. Do not
silently discard that extra field.

The existing read-only preset decoder confirms 76 compiled records
(P0–P75), 156 bytes each (11,856 bytes uncompressed). The contiguous
native packed streams total 3,099 bytes, plus the 152-byte offset index.
Neither the full packed table nor the full unpacked table fits in the
2044 available data bytes. The camera record decoder at 0x80016B8C reads
both fixed addresses (0x800891DC and 0x800885C0), not a pointer to a
memory-card buffer. Its three direct call sites are 0x800180A8,
0x80018A18 and 0x80019468. Retail therefore needs more than creating or
renaming a memory-card note to make overrides effective.

## Integration proposal (not implemented)

Retain the original checksum, card I/O and save envelope. If no original
serializer can be recovered, introduce an explicitly versioned custom
sparse override format within the 2044-byte body, saving differences
from the verified retail defaults rather than duplicating all records.
Validate record IDs and field sizes, then apply overrides at the central
0x80016B8C decoder after its normal decode; this covers all three native
consumers without forcing the active preset. Automatic mode must
continue using stock preset selection.

Card I/O must run using the existing task lifecycle, in a context with
the memory-card subsystem initialized; not directly from the gameplay
HUD renderer. Preserve stock options and career load/save functionality.
Keep camera note title and DBGMNU title separate if a debug patch reuses
the original camera-note string. Only after semantic field mapping,
task caller verification, and save/load integration tests should a
reversible PPF and disposable test card be produced.
