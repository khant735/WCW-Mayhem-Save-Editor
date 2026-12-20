# R3 — DBGMNU interactive preset editor

**Status:** instruction-level verified; user confirmed editing the currently loaded preset works. Selecting another ID in the editor does not force the game to switch its active preset (expected in R3); see R4 for experimental preset lock.
R2's P2/Y=2200 test was confirmed working by the user. R3 replaces that hard-coded
test value with editable RAM-only overrides.

## Installation

Use the USA retail SLUS_009.63 MODE2/2352 BIN already running the confirmed
**V8E DBGMNU + R2 P2 Test** (R2 includes R1). Apply the R3 Preset Editor PPF
directly on top; do not undo R2 first. Cold boot, not a save state. Disable
the Secret Areas GameShark code before loading the match. Keep an unmodified
backup. R3 undo restores the exact V8E menu and R2 P2 test startup, not a stock
disc. Both PPFs are data-only, emulator testing only; raw sector EDC/ECC is not
regenerated because the full untouched disc is not available.

## Controls

SELECT opens the native-pause-backed DBGMNU. UP/DOWN moves the yellow selection.
X (or LEFT/RIGHT on HUD) toggles HUD; X on CamEdit opens the editor. On entering
the editor the selected preset is the current native preset ID (fallback P2 if
invalid). LEFT/RIGHT on P cycles all 76 entries (P0–P75, wraps). UP/DOWN selects
a field. LEFT/RIGHT changes the selected field by one step:

| Field | Step | Interpretation |
|---|---:|---|
| X/Y/Z | 64 | Stock native position units (raw >> 9); bounds -16384..16383 |
| Yaw/Ptch | 256 | Native signed high-word units; wraps, not degrees |
| Zoom | 8 | Native projection base/offset high word; bounds -1024..1023 |
| Reset P | X | Clears all six overrides for selected preset |
| Rst All | X | Clears all 76 masks |

Triangle returns to DBGMNU root. SELECT closes from either page and resumes
normal gameplay. Inputs are exact single-button edges, not held-repeat/chords.
The menu does not write the active camera state, force preset changes, freeze
the camera or disable native tracking. The override becomes effective when
the native game next decodes that preset; depending on native caching, this
may require a location change and return. Edited presets stay in reserved
RAM across match/overlay changes but clear at cold boot. No card I/O.
The R3 menu preserves V8E's magenta title, yellow selection, red/green HUD
status when not selected, 12-pixel spacing, and separate HUD drawing code.

## Implementation and code space

| Region (inclusive start, exclusive end) | Bytes | Use |
|---|---:|---|
| 800B5708–800B579C | 148 | Menu entry, input scan, native cleanup |
| 800B9ADC–800B9C2C | 336 | Render and first six strings |
| 800C5BA8–800C5CEC | 324 | Root/editor navigation, resets |
| 800D6F2C–800D7008 | 220 | Bounded field editing, remaining six strings |
| 80057508–80057558 | 80 | R2 boot initialization, remove fixed test override |

First two ranges are V8E menu space. The latter two GAME functions are
statically unreferenced candidates, **not proven unreachable**. Scan of
resident SLUS and GAME finds no direct incoming jumps/branches or aligned
literal pointers; low-half match for 800C5BA8 is 8001431C materializing
800D5BA8, not the candidate. No aligned pointer into either new region
was found in the three supplied 8 MiB dumps. FLUFF uses the same virtual
addresses but is not modified. 800D6F2C appears to be a separate unused
pause display helper; its preceding routine 800D6E60 is retained unchanged.
Indirect/computed addresses and untested gameplay paths remain a risk.

No new heap reservation: R2's 2048 bytes at 801FF000..801FF7FF still hold
the override table. The menu uses a 256-byte local stack frame, including
an aligned 156-byte native decode destination; callee-saved s1, s2, s4
restored at cleanup. P2 Y begins at retail 1766 once again. Every write
updates one raw word and activates one mask bit; reset only clears masks.
Inactive raw slots are ignored and would require canonicalization before
serialization in a DBGC card note. Root editor entry checks the R2 pointer.
R1 decoder and R2 heap constructor are unmodified.

## Verification

Run `PYTHONPATH=tools python -m unittest test_camera_resident_r3 test_camera_resident_r2 test_camera_resident_decoder test_camera_override_note -v`.
26 tests including actual menu MIPS under a small R3000 instruction interpreter,
with native draw/yield/format/decoder callbacks modeled, actual R3 boot/heap
construction, and passing an edited payload through the actual resident decoder.
Six fields, bounds, P0/P75 wrap, reset one/all, HUD state, selection colors,
invalid pointer/ID, held/chord rejection, register/stack restoration, exact
PPF undo, idempotence, RAM pointer scan. Earlier all-preset/mask tests retained.
This is not a full PS1 emulator.

## Live smoke test

1. Cold boot a clean R3-patched test copy. Start a regular match with the
   Secret Areas GameShark code off. Confirm P2 Y=1766 when settled.
2. SELECT, DOWN, X. Expect P2 and its six base values, Reset P and Rst All.
3. DOWN twice from P2 to Y. RIGHT seven times: the base Y label should read
   2214. SELECT to resume. If the camera does not immediately change,
   leave the ring and return so the native decoder reloads P2.
4. Reopen and confirm the edit persists; reset P2 with Reset P and X.
   Switch to another preset and test changes separately. Rst All + X
   restores all stock presets on their next decode.
5. Test normal native pause, CPU attacks, handicap, entrance, ringside and
   backstage; return to main menu and play a second match. Verify reset
   behavior and that SELECT opens/closes without affecting gameplay.
6. Cold boot to verify edits are not persisted to disk/card. If any issue,
   apply R3 undo and cold boot to return to the confirmed R2 test.

Next stage after real gameplay validation: determine the safest refresh
mechanism for a currently cached preset, separate lock/freeze/free camera
controls, and validated memory-card load/save.
