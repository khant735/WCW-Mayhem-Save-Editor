# World War III Gameplay V4 — exit, turnbuckle and camera experiments

2027-01-01 · WCW Mayhem PS1 USA retail SLUS-00963 · GameShark only

**User-confirmed Gameplay V3:** manual apron climbing and running entry into rings 2 and 3 work in gameplay. The camera follows the human player between rings 1, 2 and 3. The opponent leaving ring 1 can cause camera tracking trouble, and exit from rings 2/3 and turnbuckle interactions are buggy. Scale was not explicitly specified in that report; this is not confirmation of all four presets. Visual V3 placement, Gameplay V1 perimeter and Gameplay V2 outer apron collision remain working.

V4 is a modular additive experiment. Nothing in the earlier patches is replaced. The complete V4 supplement is exactly the union of the three independently selectable modules; it is not a complete WW3 stack. Start at 100%, on a fresh boot, in ordinary World War III singles with the existing visual V3 + Gameplay V1–V3 matching codes enabled. For larger sizes retain the matching consolidated WW3 travel baseline described in Gameplay V1; avoid duplicating overlapping single-ring scale groups. Do not mix sizes. Use the emulator CPU interpreter where available. No PPF.


**Subsequent V4 gameplay report (2027-01-01):** overall better, but all ring 2 turnbuckle moves still buggy, particularly dives; ring 3 camera becomes extremely unstable when both wrestlers are inside. Size and optional module combination were not specified. See [V5 research](../world-war-iii-gameplay-v5/README.md) for the next isolated experiments.

## Codes

| Size | Exit and corners (356 writes) | Camera (24 writes) | Optional ropes (42 writes) | Complete V4 (422 writes) |
|---|---|---|---|---|
| 100% | [Add](GS_100_WW3_V4_Exit_Corners.txt) | [Add](GS_100_WW3_V4_Camera.txt) | [Add](GS_100_WW3_V4_Ropes.txt) | [All three](GS_100_WW3_V4_Complete.txt) |
| 125% | [Add](GS_125_WW3_V4_Exit_Corners.txt) | [Add](GS_125_WW3_V4_Camera.txt) | [Add](GS_125_WW3_V4_Ropes.txt) | [All three](GS_125_WW3_V4_Complete.txt) |
| 150% | [Add](GS_150_WW3_V4_Exit_Corners.txt) | [Add](GS_150_WW3_V4_Camera.txt) | [Add](GS_150_WW3_V4_Ropes.txt) | [All three](GS_150_WW3_V4_Complete.txt) |
| 200% | [Add](GS_200_WW3_V4_Exit_Corners.txt) | [Add](GS_200_WW3_V4_Camera.txt) | [Add](GS_200_WW3_V4_Ropes.txt) | [All three](GS_200_WW3_V4_Complete.txt) |

Restoration (V4 only; identical for all sizes): [Exit/corners](GS_Restore_WW3_V4_Exit_Corners.txt), [Camera](GS_Restore_WW3_V4_Camera.txt), [Ropes](GS_Restore_WW3_V4_Ropes.txt), [Complete](GS_Restore_WW3_V4_Complete.txt). Disable the corresponding active cheats and reboot rather than writing restoration while a match is running. Keep each GAME.OVR condition paired with its following write. Do not add the complete code alongside individual modules.

## Coordinate and instruction trace

Use Gameplay V3 selector 800588C4 and wrapper 80058780. Centres are (0,0), (-W,-W), (0,-2W), W = 1904/2380/2856/3808. Selection is per invocation, not a permanent actor field; ties near touching apron corners still need gameplay testing. Event 0D only selects translated coordinates. Ring height, Y, wrestler scale and animation speed are not modified.

| Retail address(es) | Native logic and V4 correction |
|---|---|
| 800178F0 (10620094) | Native region-2 opponent exclusion jumps to single-target fallback 80017B44. Preserve delay at 800178F4; in event 0D follow 800178F8 instead. Existing 80016DCC reads rendered-object world positions; the unchanged path averages both targets into the camera focus. Non-WW3 branch and normal tracking path stay intact. |
| 800CC434 (06410002) | Animation descriptor type 12 applies a second origin-centred apron test after the V3 projected classifier; can erroneously force floor region 2 and landing delta Y. Replace this test with the projected X/Z local apron bounds (+/-952 scaled), preserving world s2/s1, the native 800CC464 outside path, native special-height logic, and normal continuation 800CC488. |
| 800BA170 (86020006) | Corner entry directional mask originally uses origin-root signs. After native input and opponent/proximity checks, choose mask 0A/06/09/05 from local signs, preserving original success/failure branch. |
| 800C7550, 800C758C, 800C8290, 800C8B84, 800C9564 | Calls to 800BD994 (0C02F665), native signed corner-anchor approach; localize via V3 wrapper. Native caller's matching scaled anchor arguments retained (e.g. 568/504/696/728 at 100%). Native motion cap 16 per axis and completion result retained. No artificial snap or faster animation. |
| 800C81BC (0C02F7B4) | 800BDED0 targets signed 712 based on linked opponent root. WW3: choose opponent quadrant if both select the same ring, otherwise choose acting wrestler quadrant, then store world destination +22/+24 using scaled 712. Non-WW3 tail runs original. |
| 800C82CC, 800C89B4, 800C8BBC | Calls to 800B6E58 (0C02DB96) with local centre target (8,8); translate target into world space for native angle facing. Not a replacement of general opponent-facing logic. |
| 800BB54C, 800BB5A8 | Saved root +1E/+20 for corner states 51/50 originally uses signed 760/600 from world origin. For extra rings write scaled local anchor translated to world. For ring 1/non-WW3 preserve stock unscaled 760/600 values (these immediates are not in the selected single-ring baseline); keep original flag stores +168/+93 and continuation. |
| 800B8454 (0C02DE9C), 800CA12C (0C02DF5B) | Optional rope module localizes 800B7A70 and 800B7D6C via V3 wrapper. B7A70 uses local movement target and contact threshold before entering native 800B7570 rebound state 73. Native rebound +/-1600 target and nudge amount remain unchanged, translated back to world. Existing scaled thresholds from single-ring stack remain. |
| 800B78D0 (0C02E207) | Optional rope safeguard: B7570 saves V3 wrapper s2/s3 ring offsets at sp+18/sp+1C; the only direct caller is B7A70, whose only direct caller is patched at B8454, and which does not modify s2/s3. B881C otherwise compares projected position of a localized actor with a world-space second actor. For extra rings skip this special paired collision/animation path, preserving ordinary rebound; for zero offsets call original. This intentionally does not implement paired rope grapples or Irish whips in extra rings. Indirect callers not ruled out. |

The camera patch only changes this identified two-target exclusion; separate native camera mode switches (8001B450–8001B460, 8001B4B4–8001B4D8) are untouched. It may not resolve other tracking modes, clipping, or CPU navigation. Complete V4 includes the optional rope changes for testing, but **start with camera and exit/corners separately**. The rope animation dispatcher can still access fields not handled by the V3 wrapper; full diving, rope rebounds, special paired moves and Irish whips need live verification.

## Verification

2,036 isolated instruction/model assertions passed over four sizes, all three rings, all quadrants, directional masks and apron edge positions. Tests execute the real native anchor and ordinary rebound gate/state/target instructions, with animation dispatcher or orientation callback stubbed where noted; test the two-target native midpoint calculation with stubbed rendered world positions; compare V3 emitted words against the published audit. This is not PS1 emulation or a gameplay recording. No runtime confirmation for V4, 150% or 200%. See [Verification](Verification.txt), [Exact addresses/original halfwords](Address_Audit.csv), [generator](generate.py), [test](test.py), [code verification](verify.py) and [reference scan](caves.py).

No halfword overlap with published single-ring complete, visual V3, Travel V1, Gameplay V2 or Gameplay V3 audits at all sizes. Four apparent unused resident routines checked for direct branch/jump, literal pointer and nearby LUI/addiu/ori references from SLUS, GAME and FLUFF; no external references found to candidate ranges. Actual written ranges (end exclusive): 80020F88–80021050, 80029658–8002972C, 80061494–8006158C, 8005BE9C–8005BF10. Indirect references are not proven absent. Exact native halfword restoration and guard pairing verified. No original binary included.

To reproduce, obtain the three original binaries privately, copy Gameplay V3 generate.py as v3.py and cpu3.py; copy d.py from ring-boundary-v4; copy Address_Audit.csv from single-ring-complete, world-war-iii-v3, world-war-iii-gameplay-v1, world-war-iii-gameplay-v2 and world-war-iii-gameplay-v3 as ring.csv, ww3.csv, travel.csv, v2.csv, v3.csv. Run python generate.py, python test.py (the local import is v4, so copy generate.py to v4.py), python verify.py, python caves.py.

## Gameplay test order

1. With working V1–V3 and 100%, add Camera only. Leave CPU opponent in ring 1 and walk to rings 2/3; then let CPU exit ring 1. Check player tracking and whether the camera keeps both targets or swings incorrectly.
2. Restart with Exit/Corners. Exit rings 2 and 3 from the middle of all four sides; record whether the actor faces outward, lands on ringside at floor height and can climb back. Check ring 1 regression.
3. Try climbing each of four corners in each extra ring, hold on turnbuckle, normal dismount and diving. Check no snap to ring 1 or false arrival. Try opponent in different ring. Native animation trajectories are still unverified.
4. Restart with optional Ropes too. Test running into every rope, rebound direction and ordinary Irish whip separately. The special paired rope collision is deliberately disabled for rings 2/3 pending a two-actor solution. Use restoration if this interferes with gameplay.

Do not treat the complete V4 entry as a final validated gameplay patch.
