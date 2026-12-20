# Camera debug editor — USA retail trace (2026-12-20)

## Inputs and verified revision

All three user-supplied extracted retail executables matched the hashes in
`tools/prepare_recomp.py`. No original executable, asset, or RAM dump is
redistributed or modified by this research.

| Module | Bytes | Runtime base |
| --- | ---: | --- |
| SLUS_009.63 | 974848 | 0x80010000 (0x800-byte EXE header) |
| GAME.OVR | 314244 | 0x800B08E0 |
| FLUFF.OVR | 314916 | 0x800B08E0 |

GAME and FLUFF occupy the same overlay address range at different times.
All addresses below are virtual PS1 RAM addresses, not BIN offsets.

## Confirmed HUD hooks

| Module | Address | Observation |
| --- | --- | --- |
| GAME | 0x800B5610 / 0x800B5618 | Read shared flags, mask 0x1000 (momentum display) |
| GAME | 0x800B56F8 / 0x800B5700 | Read shared flags, mask 0x2000 (stamina display) |
| Main | 0x8009CFB4 | Shared cheat flags |
| Main | 0x8005D640 | Existing text formatter used by both HUD paths |
| Main | 0x80040D04 | Existing left-aligned text drawing wrapper |
| Main | 0x80040D98 | Existing centered text drawing wrapper |
| GAME | 0x800B57C8 / 0x800B57E4 | Font setup and drawing configuration after player HUD loop |

Left-aligned and centered wrappers offset their coordinate arguments by
256 horizontally and 120 vertically. The post-loop location is a candidate
for later injection; it is not yet a validated free site or code cave.

## Previously unidentified camera memory-card support

The main executable contains the following strings:

| RAM | File offset | Meaning |
| --- | --- | --- |
| 0x800110C4 | 0x18C4 | Camera.dat loading message for memory card slot |
| 0x800114A4 | 0x1CA4 | WCWCAM camera save filename |
| 0x800114AC | 0x1CAC | WCW Camera Note title |
| 0x8008AFB0 | 0x7B7B0 | Pointer to the camera loading message |

The code at 0x800285EC–0x80028660 sets the camera note data length
to 0x800 bytes, copies its filename and title, stores version 0x0138
as a halfword at buffer+2, and stores the result of the checksum
routine 0x80072780 at buffer+0. The checksum input is buffer+2 for
length minus two. The load task at 0x80028858 dispatches type 4 to
0x8002893C (length 0x800); its common validation path at
0x80028A04–0x80028A3C checks the version and checksum.
The FLUFF overlay materializes the load task address and passes it to
the task creation routine at 0x800157B8 at several memory-card call sites
(e.g. 0x800C6660, 0x800C6670). The inspected callers pass other save types;
camera-specific invocation and payload format have **not** been proven.
Do not conclude there is an accessible retail camera editor or a
working camera password based on these strings alone.

## Preset data and RAM discovery

The indexed DATA.BIG member camera.dat is 1122 bytes at archive offset
7466912. The extracted original file was not included with these
executables. The user's transcribed table has 30 named rows and eight
numeric columns, with one anomalous ninth numeric value in M005.
Do not silently discard that value or assert what the game parser does.

Four distinct known preset signatures (Joys, Tur4, M008, P009) were
searched in the three verified binaries as contiguous signed 16-bit,
signed 32-bit and two mixed-width layouts, plus names. No matches.
This does not exclude other representations, padding, compression,
or runtime-loaded records.

To locate the actual runtime table, capture the raw 2 MiB main RAM range
0x80000000–0x801FFFFF during an active match. An emulator save state is
not the same as a raw RAM dump.

```sh
python tools/trace_camera_debug.py --extracted /private/retail --out static.json
python tools/find_camera_ram.py --ram gameplay-ram.bin --out camera-ram.json
# Optionally search all well-formed rows from the original extracted table:
python tools/find_camera_ram.py --ram gameplay-ram.bin --camera-dat camera.dat --out full-camera-ram.json
```

Run read/write breakpoints on candidate locations to distinguish a source
table from a cached text copy and live camera state. Determine the active
preset and per-frame camera update, then examine SELECT edge detection
and input ownership. SELECT is used in front-end paths and must not be
globally remapped. Right-stick support in gameplay is unverified.

Intended gameplay-only controls: SELECT toggle; D-pad up/down choose
parameter, left/right decrease/increase; L1/R1 previous/next preset;
Triangle reset; Square apply; Circle close. These are proposed, not
implemented. Preserve normal wrestling controls when the editor is closed.

## Verification and limits before RAM captures

Both scripts passed their synthetic self-tests. The revised static scan
was run against all three hash-matched uploads. At that earlier stage no PPF had been generated;
no runtime camera address, input hook, code cave or emulator behavior
has been validated. A PPF builder should subsequently verify the original
disc revision, sector mapping, original bytes and patch application before
distribution. Static references and RAM signatures are research aids,
not executable patch addresses.


## Follow-up: actual Mayhem / Nitro RAM captures (2026-12-20)

Both original 8 MiB captures have a populated 2 MiB main RAM region at
the beginning and a zero-filled 6 MiB tail. The Mayhem capture has the
FLUFF overlay resident (99.5% byte match to the original); the Nitro
capture has GAME resident and the original momentum HUD instruction
block matches byte for byte. This is not a like-for-like gameplay
comparison, but both have the same shared camera structure and the
same verified position/projection conversion.

| Runtime field | Address | Mayhem | Nitro |
| --- | --- | ---: | ---: |
| View pointer | 0x800883C8 | 0x80088360 | 0x80088360 |
| X position (s16) | 0x80088384 | 582 | 0 |
| Y position (s16) | 0x80088386 | 1053 | 1766 |
| Z position (s16) | 0x80088388 | -3599 | -3072 |
| Look-at X (s16) | 0x8008838C | -575 | -926 |
| Look-at Y (s16) | 0x8008838E | -1081 | -2643 |
| Look-at Z (s16) | 0x80088390 | 8969 | 8908 |
| GTE projection H (s32) | 0x80099F80 | 300 | 813 |

The resident camera update at 0x8001B86C calls 0x80018D94 with
a0=0x80099E9C. Internal position channels are signed words at
0x80099E9C, 0x80099EB4, 0x80099ECC. The update shifts each right by
9 at 0x80018E84–0x80018EB0 before storing the three renderer coordinates.
All six position comparisons from both captures match exactly.
Two orientation channels at state+0x48 and +0x60 generate the look-at
vector; their relationship to the source file's xFacing/yFacing/zFacing
is not a one-to-one raw integer mapping. The projection word at state+0x78
has its signed high half plus 300 passed to 0x8005C760 (GTE H register)
at 0x80018EE4; both captures verify that conversion.
Do not label GTE H as the exact source-file Distance field without
tracing the preset parser. The unconverted camera.dat records and
transition-frame mapping are still unverified.

### Experimental camera HUD V1

The first proof-of-concept replaces only the existing momentum-print body
0x800B5624–0x800B56EF in GAME.OVR. Its original 0x1000 toggle (PRNTMMNTM)
remains; stamina and the main gameplay code are unchanged. The new body
displays two lines once per HUD update, using the original text formatter
and drawing routine. It does not write to camera state or consume
controller input; the normal momentum display is temporarily repurposed.
No assumed free code cave is used.

For a local USA retail raw BIN (preferred, verifies all three module
hashes and Mode 2 Form 1 parity, regenerates parity and emits PPF):
```sh
python tools/build_camera_hud_ppf.py --bin "WCW Mayhem (USA).bin" --out camera-hud-v1.ppf
```

For the hash-verified extracted GAME.OVR only (emulator test, no sector
integrity bytes; indexed LBA 112962):
```sh
python tools/build_camera_hud_ppf.py --game GAME.OVR --out camera-hud-v1-emulator.ppf
```
The latter generates a 265-byte PPF1, with a single 204-byte record at
raw BIN offset 265709164 (0x0FD6666C). SHA-256 of the data-only PPF:
68174cadbbf7dc44ef5e57db664937d992679569d0a015d77eba67f7fce461aa.
Use only on a copy of the exact USA retail disc; PPF1 itself does not
verify revision.

Enter PRNTMMNTM and start a match. Expected lines (example from Nitro
capture; gameplay values vary):
```
CAM 0 1766 -3072
AIM -926 -2643 8908 H813
```

Tests: four standalone instruction-level/PPF/parity self-tests passed
(`python tools/test_camera_hud_ppf.py`), including both snapshots,
suppression for secondary players and hidden HUD, branch continuation,
serialized PPF, and synthetic EDC/ECC repair. The exact HUD patch bytes
are verified against the original overlay and the Nitro RAM capture.
The actual disc was not accessible, so neither the full-disc builder
nor the in-emulator HUD has been tested on the original image. PPF V1
is read-only and experimental: SELECT input, editable presets, transition
frames, and mapping of pitch/yaw to the original file are still pending.
