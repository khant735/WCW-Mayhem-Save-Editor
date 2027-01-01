# World War III Gameplay V7 — standalone camera diagnostic

2027-01-01 · USA retail SLUS-00963 · GameShark only · **experimental diagnostic, not a camera fix**.

## Owner-confirmed symptoms

At 100%, V6 did not stabilise ring 3. The normal view temporarily returns during Gorilla Press and Powerbomb, and when a wrestler leaves ring 3. With Player 1 in ring 3 and the opponent elsewhere, the view may follow the opponent rather than P1. V5 optional landing also failed to resolve the ring 2 turnbuckle/diving problems. The standalone DBGMNU R4 PPF is incompatible in the owner's test: enabling it makes the extra rings disappear. The extracted-file audit found no direct byte collisions between DBGMNU R4's 1702 differing bytes and the existing WW3/single-ring GameShark address audits. The cause is not established; heap reservation or cheat application interactions are hypotheses only. This diagnostic does not use the PPF, its menu or its private heap allocation.

## Install — test HUD first, at 100%

1. Use the original, unmodified USA retail image. Do not apply DBGMNU. Disable its patched image and boot the clean image, not a save state from a patched image.
2. Keep the matching final visual V3 + Gameplay V1–V4 already used successfully. Retain optional V4 ropes only if previously working. For the initial test disable V5 Camera, V5 Complete, V5 Dive/Corners, V5 Landing and V6 Camera; reboot.
3. Add [V7 HUD](GS_WW3_V7_HUD.txt) as a separate cheat (232 halfword writes; 62 overlay guards). This is **additional** to the existing WW3 stack, not a complete three-ring code. No password or DBGMNU button needed. It draws automatically in the ordinary two-participant WW3 gameplay HUD.
4. Confirm that three rings remain visible before trying the lock. In ring 1 and ring 3, with both wrestlers inside, note the four HUD lines. A screenshot of an unstable view, a stable view and a Gorilla Press/Powerbomb view is sufficient; a save state during a move is not required.
5. Check split-ring tracking (P1 in ring 3, opponent in ring 1, then reverse). Note whether the preset IDs change or remain constant as the view fails. Also note whether the XYZ/rotation/lens values jump.
6. Only after HUD-only testing, optionally add [V7 Lock P02](GS_WW3_V7_Lock_P02.txt) independently (38 halfword writes), starting at P02. Enter ring 3 and compare. Alter the selector within the lock cheat itself, not via a second overlapping write. Disable/re-enable or reboot when switching as appropriate; use one lock cheat only.

## HUD fields

Example (illustrative numbers, not a captured game view):

```
CAM P2 S42 L-1 M19
XYZ -302 567 5678
ROT -32 900 Z120
P1 -123 456 P2 789 -1234
```

- P = native ordinary preset byte at 80099DF2, S = native secondary preset byte at 80099DF3; L = requested diagnostic lock ID, -1 = automatic/no lock. P/S remain native even when overridden. They do not alone prove which blended buffer is currently rendered. M = low 16 bits of native mode/transition flags at 80099DF0.
- XYZ = final native pose channels at 80099E9C/80099EB4/80099ECC, signed values divided by 512.
- ROT = native output rotation channels at 80099EE4/80099EFC (signed high halves); Z = output lens channel at 80099F14 (signed high half, not a zoom percentage). The engine can apply further processing after evaluation, so these are not guaranteed final GPU view parameters.
- P1/P2 = signed world X/Z root coordinates at 801099AE/801099B0 and 80109B4E/80109B50 (actor records stride 0x1A0). They show each wrestler's position, not a proven selected camera target or bone aim point.

## Manual lock (optional)

In the P02 cheat, edit exactly this line:

```
8005BCE8 0002
```

P12 = 000C, P36 = 0024, P42 = 002A, P50 = 0032, P75 = 004B. See [all 76 selector values](Preset_Selector.csv). FFFF means automatic. Do not enable a separate selector cheat with the base P02 line still enabled: both would freeze the same address. Some presets are intended for special moves, entrances, backstage or spin views, and may be disorienting or invalid during a normal match. Begin with P02, then the actual IDs observed on the HUD. This is a manual GameShark setting, not the DBGMNU controller menu. No coordinate edits or camera animation-speed modifications.

## Undo

- [Restore HUD](GS_Restore_WW3_V7_HUD.txt)
- [Restore Lock](GS_Restore_WW3_V7_Lock_P02.txt) (works for every selector)

Disable the affected forward cheat before enabling its restoration. Disable restoration afterward and cold boot. No other WW3 code is restored or altered. A clean reboot with V7 off also restores ordinary loaded code.

## Technical trace and checks

HUD hook 800B561C replaces the conditional momentum-debug branch 10400035 with a direct jump to 800B5624; original delay slot stays intact. The new body guards event 0D, gameplay flag 8009C460 == 0, participant count 2, s2 == 0 and stock HUD suppression byte sp+308 == 0. It then uses a private 128-byte stack frame, existing sprintf 8005D640 and text draw 80040D04. It returns at 800B56F0, which reloads the pointer for the native stamina path. The momentum-debug text path is displaced while the HUD cheat is enabled; ordinary health/stamina meters are not intentionally modified. No heap allocation or native camera/actor data writes are made by the HUD.

The optional lock uses the same final-pose evaluation point identified by DBGMNU R4, 8001B7A0, but an independent resident helper. Stock words 26729DF0 and 864201A0 are preserved in the hook delay and return delay respectively. It gates on event 0D, gameplay and two actors, then evaluates the chosen preset 0–75 by native 800189E4 into 80099E9C (a2=1). It does not change native preset IDs or transitions directly. Later stock code still processes that pose. Unlike the HUD, this is an intentional camera-behaviour override and may temporarily change cinematic framing.

Candidate reclaimed native routines 8005BFE0–8005C0DC, 80078FDC–800790CC and 8005BCC4–8005BDB0 had no incoming direct branch/jump/literal/nearby LUI+immediate references in the three verified retail binaries. This is a static scan only; indirect references cannot be ruled out. The GAME.OVR writes use D00B08E0 0006 guards like earlier WW3 research. No overlaps with any of eight prior address audits (single-ring V1–V7, visual V3, Travel V1, Gameplay V2–V6); HUD and lock also do not overlap. This does not prove runtime compatibility.

See [exact addresses and original values](Address_Audit.csv), [generator](generate.py), [test](test.py), [static candidate scan](caves.py), [verification](Verification.txt). 3,129 isolated assertions/halfword comparisons passed with delayed loads/branches, all 76 lock IDs, disabled/invalid/event/participant guards, four text rows and stack/register preservation checks. Native formatter, text renderer and evaluator calls were intercepted in the tests, not executed/rendered by a whole PS1 emulator. All 270 restoration halfwords match the retail binaries. No original game binaries are distributed.

For reproduction use private SLUS_009.63, GAME.OVR, FLUFF.OVR, d.py and cpu5.py, and eight prior audit CSVs as ring.csv, ww3.csv, travel.csv, v2.csv through v6.csv in the same directory. Run python generate.py, python test.py and python caves.py.

The same diagnostic is scale-independent by design, but only 100% is recommended for initial gameplay testing. Ring 2 diving, ring 3 camera and cross-ring camera remain unresolved pending gameplay observations.

## Owner gameplay follow-up and address correction

The V7 live HUD is confirmed working in the three-ring setup at 100%. Captures reported P2/S73 00C0 in the broken crowd view versus P2/S7 and P2/S56 01C1 in correctly framed move views. Native retail signed LUI/ADDIU trace establishes that the actor-table pointer used by V7 was 64 KiB too high. The old P1/P2 coordinate fields must not be treated as genuine world coordinates. See [V8 corrected HUD and camera](../world-war-iii-gameplay-v8/README.md).
