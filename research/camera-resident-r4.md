# R4 — automatic / preset lock (USA retail)

Status: offline verified; the project owner confirmed locking and editing all 76 presets in-game. The combined standalone patch has been verified offline against the staged installation.
R3 was user-confirmed: editing the active preset affects the picture, but
choosing another editor ID does not change the active camera. R4 adds a
separate **lock state**, not a permanent write to the native selector.

## Install and controls

For a clean, unmodified USA disc, use the [standalone R4 patch and full undo](dbgmnu-standalone-r4.md). The instructions below are for the legacy incremental patch only.

Apply R4 directly to a backup of the working **V8E + R2 + R3** USA
SLUS_009.63 MODE2/2352 disc. R4 undo restores exactly R3 (not stock).
Cold boot; do not use an old save state. Disable the Secret Areas
GameShark code before loading the match.

For this test the mode switch is integrated into the existing CamEdit
page, instead of a separate duplicate mode submenu. SELECT, DOWN, X
enters CamEdit. Its first row reads **AUT P2** (or the native current ID).
LEFT/RIGHT selects any of P0–P75. X on that row switches to **LCK P2**.
When locked, LEFT/RIGHT changes the actual locked preset immediately upon
resuming. X again returns to Automatic. The six parameter rows, reset
one/all, yellow highlight, magenta title, HUD ON/OFF, Triangle back and
SELECT resume remain as in R3. Reset clears edited parameter masks, not
lock mode. Reopening CamEdit while locked selects the locked ID; when
automatic, it selects the stock current ID. The gameplay HUD displays
the chosen lock ID while lock is active, otherwise the stock ID.
There is no key polling in the camera task.

Lock and preset edits live in RAM, reset on cold boot. Lock is ignored
in front-end mode; the stored choice remains for a later match until
disabled or rebooted. No memory-card changes, Freeze or Free Camera yet.

## Camera trace and hook

- Native 80019158 (and the static candidate 800191A0) sets
  80099DF2 and calls the camera evaluator. 8001B574 updates camera each
  frame from task 17 (caller 8001C984), honoring native pause at 8009D16C.
- Automatic base evaluation at 8001B658 uses the native ID and target
  80099E0C (base+28), then scripted/transition blending writes the final
  144-byte six-channel result at 80099E9C (base+172).
- R4 hooks 8001B7A0, after those updates and before the final camera
  projection and conversion (80018D94 at 8001B86C).
- Both displaced operations are preserved: s2=80099DF0 and signed load
  of [s2+416] in v0. The R4 resident code checks front-end flag
  8009C460==0, published R2 pointer 80016BC8==801FF000, and mode byte
  801FF000 in 1..76. Zero/corrupt values or invalid pointer bypass R4.
- When locked, call native 800189E4 with a0=lock-1,
  a1=80099E9C, a2=1 (immediate evaluation; 8001848C's nonzero
  initialization flag takes the exact computed/clamped target instead
  of interpolating from the automatic pose afresh every frame).
  The native ID, automatic selector callbacks, timers and script flags
  are left unchanged. This deliberately suppresses automatic blending
  of final pose while locked, but preserves native tracking/clamps and
  screen conversion. Native render hold flags are not overridden.
  Special presets tied to entrance/cinematic objects can give unexpected
  framing in unrelated locations. Actual camera effects need runtime
  testing, including P47/55/56's special tracking modes.
- The HUD bypasses the native ID only for display of the valid lock byte.
  The actual stock selector remains in 80099DF2 for immediate recovery
  when Automatic is selected.
- Lock byte 801FF000 is within R2's private, boot-cleared 2048-byte buffer.
  R3 mask/value offsets are unchanged. This RAM header byte is not yet
  serialized; a future note serializer must canonicalize it.

## Code space

| Region (exclusive end) | Bytes | Purpose |
|---|---:|---|
| SLUS 800191A0–800191E8 | 72 | Resident camera lock hook body |
| SLUS 8001B7A0–8001B7A8 | 8 | Final-pose redirect |
| GAME 800CEF64–800CF000 | 156 | Selection/lock handling, mode label, HUD ID |
| GAME 800C5BA8–800C5CEC | 324 | R3 dispatcher replacement |
| GAME 800B578C–800B5794 | 8 | Lock format in previous R3 padding |
| GAME 800B9B7C–800B9B80 | 4 | Render branch |
| GAME 800B9C0C–800B9C14 | 8 | Automatic-format row |
| GAME 800B56A4–800B56AC | 8 | HUD effective-ID hook |

Resident 800191A0 is the unused alternate preset initializer (no direct
callers). GAME 800CEF64/EF98/EFCC are three independent character-state
predicate functions with no identified direct callers. Scans across
verified retail SLUS, GAME and FLUFF (resident references only for FLUFF)
checked direct jumps/branches, aligned pointer literals and low-half
start-address materialization. The three supplied 8 MiB RAM dumps contain
no aligned pointers into these ranges. This supports candidate reuse;
it does not prove absence of computed indirect calls. FLUFF isn't
modified. Both newly used regions remain experimental until gameplay
testing.

R3 and R4 changes are data-only PPF1; no raw sector EDC/ECC regeneration
without the full untouched BIN. Use an emulator test copy, not a burned
disc. PPF/undo byte-exact roundtrip restores R3, including boot/heap
and decoder. The build verifies the retail SHA-256 and exact R3 PPF bytes.

## Test

1. In a normal ring match confirm automatic P2. SELECT, DOWN, X;
   the first row is AUT P2. Move to AUT P12, press X to LCK P12,
   SELECT to resume. The HUD should indicate P12 and the actual
   view should change.
2. Without returning to Automatic, go ringside and return. The lock
   ID should stay P12. Test a second known preset, e.g. P38, with
   LEFT/RIGHT while locked; the camera should follow that choice.
3. Reopen CamEdit and press X on LCK to return to AUT, then SELECT.
   The game should now select the camera by location again (P2
   when settled inside the ring). Check normal START pause, CPU
   attacks, camera tracking and entrance/handicap/backstage.
4. Edit a parameter of the locked camera and reset it. Reopen the
   editor, verify locked preset/edited values remain accessible.
5. Test return to main menu and new match; disable lock before testing
   entrances if there is a context-specific glitch. If any regression,
   apply R4 undo and cold boot to the confirmed R3 build.

All 32 offline regression tests passed. Tests execute R4 menu MIPS, real hook instructions for all 76 IDs
against six native IDs, front-end, empty and invalid mode and missing
buffer guards, edited fields and wrap, HUD effective ID, exact undo and
static/RAM reference audits. Complex native camera evaluation is stubbed
in the hook test, so this is not a full-emulator gameplay result.

Run: PYTHONPATH=tools python -m unittest test_camera_resident_r4 test_camera_resident_r3 test_camera_resident_r2 test_camera_resident_decoder test_camera_override_note -v
