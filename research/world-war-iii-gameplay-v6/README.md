# World War III Gameplay V6 — ordinary camera focus and relative framing

2027-01-01 · WCW Mayhem PS1 USA retail SLUS-00963 · GameShark only · Experimental.

## Owner's test of V5 (100% ring size)

V5 (including Optional Landing) did not resolve the remaining problems. Ring 3 camera zooms in/ends up above wrestlers' heads when both are inside. The Gorilla Press is an example of a performed move temporarily restoring normal camera behaviour; it also returns to normal when someone exits ring 3. When Player 1 is in ring 3 and the opponent is in another ring, the camera appears to prioritise the opponent. No footage or RAM trace was supplied. The exact Gorilla Press preset has not been identified; its recovery behaviour is owner-confirmed, not a proven internal branch trace.

## Test V6 independently

- Disable **V5 Camera** (and V5 Complete because it includes V5 Camera), then reboot. If retaining V5 Dive/Corners, enable its independent 74-write file instead. Leave optional V5 Landing off for this experiment.
- Retain matching final visual V3 + Gameplay V1–V3 and V4 camera/exit-corners; retain optional V4 ropes only if already working.
- Add [V6 camera (266 writes)](GS_100_WW3_V6_Camera.txt). This is not the complete WW3 stack. Initially test only 100%.
- [Restore V6 camera only](GS_Restore_WW3_V6_Camera.txt): restores original words including the shared decoder hook; V5 Camera must remain disabled. Disable the cheat and reboot before switching.
- Test ring 1, both in ring 2, both in ring 3, then split rings (P1 in ring 3/CPU in ring 1, then reverse). Walk, grapple and perform Gorilla Press. Report if zoom/elevation is stable, whether the camera follows P1, whether move views return to ordinary camera afterward. Check exiting/re-entering. A recording or DuckStation save state if unchanged would help identify the specific failing preset.
- Collision, exits, dives and turnbuckles are not changed by V6.

## Native trace

The ordinary evaluation call 8001B658 passes destination 80099E0C (camera state base 80099DF0 + 0x1C) and active preset byte 80099DF2. Move camera/transition calls at 8001B6C4/8001B6D8/8001B724 instead use temporary stack buffers or 80099E9C (+0xAC) and blend separately via 80018F14. V6 gates on the ordinary destination register s6, preserving those other buffers; a move using an ordinary camera preset in the ordinary buffer is not excluded just by virtue of being a move.

Camera source 2 (80017148 jump table at 80010180, dispatch 800171DC) chooses a weighted participant focus or bounding-box midpoint depending on native animation state, returning a span via native distance arithmetic. It reads render-object coordinates at 8009C3D0 and bones +74/+76/+78 via 80016DCC. This can still include a remote opponent, making ordinary cross-ring framing erratic. During separate move modes the source can be 10, 11, 14 or 15 and/or another buffer. The user's Gorilla Press example supports this distinction but is not a verified preset mapping.

| Hook | Original word | V6 change |
|---|---|---|
| 80018A18 | 0C005AE3 | Decode the native record, then in eligible normal presets convert fixed X/Z position channels to native relative-to-source-2 flags 00000201 at +04/+34. The original offsets remain intact; mode 1 dispatch at 80018A9C adds the focus coordinate from 80017E38. This replaces V5's ring-centre addition with continuous live focus following, rather than moving static coordinates once per ring. |
| 80017E54 | 0C005C52 | Position-source lookup: apply the same ring-aware source-2 policy. |
| 80017EF4 | 0C005C52 | Angular target lookup: same policy. |
| 80018C5C | 0C005C52 | Zoom distance target/span lookup: same policy. |

Eligible only in event 0D, exactly two participants, both rendered-object pointers non-null, flags +A7/+A8 zero for both, main destination 80099E0C, active preset in {2,3,12,14,15,36,42,50}, and at least one actor selects an extra ring (Gameplay V3 selector 800588C4). If both actors are in the same extra ring, retain native weighted focus and span, but position follows live focus. If they select different rings, source 2 calls native 80016DCC for actor index 0 only (Player 1 is assumed in ordinary two-participant human-v-CPU singles); return representative span 0x00040000 (512 world units in this camera coordinate convention) to avoid excessively tight lens based on zero separation. Does not change Y, angle rules, lens formula or native transition speed. Other presets, original ring1-versus-ring1, missing/invalid actors, non-WW3, and cinematic destinations remain native.

Initialization 80018068 reads another decoded record at 800180A8 and adds the native midpoint to offsets; this is already a relative calculation, so blindly translating its records would double offset. V6 leaves that setup path alone. No claims of full cross-ring cinematic compatibility or real game rendering. The fix changes ordinary camera position from fixed ring-relative to focus-relative, a deliberate experimental design rather than an exact recreation of original camera feel.

## Verification

See [Address audit](Address_Audit.csv), [generator](generate.py), [offline test](test.py), [verification script](verify.py), and [Verification.txt](Verification.txt). Resident cave candidates 8006CD3C–8006CE5C, 8006CE5C–8006CEE0 and 80079D40–80079E34 have no external direct branch/jump/literal/nearby LUI+immediate references found in SLUS, GAME and FLUFF. Indirect references cannot be ruled out. No overlaps with prior single-ring, visual V3, Gameplay V1–V4, V5 Dive/Corners or Landing; V5 Camera hook 80018A18 is intentionally replaced, hence disable it. No original retail binaries distributed.

Reproduce using private original retail files, d.py, cpu3.py and V3/V4/V5 generators (rename as v3.py/v4.py/v5.py), cpu5.py, prior seven Address_Audit.csv files renamed ring.csv, ww3.csv, travel.csv, v2.csv, v3.csv, v4.csv, v5.csv, as in previous research; copy generate.py as v6.py and run python v6.py, python test.py, python verify.py, python caves.py.

**18,160 isolated assertions passed**, including actual native camera decompression and focus code, native axis getter, guard and record-byte checks over all 76 presets and four scale configurations. 266 emitted halfwords and 266 original restoration halfwords verified. This does not run a full camera rendering frame; only 100% is offered for the initial gameplay test.

If still unstable, useful DuckStation RAM watches are 80099DF2 (ordinary preset byte), 80099DF3 (secondary preset byte), 80099E9C/80099EB4/80099ECC (output X/Y/Z dwords, each divided by 512), and 80099F14 (output lens channel dword). The output buffer may also be inspected before/during/after Gorilla Press. Do not freeze these values blindly.

## Owner follow-up

**Subsequent 100% gameplay test:** V6 remained unstable in ring 3. Powerbomb, like Gorilla Press, temporarily restored the view. DBGMNU R4 was separately confirmed incompatible (extra rings disappeared). See [V7 camera diagnostics](../world-war-iii-gameplay-v7/README.md); V6 is not a confirmed fix.

## V8 native address correction

The previous V6 actor table constant used unsigned ORI incorrectly: signed native LUI/ADDIU resolves 800F99A8, not 801099A8. V6's eligibility could read unrelated memory; its unsuccessful gameplay test cannot by itself disprove the intended relative framing strategy. See [V8 corrected camera and HUD](../world-war-iii-gameplay-v8/README.md).
