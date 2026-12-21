# Cage confinement research — 21 December 2026
USA retail SLUS-00963, GAME.OVR. Follow-up to the user-confirmed [measured visual fit](2026-12-21-cage-measured-fit.md). No gameplay patch or game assets added in this pass.

## Verified wrestler records
The original GAME.OVR initializer at 0x800B5F2C–0x800B5F88 constructs four actor pointers at 0x800F9990, starting at 0x800F99A8 with stride 0x1A0. Both supplied RAM captures have exactly this table, first two records store slot IDs 0 and 1 at +4, and the opponent pointers at +0x17C reference each other. The coordinate axis order in these records is **X, Z, Y**, unlike model vertex XYZ.

| Field | Meaning / evidence |
| --- | --- |
| +0x06 / +0x08 / +0x0A | Signed 16-bit current X/Z/Y. Coordinate stores and capture positions agree. |
| +0x0C / +0x0E | Alternate horizontal position read by the region transition routine; precise lifecycle pending. |
| +0x22 / +0x24 | Alternate movement coordinates used in movement and boundary checks. |
| +0x60 | Action/state-machine selector (raw word). |
| +0x68 | Current region/state; 1 ring, 2 floor observed; 3 apron inferred from code; other values exist. |
| +0xD0 | Motion/animation index used by animation queries. |
| +0x130 / +0x134 / +0x138 | Motion-step values, calculated by 16.16 divisions in 0x800CCCA4–0x800CCD70. |
| +0x16C | Predicted/transition region, not the live region. |
| +0x17C | Opponent pointer. |

| Capture | Slot | X | Z | Y | +0x68 | +0x16C |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Stock Nitro | 0 | -363 | -350 | 400 | 1 | 0 |
| Stock Nitro | 1 | -99 | -92 | 400 | 1 | 0 |
| Direct-loader cage (before fit) | 0 | -1477 | 938 | 0 | 2 | 0 |
| Direct-loader cage (before fit) | 1 | -1111 | 1188 | 0 | 2 | 0 |

These captures independently support the ring/floor distinction. The last capture is not the later measured-fit patch. No raw RAM committed.

## Stock game boundaries and transition paths
Original GAME.OVR file load base 0x800B08E0. Selected instruction words were checked against the original overlay and both real RAM dumps (see diagnostic signature). Addresses below are PS1 virtual addresses.

- 0x800C6280 calls 0x800CB804 with the actor pointer. At 0x800CC3B4–0x800CC418 it adds signed horizontal offsets from the stack to current position, then sets +0x16C: both axes within inclusive ±760 => 1; outside that square but within ±952 => 3; beyond ±952 => 2. A second classification at 0x800CCA44–0x800CCB50 uses an alternate position vector.
- At 0x800CC464–0x800CC484, selected motion conditions permit a -400 vertical change and region 2. This matches the observed difference between ring and floor height.
- 0x800CF7D8 conditionally copies predicted state into current state at 0x800CF804. Its other path classifies +0x0C/+0x0E using ±760 and ±952; the apron branch stores 3 at 0x800CF8EC and may set Y=400. The outside branch calls 0x800CF3F8 with state 2 and may set Y=0 (0x800CF918). The helper stores the requested state at 0x800CF434 for states 1–3 and also updates +0x12; it has numerous call sites. This is an important target for investigating transition suppression, not an established cage wall routine.
- 0x800CFCEC begins a directional ring-side test using ±760. 0x800BFA54 calls it. Its relationship to cage climbing is unknown.
- The movement path at 0x800B8400 calls 0x800D04B0 only for action 64; a nonzero return restores previous position fields at 0x800B8414–0x800B8420. 0x800D0800 onwards contains tests involving ±1048 and ±952. Numeric similarity to original cage bounds is not evidence of cage collision, and this is not a universal movement gate.
- Multiple additional functions write current coordinates directly (including paired-animation and scripted movement paths); the movement path also invokes 0x800B7A70 or 0x800B7B9C depending on actor region. A single walk clamp or changed threshold is therefore not a complete solution.

The original ±760 logical rope region remains distinct from the measured-fit rope anchor ±736. The stock outer region ±952 is near the measured apron edges. The fitted cage inner rail is approximately X=-928..926 and Z=-927..925. For future experimental collision, these are mesh limits, not yet safe wrestler-centre limits: body radius, animation displacement and collision response must be considered. No native cage-specific collision or climbing code has been positively identified.

## Next live test (read-only)
Keep the successful measured-fit BIN, start a fresh Nitro match without overlapping GameShark cheats, and make separate raw main RAM dumps while (1) both wrestlers are on the canvas, (2) one is on the apron before exiting, and (3) one is on the floor, if possible. Record how the transition was triggered (normal exit, grapple/throw, or AI). A separate corner/rope climb capture is useful later. The existing direct-loader dump already proves the floor state; the new intermediate capture is the missing evidence.
 
Run `python tools/inspect_cage_collision_runtime.py canvas.bin apron.bin floor.bin` locally. The diagnostic accepts raw 2/8 MiB RAM, checks the retail overlay signature, pointer table, slot indices and reciprocal opponent pointers, and reports the first two wrestler records without writing memory or files. It does not support save-state containers, prototypes/multiplayer layouts that fail these guards, or infer live state from geometry alone.

Optional debugger trace: monitor 32-bit writes to 0x800F9A10 / 0x800F9BB0 (current state) and 0x800F9B14 / 0x800F9CB4 (predicted transition), plus the 16-bit X/Z/Y fields at 0x800F99AE–0x800F99B2 and 0x800F9B4E–0x800F9B52. Capture PC, old/new value, actor and movement type when each region changes. Candidate execution breakpoints: 0x800CC418, 0x800CF804, 0x800CF8EC, 0x800CF904 and 0x800CF918. These are research locations, not GameShark codes. Avoid freezing current state, which can desynchronise animation and height.

## Results and limitations
Diagnostic ran successfully against both existing real dumps and passed five synthetic unit tests (boundary inclusivity, snapshot extraction, invalid signature, invalid pointer table, invalid size). The current snapshots support the observed state mapping, not runtime coverage of all paths. No new emulator test was performed. No PPF changed; the visual loader, measured fit, undo and previous patches remain untouched. The next reversible gameplay experiment should intercept verified exit transitions **only in cage mode**, then test normal player exits, CPU exits, running, throws/knockdowns, both opponents and ordinary non-cage matches. Do not hardcode a global region or disable all ring exits, which would break ordinary match rules and backstage movement.
