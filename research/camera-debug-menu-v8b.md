# Camera debug menu V8B – colour proof of concept (USA retail)

V8A was confirmed working in-game by the user. V8B retains its SELECT/X
behaviour and changes the colour of two existing strings; this is not
the full multi-page camera editor.

## Test procedure

- Use a clean USA retail BIN, or apply **V8A-Undo** first to the V8A-patched
  copy. Then apply **Mayhem-USA-Camera-Debug-Menu-V8B.ppf**.
- Fully restart the game; do not resume a pre-patch save state. Leave the
  Secret Areas GameShark code disabled while loading and playing matches.
- SELECT opens the custom pause screen. The temporary title
  "WCW Camera Note" should be yellow.
- X toggles the Basic coordinate HUD. SELECT resumes; the P/X/Y/Z line
  should now be cyan when enabled.
- Repeat the toggle, ensure the native HUD and START pause menu retain
  their original colours, and check clock, AI, entrances, tag/handicap,
  ramp/backstage and exit-to-menu. If testing the stock stamina debug
  display, verify it still works. No debug cheat is required for V8B.
- To restore stock from V8B use the corresponding V8B-Undo PPF. Do not
  stack different camera patches. These are data-only PPFs from the
  verified extracted GAME.OVR; the generator's --bin path performs
  retail disc verification and repair of touched EDC/ECC sectors.

## Native colour trace

The native text draw at 80040D04 calls 8006B0BC and then 8006AE14.
In the supplied gameplay RAM dumps, font callback pointer 80096754
is 800418CC. This reads the active drawing-context pointer at
800A16AC and takes RGB bytes from context +8/+9/+10. The callback
passes these to 80041998, which halves each channel for PS1 textured
polygon modulation. Dump context values include RGB FF FF FF.

V8B saves and zeros the blue channel around the title draw (yellow
from stock white), then restores it before the next native task yield.
For the live camera HUD, it saves and zeros red (cyan from stock
white), draws, then restores red before the original HUD continuation.
Other colour channels and the fourth byte are not modified.
The native renderer and SLUS executable itself are not patched.
Actual hue depends on the active context's remaining two channels;
the test relies on the same white text context used by V8A.

The existing momentum-debug block is extended backward by one
instruction (the retired momentum t3 base calculation) and forward
by compacting the stamina display's stock guard. The new payload
occupies 800B560C–800B5707, and the 13-instruction stamina guard
at 800B5708–800B573B retains the original decisions. Its drawing
body 800B573C and skip target 800B579C remain byte-identical. The
old t4 value is dead on the early skip path; it is restored on the
body path. The native HUD cleanup at 800B5B68 is untouched.
The pause task uses s0/s4 as temporary registers (overwritten
before next native use); the HUD uses s0/s1 (s0 reinitialized at
800B5CA4 and s1 overwritten before its next read at 800B4840).
The private 64-byte HUD stack and V8A pause lifecycle remain.

## Verification

20 instruction-level tests passed across V8B, V8A and V4, including
32 stamina flag/visibility combinations, the native pause gates,
one-shot SELECT/X handling, exact restoration of original colour
bytes, null camera pointer, unchanged stamina draw body and native
HUD cleanup, and original overlay patch/undo round trip.
Native callbacks are modeled; the actual emulator rendering and
gameplay still require user validation. No camera preset or position
writes have been added. More colours, status rows and navigation
remain subsequent work.
