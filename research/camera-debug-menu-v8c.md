# Camera debug menu V8C – compact navigation test (USA retail)

V8B was confirmed working in-game by the user. V8C tests a navigable
two-page menu, reclaims both original debug displays, and preserves the
tested native pause lifecycle and read-only Basic P/X/Y/Z HUD. It does not
yet implement any camera writes.

## Test procedure

1. Start with a clean USA retail BIN (SLUS_009.63). If using the V8B-patched
   BIN, apply V8B-Undo first. Do not stack camera patches.
2. Apply Mayhem-USA-Camera-Debug-Menu-V8C.ppf with PPF-O-Matic. Restart
   the game completely. Disable the Secret Areas GameShark code during
   match loading and gameplay; earlier stalls were associated with it.
3. During an ordinary match SELECT opens the custom pause menu. The yellow
   native title "WCW Camera Note" is retained for this space-saving test.
   D-pad Up/Down cycles the two main rows. X or Left/Right toggles HUD:
   OFF / ON; ON means Basic P/X/Y/Z. Current selection is yellow; nonselected
   HUD OFF is red and ON is green. Camera Mode is white when not selected.
4. Select Camera Mode and press X. Automatic is highlighted; Preset Lock,
   Freeze and Free Camera are grey placeholders (not selectable). X on
   Automatic or Triangle returns to the main page. SELECT resumes from
   either page. No hold or cheat activation needed.
5. Check the cyan P/X/Y/Z display in gameplay only when enabled. Test repeated
   opening/closing, ordinary START pause, CPU attacks/movement, entrances,
   ring/ramp/backstage, tag/handicap, match clock, exit to main menu, and
   further matches. Native stamina and momentum meters should still work,
   but the old PRNTSTMN and PRNTMMNTM diagnostic text is no longer drawn.
6. If any regression occurs, apply V8C-Undo to the V8C-patched clean BIN,
   restart, and report the scenario. Do not continue from a pre-patch state.

## Code allocation

| Range (exclusive end) | Bytes | Function |
| --- | ---: | --- |
| 800B560C–800B5708 | 252 | Original combined display skip, V8B probe/HUD, scoped RGB drawing helper and HUD state |
| 800B5708–800B579C | 148 | Retired stamina display area, compact menu input loop |
| 800B9ADC–800B9C2C | 336 | Action dispatch, common table-driven renderer and strings |
| 800D6C34–800D6C98 | 100 | Unchanged V8B native pause gate |
| 800B5B60–800B5B68 | 8 | V8B HUD redirect |

The two original debug display regions provide 400 bytes total. The
shared renderer and dispatcher need a further 336 bytes, versus 660 bytes
in the earlier unpublished two-extra-range design. The core allocation
therefore shrinks from 912 to 736 bytes (176 bytes reclaimed by
simplification); 800C5BA8–800C5CEC remains untouched. Compact rows use a
12-byte fixed-stride table and alternate HUD text, so no separate status
draw is required. SELECT replaces a redundant Resume row; Triangle
replaces Back. No compression/decompression or runtime code copying.

Only one external direct branch (800B5584 -> 800B560C) enters the retired
debug display region in stock GAME.OVR. Stock execution bypasses both
display branches straight to 800B579C; the original loop continuation and
HUD cleanup remain intact. Neither the cheat flag storage nor actual
stamina, momentum, AI or camera state calculations are modified. The
legacy diagnostic displays are deliberately retired.

800B9ADC is a distinct 336-byte routine, preceded by a function return
at 800B9AD4, with zero statically identified callers. Direct
branch/jump/word-pointer scans of stock SLUS and GAME find no incoming
reference to the entire candidate range; no start-address low-half
materialization was found. Two GAME-resident memory captures have no
aligned pointers into it. FLUFF has a pointer at 800B34D0 to its own
800B9B4C and a local jump; it occupies the same overlay address space
only when GAME is not loaded. FLUFF is not modified. This is evidence
of a candidate, not proof that indirect GAME calls are impossible.
Runtime testing is mandatory.

Input trace: SLUS 80048B60 routine builds the logical mask at 8009E988
and 16 edge counters at 8009E580. The three supplied RAM dumps agree on
the physical-button table at 8009E788. Logical SELECT=1, Up=4,
Right=8, Down=16, Left=32, Triangle=0x400, Cross=0x1000.
The menu rejects multi-button chords, held repeats, and other keys.
The opening SELECT is consumed via the one-frame edge check.

Menu drawing preserves the entire original 32-bit colour word at
the active font context +8, retains its fourth byte during each draw,
and restores the word before yielding. V8B's cyan HUD logic remains
unchanged. Native cleanup is reached with saved s1/s2 restored.

## Verification

64 instruction-level camera patch regression tests passed, including six
V8C tests: navigation and status colours, SELECT from both pages,
wrap and chord rejection, ignored keys, stock pause gates and display
skip, and byte-identical patch/undo. Native draws/yields are modeled.
Actual emulator rendering, gameplay, and indirect call safety are not
confirmed yet.

Generated from the retail GAME.OVR and SLUS with matching SHA-256,
at GAME LBA 112962. Both PPFs are data-only (930 bytes each); a complete
disc image was not available to repair EDC/ECC. To build a fully verified
sector-repaired pair locally, run the generator with --bin against your
clean retail raw BIN. The --game path requires the matching --exe.
