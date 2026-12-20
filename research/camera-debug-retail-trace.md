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

## Verification and current limit

Both scripts passed their synthetic self-tests. The revised static scan
was run against all three hash-matched uploads. No PPF has been generated;
no runtime camera address, input hook, code cave or emulator behavior
has been validated. A PPF builder should subsequently verify the original
disc revision, sector mapping, original bytes and patch application before
distribution. Static references and RAM signatures are research aids,
not executable patch addresses.
