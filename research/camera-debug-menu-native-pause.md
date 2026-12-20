# USA retail camera debug menu – native pause trace (20 December 2026)

Status: research milestone, not a new PPF. V4 remains the tested HUD baseline.
Sources: verified retail SLUS_009.63 and GAME.OVR, generated PSXRecomp assembly,
and prior clean Nitro gameplay memory dump. No changes to gameplay data yet.

## Native pause lifecycle

- SLUS 80014448–80014478 creates task ID 9, entry GAME 800D663C.
- GAME 800D6C34–800D6C98 gates pause polling on match state; normal player
  controller polling at 800D6CA4 and 800D6CF8 calls 8003B834 with action ID 1.
  Do not change the action mapping globally.
- 800D6CD0 / 800D6D34 sets native pause byte 8009D16C and saves controller ID
  at 8009A1DC; 800D6D60 calls 8002CEA4 to perform native pause setup.
- 800D6D78 prepares the menu; 800D6D9C–800D6DD8 dispatches through the
  menu descriptor table pointer at 8009A180, page index at 8008AB40.
  Page index -1 exits. 800D6DDC hides pause objects via 800D6E60.
- 800D6DF4 calls native resume 8002D070, then 800D6E00 clears 8009D16C.
  800D6E0C yields until next frame. Native pause setup/resume manages audio,
  timed tasks, and state; use these from task 9, not from the HUD draw hook.
- Native menu descriptors at 8008A9F0, with page zero callback 800D4B4C,
  item table 8008A930 (48-byte entries; title, resume, exit, layout). Do not
  overwrite native pages or permanently alter their pointers. A separate
  debug dispatcher can branch before 800D6D78 and rejoin cleanup at 800D6DDC.
- Camera task 17 calls 8001B574 at 8001C984. The native pause byte is read at
  8001B578; while paused it refreshes its time reference and skips normal
  camera processing. This avoids treating menu dwell time as camera motion.

## Actual camera presets

80019158 and 800191A0 both call 80018068 and store selected index to
80099DF2, then call 800189E4 (different third argument). This is not merely
a HUD label. 8001B654 reads that same index each camera update.

80016B8C uses 16-bit offsets at 800891DC relative to 800885C0 and calls
80016B00 to decompress **156 bytes**. Bit 7 of a control byte indicates a
literal run; otherwise the low seven bits count zero bytes. 76 consecutive
index entries (P0–P75) decode exactly, with each record end matching the
next offset. Last index starts at offset 0xBF9. The following bytes are
not further monotonic offsets. This is the runtime compiled camera record
table, not a direct line-for-line copy of the short camera.dat list.

The read-only decoder tools/decode_retail_camera_presets.py verifies retail
SHA-256, exact decompressed size, and consecutive boundaries. The native
format has multiple fields/modes, so the decoder deliberately exports
uninterpreted record bytes rather than guessing field names. P0–P75 are
valid table indices, not necessarily valid in every scene.

Camera pointer 800883C8 supplies signed position halfwords +24/+26/+28
(hex), with adjacent +2C/+2E/+30 candidates requiring semantic verification.
Do not assume the camera.dat row number equals P index, or write arbitrary
transition/facing/distance fields until the native consumers are traced.
Transition Frames describes interpolation duration, not a speed multiplier;
runtime units and actual tick rate still need confirmation.

## Debug menu integration contract

- Single SELECT press opens debug menu during safe match state; SELECT
  closes from any page; Triangle returns one page; X confirms.
- Separate menu state and native START pause behaviour. Native pause task
  owns the menu; gameplay must not see menu navigation inputs.
- D-pad up/down moves selection, left/right adjusts parameter; L1/R1 larger
  steps. Edge-trigger and consume the opening SELECT; no held-repeat toggles.
- HUD Off/Basic/Detailed remains independent of menu visibility, with Basic
  retaining V4's read-only P/X/Y/Z. Mode options Automatic, Preset Lock,
  Freeze and Free Camera. All camera writes deferred until safe camera update
  after debug menu exits. Automatic must retain stock behaviour.
- Never force Secret Areas cheat 300E5990 0025 during gameplay.
- Open/close, CPU AI, ordinary pause, handicap/tag, entrance, backstage
  and exit-to-menu runtime tests are required before release. No new PPF
  published at this stage; native dispatch insertion and safe code space
  have not been verified yet.
