# Camera debug editor — USA retail trace (2026-12-20)

> **Current baseline:** V4 passed the owner's retest after disabling the Secret Areas GameShark code. V5–V7 remain experimental and are not needed for the next development phase. V7 remains withdrawn; if switching from it, restore a clean retail image or use the V7 undo on its data-only patched copy. Never leave the fixed-address Secret Areas cheat running during gameplay. See the latest diagnostic section.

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


## Follow-up: C reconstruction, retail preset table and SELECT

The saved `WCW-Mayhem-RECOMP-main.zip` and `WCW-Mayhem-RECOMP-recomp.zip`
are identical reference source revisions (commit 7d75604c6a3fb432bc47da30eef47838ba65e9f9);
both target PAL SLES-02193. Their generated game code is git-ignored and
absent. The previously generated USA PSXRecomp Code-Research archive was
not accessible in Library or Drive this turn. Thus the following C is
a targeted manual reconstruction from the SHA-256 verified USA MIPS,
not a claim to have inspected that missing generated C output.

### Compiled camera descriptors

* 0x80016B00: zero/literal run decoder. The high bit in each tag selects
  literal bytes; otherwise it emits zeros. Low seven bits are run length.
* 0x80016B8C: reads indexed u16 offset at 0x800891DC, adds it to
  compressed source base 0x800885C0, decompresses 0x9C (156) bytes.
* 76 consecutive u16 offsets (0x800891DC–0x80089273) decode 76 descriptors.
  Each of the first 75 records consumes precisely the range specified by
  adjacent offsets; the final record ends one padding byte before table.
  The source is 3099 record bytes plus one zero padding byte; expansion
  is 11856 bytes. The entire compressed data and offset table are identical
  in the original EXE and both uploaded captures.
* 0x800189E4: decodes a descriptor and resolves dynamic channels. First three
  channel records use absolute values or relative/dynamic modes; each
  channel spans 24 bytes. The six channel records occupy 144 bytes, followed
  by a 12-byte trailer. Do not equate that trailer with camera.dat columns
  until traced. Source names are absent, and 76 internal records cannot
  simply be mapped by index to the 30 named camera.dat rows.

| Field | USA location |
| --- | --- |
| Current descriptor index (byte) | 0x80099DF2 |
| Destination descriptor index (byte) | 0x80099DF3 |
| Current resolved descriptor state | 0x80099E0C |
| Interpolated/rendered state | 0x80099E9C |
| Camera mode (word) | 0x80099F4C |
| Active transition remaining | 0x80099FA0 |
| Active transition total | 0x80099FA4 |
| Transition source index | 0x80099FA8 |

0x80019158/0x800191A0: set current descriptor and resolve it.
0x80019098: initiate transition/temporary camera with descriptor and hold
timer. 0x80019100: takes source index, destination index, transition
duration, hold timer; sets remaining and total duration to the same value.
0x8001B6B0 subtracts elapsed time and 0x8001B70C calls interpolation
routine 0x80018F14. The engine counts elapsed timer ticks; correspondence
to camera.dat TransitionFrames is not yet verified.

Nitro capture: current descriptor 2, destination 73, mode 2, both
transition counters zero. All three static position channels of record 2
match the current interpolated channels exactly, showing the compiled
table is actually used. Mayhem front-end capture: current/destination
1, mode 0; live positions differ from its initial descriptor while
still matching the renderer conversion.

### SELECT controller path (USA)

0x80048B60 reads controller status via 0x8006CC3C. The default raw masks
at 0x8008E338 start with 0x0001 (SELECT) and 0x0008 (START), matching
standard PS1 controller button bit positions. The game copies these
masks to 0x8009E788 per pad; 0x80048C0C tests each mask and increments
the corresponding 32-bit held counter at 0x8009E580 + padSlot*0x40 +
buttonIndex*4; it resets a released button to zero. The query at
0x8003B834 reads the count. SELECT is index 0, so count == 1 is a
candidate press edge, not a held repeat. The default L3/R3 mask slots
are zero; this does not prove right-stick motion is unused.

0x80014D84 reads player-to-pad mapping at 0x8009CC7C + player*2 and
constructs the mapped player mask at 0x8009ACE0 + player*0x44.
0x80014EA4–0x80014EC0 tests button index 0 and ORs **0x1000**.
0x80014E84–0x80014EA0 tests button index 1 and ORs **0x2000**.
GAME 0x800B6158–0x800B6160 attaches each player to controller struct
0x8009ACA0 + player*0x44; GAME 0x800B69DC reads its +0x40 mask.
Nitro snapshot has player-one slot 0 and SELECT counter zero; front-end
snapshot has slot -1. A gameplay-only edge-triggered SELECT hook can
use the mapped slot's counter, with care about task cadence and normal
controller input. This does not prove SELECT is unused in all contexts,
or that a toggle can yet be installed safely.

Hardware bit definitions reference: https://psx.wiki/hardware/controller/protocol/

### C verification

```sh
cc -std=c11 -Wall -Wextra -Werror -O2 tools/camera_retail_trace.c -o camera_retail_trace
./camera_retail_trace SLUS_009.63 Mayhem.bin Nitro.bin
```

Built with zero warnings. Decoder self-test (literal/zero and truncated
input) passed, all 76 records decoded with exact boundaries, both
snapshots matched position/projection conversion, and Nitro descriptor 2
matched its resolved position channels. Existing HUD patch's four tests
still pass. No original ROM, descriptor bytes or RAM distributed.
No new PPF/SELECT patch has been made yet; runtime input ownership and
safe injection must still be verified. The original camera.dat parser
and named preset mapping remain unresolved.


## Follow-up: original USA PSXRecomp archive supplied (2026-12-20)

The user provided the private `WCW-Mayhem-USA-PSXRecomp-Code-Research.zip`
(SHA-256 4eb46e2ab37f016c5720154dbab6dfd27b8cf07d735f5c7cc47e0f318cd5beb8;
357 members). The generated code is research output, not build-ready
original C source. It was inspected directly and not redistributed.

The following generated C functions were located and their annotated
instruction words compared with the verified original executable bytes:

| Main C shard | Function entries |
| --- | --- |
| 04 | 80014D84 |
| 07 | 80016B00, 80016B8C |
| 10 | 800189E4 |
| 11 | 80018D94, 80018F14, 80019098, 80019100, 80019158, 800191A0 |
| 15 | 8001B574 |
| 64 | 8003B834 |
| 72 | 80040D04 |
| 82 | 80048B60 |
| 110 | 8005C760 |
| 112 | 8005D640 |

All 1,267 distinct annotated instruction words across these 16 functions
matched. The HUD region (0x800B5610–0x800B56F7) in
`game/broad_static_c/GAME.analysis.exe_full_03.c` had another 45
annotated instruction words matching GAME.OVR. In main shards 30 and
141, another 86 annotated words within the SELECT branch and trig routines
matched. Total checked: 1,398, zero differences. These counts cover
annotated words only, not all emitted instructions or all archive files.

The generated code corroborates the indexed 156-byte descriptor
decoder, resolved/interpolated channels, transition routines and
controller mapping above. The broad overlay emission also corroborates
the reused momentum HUD branch; it does not prove runtime safety.

### Newly verified yaw/pitch conversion

0x80018D94 uses the signed high halves of two angle channels:
yaw at 0x80099EE6 (state+0x4A), pitch at 0x80099EFE (state+0x62).
The helper routines 0x80070960/0x800709E0 use a 1024-step interpolated
trig lookup backed by a 257-word 16.16 quarter-wave table at 0x80097080.
The angles wrap at 65536 units per full turn (182.0444 units per degree).
The look-at vector is generated at a nominal radius of 12800 renderer
units from the camera position, not a raw copy of the three text-file
facing columns. 0x8001C9F4 subsequently consumes this aim point to
construct the view. The camera editor should update position and
orientation before the original renderer conversion, not just overwrite
the published look-at shorts.

| Snapshot | Yaw | Pitch | Reconstructed look-at |
| --- | ---: | ---: | --- |
| Mayhem | -957 (-5.257°) | -1747 (-9.597°) | -575, -1081, 8969 |
| Nitro | -804 (-4.417°) | -3668 (-20.149°) | -926, -2643, 8908 |

The updated `tools/camera_retail_trace.c` reconstructs the fixed-point
trig and aim calculations without embedding original table data. It
matched all six look-at components, all six position components and
both projection values across the captures exactly. The cardinal-angle
checks, decoder self-test, all 76 descriptor boundaries and four
existing HUD patch tests passed. The C trace also passed AddressSanitizer
and UndefinedBehaviorSanitizer with leak detection disabled (the
execution sandbox does not support LeakSanitizer).

### SELECT ownership and candidate injection point

In addition to the player input-mapping routine, a genuine SELECT
(index zero) query is present at 0x80025C2C, which is tested against a
held-count criterion and branches into an existing action. Several
FLUFF call sites also have candidate index-zero inputs. The gameplay
scope of the main branch has not been established. SELECT therefore
must not be regarded as globally unused. Button ownership needs
context gating rather than a global remap.

The call at 0x8001B86C is a confirmed publication point for resolved
camera state: it passes 0x80099E9C to 0x80018D94. This is a candidate
for applying persistent overrides while editing, provided the hook
preserves native code and call conventions and is restricted to GAME
and an active player slot. The camera flags also have a bit-3 path
that skips publication; it cannot be assumed to be a safe free-camera
mode. A safe executable space and frame cadence have not yet been
validated. No new writable camera patch was emitted in this pass.

Remaining: map the original 30 named camera.dat rows to compiled
descriptors where possible; determine whether the camera-note loader
can replace them; identify verified patch space and gameplay input
ownership; emulator-test the HUD and then implement bounded live
editing with restoration on exit.


## SELECT-only camera HUD V2 — 2026-12-20

An additional gameplay SELECT reference was traced to GAME.OVR
0x800BF54C. Its enclosing input routine reads the wrestler's mapped
mask and checks 0x800 (R2) before 0x1000 (SELECT). With an eligible other
wrestler, it sets that wrestler's local +0xB6 flag. At 0x800C37C4 a
subsequent animation selector reads the flag and picks the other
wrestler's animation data rather than its own. This strongly suggests
the SELECT+R2 opponent-taunt variant; the visible action is not yet
tested in an emulator. The SELECT query in main 0x80025C2C has also
been tied to Global Options (the same branch as Triangle). No
standalone SELECT gameplay action was identified, but the scan is not
proof that no indirect path uses it.

V2 replaces the original momentum HUD gate and body at
0x800B5610–0x800B56EF, 224 bytes, with a private state byte at
0x800B56EC inside the replaced region. A direct branch/jump scan of
the main executable and GAME overlay found no external direct
transfers into these overwritten instructions. Indirect transfers
and dynamic runtime scheduling still require emulator verification.

The first wrestler's HUD pass reads the player-to-pad slot, then
reads the **raw indexed button mask** at 0x8009E988 + slot*4 and
the SELECT held counter at 0x8009E580 + slot*64. The raw mask
is separate from the mutable wrestler input mask. The toggle
is armed only when SELECT is the sole button and count is 1.
It toggles on an all-buttons-released sample. If any other button
is observed during the hold (including R2, raw indexed bit 7), the
pending action is cancelled. Repeated HUD calls on the same poll
are idempotent. The code does not consume or alter the native
controller state or camera values. Invalid pad slots and HUD
suppression reset the private toggle; reloading GAME initializes
it off. The existing stamina branch at 0x800B56F0 is unchanged.
The momentum cheat display is temporarily replaced; PRNTMMNTM
is no longer needed to enable the camera display.

This 224-byte space permits a single line with the active preset
index and live position; compared with V1, the aim/projection line
was omitted to fit the input logic without an assumed code cave.
Example from the Nitro capture:
```
P2 X0 Y1766 Z-3072
```
At gameplay, tap and release SELECT alone to show/hide the line.
Check SELECT+R2 both simultaneous and sequential, as well as
normal R2 and stamina display. Full input ownership and cadence
are not verified: if the HUD does not sample the entire hold,
an unsampled combination or controller disconnect may behave
differently. The patch does not implement writable preset controls.

Binary: `patches/WCW-Mayhem-USA-SELECT-Camera-HUD-V2-Emulator-Test.ppf`
(data-only, 285 bytes, SHA-256
57310f5d95666be3df11f955ebc6fd29cd1fb03cada1ccbdb334ecd3aa863b35).
Its single 224-byte record starts at raw BIN offset 265709144.
Use a clean copy of the USA retail image, not V1 or another patch.

Prefer building a parity-repaired patch directly against the clean
2352-byte-sector BIN using the included builder:
```sh
python tools/build_camera_select_ppf.py --bin "WCW Mayhem (USA).bin" --out camera-select-v2.ppf
```
Or build the data-only emulator test from the original GAME.OVR:
```sh
python tools/build_camera_select_ppf.py --game GAME.OVR --out camera-select-v2-emulator.ppf
```

Tests: `python tools/test_camera_select_ppf.py` (five tests,
including 1,024 five-poll combinations with duplicated HUD calls,
R3000 load-delay and branch-delay handling, multiple pad slots,
negative coordinates, hidden HUD, pointer guard, exact PPF bytes).
The four V1 tests also pass. Original GAME.OVR SHA verified before
building. Not tested on an actual full disc image or emulator.
Writable camera state still requires a verified injection site and
a restoration/input-arbitration strategy.


### V2 undo patch

`patches/WCW-Mayhem-USA-SELECT-Camera-HUD-V2-UNDO.ppf` reverses the
285-byte data-only V2 emulator-test PPF. The original 224-byte range
was obtained from the SHA-verified USA GAME.OVR and the resulting
restored overlay compared byte-for-byte to the original (PASS).
SHA-256: d1478a5b43614610669fe69b68d53f926bf3e16bd11e1a2209b4c0309d37e35b.
Apply to a copy of the image with V2 data-only already applied. It does
not revert EDC/ECC changes from the parity-repaired full-disc builder
or an independently repairing PPF utility. For those cases use the
clean original disc image or regenerate the original sector integrity.


## V3: SELECT toggle correction — 2026-12-20

User emulator test confirmed V2 opens the HUD and correctly shows
`P2 X0 Y1766 Z-3072` during Goldberg vs Sting in Classic Nitro,
but a second SELECT press did not reliably hide it. User also
confirmed that SELECT and Triangle both go back one screen in the
main menu. The front-end code is not patched.

V2 required the HUD to observe the exact first pad poll (held-count
== 1), which may be missed when controller polling and HUD drawing
run at different cadences. That is a plausible cause, not a verified
runtime diagnosis. V3 tracks the observed SELECT state instead:
bit 0 = visible; bit 1 = pending clean tap; bit 2 = SELECT held.
It arms a new observed SELECT-only hold regardless of held count,
cancels if another button is observed during that hold, remembers
blocked chords even if the other button is released first, and
toggles once on all-buttons-released. It remains idempotent across
multiple HUD draws in the same poll. Short taps/chords entirely
between HUD samples remain a limitation; test with a short hold
and release, no other buttons down. Native pad and camera state
are unchanged. The writable camera editor is still pending.

New scripts: `tools/build_camera_select_v3_ppf.py` and
`tools/test_camera_select_v3_ppf.py`. Seven V3 harness tests passed
(including 1024 five-poll combinations with held counts advancing
by two, duplicate draws, repeated taps, long holds and chord
preservation while visible). All five V2 and four V1 tests also
passed. V3 fits the identical verified 224-byte overlay range;
applying it over the data-only V2 gives precisely the V3 bytes
from a clean original. The undo test restores the original
GAME.OVR exactly. Neither V3 runtime behavior nor full-disc
sector repair is emulator-tested.

| Data-only patch | SHA-256 |
| --- | --- |
| WCW-Mayhem-USA-SELECT-Camera-HUD-V3-Emulator-Test.ppf | edcf4b44db9be0452cc3796242ce98b76f5100dcbdedca1545d0ee8017be7236 |
| WCW-Mayhem-USA-SELECT-Camera-HUD-V3-UNDO.ppf | 0e140444e8ef6468e205127560ccb47a67395711719efb4cf260d67f2281e7d1 |

Both are 285 bytes. The original V2 undo also restores the same
224-byte original range. Use a clean USA image or data-only V2
copy, restart the game rather than loading an old emulator save
state with V2 code resident in RAM. If an external utility repaired
EDC/ECC, prefer a clean original image for undo. The full-disc
V3 builder can generate a parity-repaired patch from a clean image.


## V4: CPU behaviour regression and handicaps — 2026-12-20

User confirmed V3 toggles but reported CPU movement/attack stalls while the
camera overlay is visible; CPU grappling and running still occur. Also
reported that the overlay does not work in handicap CPU + CPU vs human
and other match configurations. V3 is superseded for testing.

Two structural issues in V3: the first wrestler's pad mapping
(0x8009CC7C) is not necessarily a human controller in these modes;
and private state was written into overlay code RAM on every HUD pass,
even if unchanged. Drawing within the per-wrestler loop also competes
with regular HUD drawing. These are plausible regression contributors,
not proof of the exact AI failure or an emulator-validated fix.

V4 bypasses the old momentum debug block at 0x800B5610 by jumping to
0x800B56F0 (stamina branch preserved). It runs the camera HUD once on
the normal HUD completion path: 0x800B5B60 originally jumped to
0x800B5C5C; it now jumps to 0x800B5618, then returns to 0x800B5C5C.
The original font selection at 0x800B5B58 and native scheduler/yield
call at 0x800B5C5C are preserved. Physical controller port 1 raw mask
0x8009E988 is read regardless of wrestler count or slot mapping.
SELECT alone toggles on release; observed chords cancel the pending tap.
State at 0x800B56EC is written only on transitions. Visible rendering
uses a private 64-byte stack frame, restores SP, and leaves the native
camera, wrestler, controller and AI fields untouched by injected code.
Native font calls still have their usual rendering side effects.
The mode which explicitly suppresses normal HUD bypasses this hook;
not all match-specific paths or controller disconnects are verified.

User-observed active camera IDs: ring P2; ringside P12/P19/P20/P41/P42/P50;
entrance ramp P38/P39; backstage P14/P15/P17/P18. These observations
are not a complete preset table. Camera lock, editing, freeze and free
camera remain pending until the read-only display is stable.

Data-only PPF records: 265709144 (224 bytes), 265710808 (8 bytes).
Both patches are 298 bytes. Original GAME.OVR hash checked.
Forward from pristine and data-only V3 produces identical V4 bytes;
V4 undo restores the original overlay byte-for-byte.

| File | SHA-256 |
| --- | --- |
| WCW-Mayhem-USA-SELECT-Camera-HUD-V4-Emulator-Test.ppf | 6ed7a950c9331475065e500e0583d5d42b5e70a848a1840c18593879c0da2358 |
| WCW-Mayhem-USA-SELECT-Camera-HUD-V4-UNDO.ppf | f6b519924688ba535d0f2c2c53b2068dd4e84fe27d40ed3b042c9d910559e36d |

Use a clean USA SLUS-00963 retail image and cold boot, not an emulator
save state containing older GAME code. The V3 undo alone cannot
restore V4's new hook. The V4 data-only undo restores both original
ranges, but cannot undo parity repairs by another utility. A full
2352-byte-sector BIN is not present here; the files are emulator-test
PPFs without EDC/ECC repair. To generate parity-repaired forward and
matching undo from a clean full image:

```sh
python tools/build_camera_select_v4_ppf.py --bin "WCW Mayhem (USA).bin" --out camera-v4.ppf --undo camera-v4-undo.ppf
```

Nine V4 instruction-harness tests passed, including all combinations
of tested wrestler slots and loop indices, SELECT chord handling,
1,024 input sequences, conditional state stores, maximum signed
coordinate width, stack restoration and original stack sentinel,
and exact PPF layout. All 16 earlier V1–V3 tests passed.
Actual emulator verification pending: compare clean, V4 off and V4 on
while standing still for 30 seconds; assess CPU strikes, movement,
grapples and running. Repeat in handicap 1 vs 2 and CPU-only modes
with physical port 1 connected. Test both menu-back and SELECT+R2,
ring/ringside/backstage changes and stamina debug branch.


## V5 diagnostic: CPU regression persists — 2026-12-20

User confirmed V4 now works in handicap CPU + CPU vs one human matches,
but CPU movement/attacks still exhibit the earlier regression.
Keep the physical port 1 path and post-HUD hook. The cause of the AI
regression is not confirmed by V4 or the static instruction tests.

The native HUD task entry 0x800B3308 is created by main code at
0x800143E0–0x80014410, with a 500-word stack request (0x800157B8
multiplies by four), nominally 2,000 bytes excluding process metadata.
HUD function frame is 872 bytes; the native formatter at 0x8005D640
takes 592 bytes before nested calls. V4 adds a 64-byte frame and draws
a variable-length string with one primitive per supported character.
This is not proof of stack overflow or render-budget exhaustion.

V5 is a deliberately reduced diagnostic, not the final camera editor:
displays P000–P255 in decimal at the same position, using integer
division and direct stack-local ASCII construction. No sprintf call,
no reads of XYZ, 32-byte private frame, four glyphs only, same pad
state machine, same camera-pointer guard and native draw call.
Does not patch any AI code. Native HUD/stamina path remains intact
except the same momentum debug block replacement as V4.
The physical port 1 toggle behavior is unchanged.

Nine instruction-harness tests pass, including all 256 preset byte
values and all prior toggle cases. Verified against original GAME.OVR:
clean -> V5 equals V4 data-only -> V5; V5 undo restores original
bytes exactly. Both raw BIN PPF files are 298 bytes; data-only,
without EDC/ECC changes. Cold boot a clean USA retail copy.

- patches/WCW-Mayhem-USA-SELECT-Camera-HUD-V5-Preset-Test.ppf:
  SHA-256 2c227b22abcf67ad1f918d60aeda3afd510388afa454e86456233a1d1d4130de
- patches/WCW-Mayhem-USA-SELECT-Camera-HUD-V5-UNDO.ppf:
  SHA-256 299adfee66eeb67e69b7c97e8a13017d419945c4c62c43e157b37168fafd2faf

In-game comparison: with the human stationary, test before SELECT,
while P### is displayed, and after SELECT hides it. Compare strikes
and locomotion in singles and handicap. If the regression disappears,
the removed formatting/longer glyph path becomes a suspect (the two
changes are not independently isolated). If it persists, isolate the
native draw call and state/hook/SELECT separately, and compare clean
retail including its native momentum display. No full console
emulator run was performed here. Full coordinate readout, preset
lock and free-camera modes are still pending regression resolution.


## Persistent CPU regression: V6/V7 isolation — 2026-12-20

User clarified that hiding the camera HUD does not restore normal CPU
behavior: only restarting the game does. This is consistent with a
persistent state change rather than transient extra rendering cost
alone, but does not prove corruption. It is not yet established
whether the V5 reduced readout has the same effect.

Existing unmodified Nitro RAM capture was rechecked. The scheduler
current-task pointer is 0x800994C8, and task ID 5 (HUD) is at
0x801BA768, suspended at 0x800B5CD8 with SP 0x801BAC38,
stack base 0x801BA7D0, top 0x801BAFB0, and intact guard
0x93458276. This is the clean baseline, not a faulty capture.

V6 always-on control: same V4 full P/X/Y/Z formatter and draw site,
but no controller reads or state writes; no SELECT needed. This
separates the always-on rendering path from input/state handling.
Four instruction harness tests pass. V6 data-only forward/undo
are 298 bytes. Forward SHA-256
4e41d816de2acb656d58f87be51fbc757f6cb84288a82cfb3dca10cccb4ba979;
undo SHA-256 fc8b224c0b7d982aec845ee475e8899645082fab4d84946e4fd0b0c6b80465dd.

V7 candidate: keep V4 full text and SELECT behavior, eliminate
ALL writes to executable overlay RAM by extending the HUD task
frame by eight bytes. Native prologue at 0x800B3308 changes from
addiu sp,sp,-872 to -880. The original load-delay NOP at
0x800B3424 initializes private stack local sp+872 to zero
(sb zero,872(sp)), without disturbing the preceding LWR or
following SWL/SWR. Native stack-local offsets are unchanged;
static stack-reference scan found no original access at or above
872 bytes. No return/epilogue exists on the native task loop.
The pad state is read/stored at this local slot, preserving the
V4 controller state machine. Renderer still uses its separate
64-byte inner frame. On task recreation the state resets.
No modified game AI instruction or persistent global is introduced.
Eight extra stack bytes reduce available headroom by eight; the
clean dump guard and stack bounds do not prove worst-case usage.

V7 data-only records (raw offsets): 265698960 (4), 265699244 (4),
265709144 (224), 265710808 (8). Each PPF is 316 bytes.
Forward SHA-256 2e51e26ff3221d5d71f5be590aa2243d3d5e6bc8b5d97c9d6bd0b55cf13e2126;
undo SHA-256 967a8785fc1e0d9c8bd4778f1f6a82244ed335fcbdd85aefc87cf315c7a7868a.
Nine V7 tests pass, with writes limited to private task/formatter
stack slots and stack pointer restoration, full readout and input
sequence tests. Both V6 and V7 forward from clean, V4 or V5
data-only match their expected overlay exactly; individual undo
restores original GAME.OVR. Use a clean cold boot for each test.
Only V7 undo covers the additional prologue words; never apply
V6 on top of V7 without undoing V7 first. No actual emulator test.

Try V7 first. If behavior persists, compare with V6 on a clean
copy without touching SELECT. Also check unpatched retail
with standalone SELECT. If neither resolves this, collect two new
RAM dumps from the same V7 match: immediately before first
SELECT, then after the failure while HUD has been hidden. A third
capture with the HUD still enabled is helpful if feasible. Existing
clean Mayhem/Nitro dumps cannot reveal newly introduced persistent
differences. Compare scheduler task lists, stack guards, native
controller masks, AI state, and code/data changes rather than
assuming the rendering function is responsible.


## V7 withdrawn: startup freeze — 2026-12-20

User reports the game now lags to 0 FPS before wrestlers enter the
ring. V7 is a regression and should not be used for play or further
feature development. Its additional changes relative to V4 are at
0x800B3308 (frame size) and 0x800B3424 (stack-state initialization).
These changes are suspects, not a confirmed explanation. The new
failure can occur before the user enables the HUD, so formatter
overhead alone cannot explain all observed symptoms. Do not load an
old emulator state to recover; it can retain the old patched code.

The existing V7 undo is a complete byte-range rollback for all
seven data-only camera HUD variants V1–V7, verified by generating
each modified overlay from the hash-verified retail GAME.OVR and
applying the V7 undo records. All seven results exactly match the
original 314244-byte GAME.OVR. A clean original disc is preferable
if parity repair was performed or other disc modifications exist.

New read-only script `tools/inspect_camera_regression_ram.py` reports
loaded patch fingerprint, overlay identity, native controller mask,
camera preset/pointer, font primitive count/capacity, scheduler task
IDs, saved PC/SP, stack bounds and guard words. Tested on both
previously supplied RAM captures: Nitro is retail GAME overlay with
17/17 intact task guards, Mayhem is not GAME overlay in that capture.
Synthetic copies of the Nitro capture with each of V1–V7 installed
are correctly identified. These are not new in-game reproductions.

Next action: cold boot a clean disc with camera PPF and other
experimental gameplay cheats disabled, verify normal entrances.
If baseline is good and V7 freeze can be reproduced, obtain one
raw RAM dump at 0 FPS without restarting. No speculative new patch
until there is evidence from the actual fault. If the dump cannot
be obtained, report whether the slowdown starts before any SELECT
input and whether a clean cold boot reliably resolves it.


## User slow.bin capture — 2026-12-20

New 8 MiB RAM dump (SHA-256
76b24cc19a55028ea499d7de6d643fcac74d8a18153f4fd9c545ff6839765c12).
The raw dump is not redistributed.

- All four patch ranges identify V7 exactly, not mixed or stale
  revisions. Compared 117,509 disassembled main words below
  0x80088800 and 38,445 GAME words below 0x800D72E4 excluding patch
  sites: zero unexpected differences. The GAME tail includes runtime
  data and is not treated as immutable code.
- Scheduler list has 17 tasks, all stack guards valid and saved SPs
  within bounds. HUD task 5 at 0x801D4DE0 is suspended at its
  normal yield return 0x800B5CD8; SP 0x801D52A8, stack bounds
  0x801D4E48–0x801D5628. V7 state byte at SP+872 = 0x801D5610
  is zero (camera text off at capture). Font count zero, capacity 160.
  These facts do not eliminate historical or in-bounds corruption.
- Four wrestler tasks (11–14) are present versus two in older
  Nitro capture. Active camera preset is P3 versus P2 in old
  capture. These snapshots are not phase/match-matched.
- Task 51 at 0x801F7F70 is suspended at 0x80031958: repeats
  0x80031940, calls 0x80076E0C, tests completion, yields if not
  complete. Sound subsystem enabled (0x800AEE88 = 1).
  Completion predicate checks whether 0x80097A20 is zero; it is
  0x800F6C30. Source file descriptor (stream +0x24) points to
  0x800FE218, whose +12 filename is zzspeech.big.
- Four stream queue counters at +0x34 are [8,8,8,4], four
  buffer state bytes (+0x44,+0x54,+0x64,+0x74) all 3; four
  outstanding handles 0xC5B through 0xC5E. Native routine
  0x80076738 checks completion via 0x80081F24 -> 0x80082624,
  clears completed buffer and increments counter +0x37.
  Thus the speech stream is active with four buffers awaiting
  retirement in this sample. An ordinary entrance speech could
  also exhibit this state. No proof of a permanent wait or causal
  involvement of the patch from a single RAM snapshot.
- Old clean Nitro gameplay capture has no active speech stream at
  0x80097A20. It is not an appropriate matched entrance baseline.

Extended read-only inspector to show V7 HUD stack state and speech
stream pointer, callback, source filename, queue counters and buffer
states. Ran on both real captures. Next capture should be from the
same stalled session, several real seconds later with emulation
running, to distinguish progress vs persistent wait; if already
restarted, a clean retail capture at the same entrance/match layout
is the alternative. Do not patch the speech completion flag or
skip audio waits without causal evidence. V7 remains withdrawn.

## New evidence: continuously enabled Secret Areas GameShark code

User reports Bret Hart entrance works normally when the old Secret Areas code 300E5990 0025 is disabled. Re-examination of slow.bin confirms old menu address 0x800E5990 contains 0x090E5425 while settings pointer at 0x800E7CDC is zero and GAME.OVR is loaded. The original disabled FLUFF.OVR menu word is 0x00040020; this location is reused during gameplay. The old clean Nitro gameplay capture has 0x34767468 at that address (different match phase). Continuous cheat writes therefore constitute a concrete confounder and risk, not a safe permanent unlock. This also offers a plausible explanation for the speech/entrance stall, but whether it accounts for earlier CPU movement/attack regressions is unverified. Before further camera development, cold boot with the GameShark cheat off, no stale savestate, and compare clean retail versus V4 full HUD in otherwise identical conditions. V7 remains withdrawn pending re-test. A separate one-byte FLUFF.OVR default PPF is provided for Secret Areas; it does not modify GAME.OVR or write gameplay RAM. See password-unlock-trace.md.

## User-confirmed V4 retest — 2026-12-20

After the Secret Areas GameShark fixed-address overwrite was identified, the owner was asked to retest V4 on a clean USA retail image with the code disabled throughout the match. The owner reported that it seems to work without issues. This establishes V4 as the current user-tested read-only camera HUD baseline; the earlier CPU/entrance failures occurred in a confounded test environment and should not be attributed conclusively to the HUD. It is not an exhaustive verification of every match mode or proof that all variants are faultless. Retain V4's full P/X/Y/Z display, SELECT release toggle, controller port 1, post-HUD hook, and existing undo. Keep V5–V7 archived as diagnostics rather than integrating their experimental changes. Next: trace camera preset application and automatic transitions before implementing preset lock, freeze and free-camera modes. No new executable changes in this update.
