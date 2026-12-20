# Camera debug menu V8A – USA retail integration test

## Test procedure

1. Start with a clean USA retail BIN (undo V4 or any other camera patch first).
2. Apply **Mayhem-USA-Camera-Debug-Menu-V8A.ppf**. It is a data-only PPF
   generated from the verified extracted GAME.OVR because the full disc is
   not present in this workspace. For sector-integrity-correct output,
   run the generator using `--bin` against your clean disc; it verifies
   all three retail files and regenerates touched EDC/ECC.
3. Do not enable the Secret Areas GameShark code during match loading/gameplay.
4. Start a normal match. SELECT once should pause it and display the
   stock text "WCW Camera Note" at the upper left (temporary debug title).
5. X toggles the Basic P/X/Y/Z HUD. SELECT again should resume. The Basic HUD
   should persist in live gameplay if enabled; open the menu again and
   press X to switch it off. No cheats are needed.
6. Verify START still opens the original pause menu and its original
   options function. Test SELECT again after using START.
7. Check match clock, CPU movement/attacks, handicap/tag modes, ramp/backstage,
   entrances and exit-to-menu. Test holding SELECT and X, and SELECT with other
   buttons. The task uses native one-frame action counters; input cadence and
   first-press behaviour need actual emulator validation.
8. To restore the original executable, apply the matching undo PPF to a
   disc patched only with V8A. Do not stack V4 and V8A.

This is the first independent pause-screen proof of concept. It is not yet
the complete navigable multi-page camera menu. The only adjustable setting is
the existing Basic HUD on/off. Triangle/navigation, camera modes, preset
selection, Detailed HUD and free-camera controls are not implemented here.

## Implementation

The original pause gates in GAME.OVR 800D6C34–800D6C94 are compacted to add
a SELECT probe while retaining the four original checks and special-case
call. Normal path rejoins 800D6C98, with that instruction unchanged.
The final jump delay slot at 800D6C98 is safe (copies fp into v0).
Native START polling, stock menu dispatch and cleanup remain intact.

The confirmed former momentum-debug region 800B5610–800B56EF holds 204
bytes of executable code, the original V4 P/X/Y/Z format and one
initialized state byte. Old momentum drawing is bypassed; the existing
stamina path, normal HUD, and actual HUD hide/exit cleanup at 800B5B68
remain untouched. The same post-HUD hook as V4 draws coordinates using a
private stack frame. The native pause task runs the debug screen and calls
native suspend 8002CEA4 and native cleanup/resume via 800D6DDC; no
individual player/AI state is patched.

Input SELECT counter at 8009E580 and X counter at 8009E5B0 are calculated
from the retail input table (indices 0 and 12); raw port-1 button mask at
8009E988 must equal 1 on initial open, avoiding chords. Native pause
already uses a one-frame action counter. The pause task yields between
draw/input passes. V8A uses the game's existing static "WCW Camera Note"
string at 800114AC as a temporary title rather than overwriting an
unverified region with new strings. Display layering, one-frame input
counter cadence and actual pause/resume remain emulator-test requirements.

## Verification

- Retail GAME.OVR SHA-256 checked against the previously indexed build.
- Five instruction-level test cases passed, including 32 stock gate
  combinations, SELECT/X/close, held closing SELECT, chord rejection,
  null camera pointer, write confinement and exact patch/undo round-trip.
- All nine previous V4 instruction tests continue to pass.
- No actual game boot or emulator test was performed in this workspace.
- No camera position, script, or preset memory is written by V8A.
