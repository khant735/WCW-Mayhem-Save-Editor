# World War III Gameplay V8 — corrected actor-table address and camera targeting

2027-01-01 · WCW Mayhem PS1 USA retail SLUS-00963 · 100% · GameShark only.

## Gameplay evidence from V7

The owner confirmed both wrestlers were physically in ring 3 in the broken crowd-view capture and in the correctly framed grapple capture. The live HUD worked without removing the three rings.

| Capture | Ordinary / secondary | Flags | Final XYZ | Raw lens | P1 / CPU reported XZ |
|---|---|---|---|---|---|
| Broken crowd view | P2 / S73 | 00C0 | 0,1766,-3072 | 477 | -3746,1696 / -1268,18007 |
| Correctly framed grapple | P2 / S7 | 01C1 | 2009,1126,-897 | 180 | 4829,-4335 / -271,-16 |
| Gorilla Press | P2 / S56 | 01C1 | -337,563,-3191 | -165 | -12594,-4642 / 288,-7181 |
| Ringside paused shot | P42 / S73 | 00C0 | 1920,2688,-5133 | 450 | partly covered |

The lens number is a signed raw channel, not a zoom percentage. The user-provided screenshots are observational evidence; they are not emulator tests run by this researcher. The erroneous V7 P1/P2 readings do not prove gameplay-coordinate corruption.

## Root cause of the diagnostic discrepancy (offline verified)

Retail 80016E64/68 are 3C038010 and 246399A8: LUI v1,8010 followed by ADDIU v1,v1,99A8 (signed -26200). Effective actor table is **800F99A8**, not 801099A8. Stride is 0x1A0 (416), as 80016E6C–80016E80 establishes, so the second record is 800F9B48. The existing V3 gameplay wrappers take actor pointers from native callers; they do not need this address change.

V7 mistakenly constructed 801099A8 at 8005C084/88, with LUI 8011 plus signed ADDIU 99A8. V8 corrects that LUI to 8010. V5 and V6 also constructed the wrong table with LUI 8010 plus unsigned ORI 99A8/9B48. Their camera gates could read unrelated memory and incorrectly reject the ring-aware branch. The V8 camera experiment fixes both V6 LUI constants at 8006CDF0 and 8006CE44 to 800F; this does not prove the underlying camera issue is completely resolved.

Native 80016DCC reads the object pointers at 8009C3D0 + index*4, then adds signed object root +0/+2/+4 to bone offsets +74/+76/+78 and shifts left 9. This is the real native per-wrestler camera target getter. V8 HUD shows corrected P1/P2 actor root X/Z and adds a fifth T1/T2 row, the native per-wrestler target X/Z before selection/blending. It checks both object pointers are non-null before invoking the getter. These are not a claim to display the final chosen focus point. No heap reservation, no DBGMNU, no PPF.

## Native camera mode

8001B658 always evaluates the ordinary preset to 80099E0C. At 8001B668 the native routine checks bit 1 of the flag word (mask 2); if set it takes a separate branch through 8001921C. At 8001B674–678 it checks bit 0; when clear, the normal pose is copied to 80099E9C at 8001B748–784. When set, the secondary preset is evaluated into the temporary pose / final output at 8001B6C4/6D8/724, with 80018F14 blending at 8001B70C. This matches the observed mode difference: 00C0 has neither bit set, 01C1 has bit 0 set. The extra 0100 bit has not been independently attributed to a particular transition. Secondary S73 need not be active when bit 0 is clear. S7/S56 are observed move views, not proof that those preset IDs always produce the same camera.

## Test one complete code at a time

- [100% Complete V8 Camera](GS_100_Complete_WW3_V8_Camera.txt): final visual V3 + Gameplay V1–V4 Complete + corrected V8 HUD and experimental camera (2141 halfword writes, 197 guards, 2338 lines). This replaces the old complete V7 entry. Disable all the old WW3 entries and cold boot clean USA retail. No optional V5/V6, DBGMNU or V7 preset lock.
- [100% Complete V8 HUD Only](GS_100_Complete_WW3_V8_HUD_Only.txt): identical baseline but no new camera experiment (1875 writes, 197 guards, 2072 lines). Use this for comparison if the camera experiment still fails.
- [Stock restore from V8 Camera](GS_Restore_Stock_From_100_Complete_WW3_V8_Camera.txt) or [from V8 HUD Only](GS_Restore_Stock_From_100_Complete_WW3_V8_HUD_Only.txt). Disable forward cheats first and cold boot after restoration.
- [Separate V8 Camera supplement](GS_WW3_V8_Camera.txt) / [restore Camera only](GS_Restore_WW3_V8_Camera.txt) may be used with the complete V8 HUD Only entry. [Replacement HUD](GS_WW3_V8_HUD.txt) / [restore HUD](GS_Restore_WW3_V8_HUD.txt) is for a modular baseline only; do not enable it alongside the old V7 HUD, because three intentional halfwords differ. Do not enable either complete code at the same time as separate components.

## Experimental camera policy

V8 reuses V6's ordinary native-relative position and focus policy with corrected actor pointers and tighter scope. It requires event 0D, exactly two actors, gameplay flag zero, both rendered objects non-null, actor active flags +A7/+A8 zero, evaluator destination 80099E0C, ordinary P2 or P42, and flags &3 == 0. Ring selector 800588C4 is the known 100% V3 selector, returning positive local translations. If both wrestlers are in ring 1, keep the retail path. If at least one is in an extra ring, convert mutually fixed X/Z record channels to native relative mode 1/source 2 (00000201) only when both type words originally zero; preserve offset values. In same ring, keep normal native weighted focus and span. In split rings, source 2 position/facing/span calls follow index 0 via 80016DCC and representative span 0x40000; index 0 is assumed human for ordinary P1-v-CPU singles. Other sources, cinematic modes (flags bit0/1), other presets and buffers remain native. No forced cinematic flags or preset writes, physics or animation modifications.

The camera supplement intentionally supersedes disabled V6 and overlaps disabled V5 at their shared decode hook. It has no overlapping writes with the complete V7 stack or V8 HUD. The V8 HUD differs from V7 at three halfwords and adds 92 halfwords for the native target-row helper; the full V8 entry replaces the old V7 HUD exactly once.

## Verification

9571 isolated checks, including actual existing V3 selector and native 80016DCC target getter, all 76 preset guards, five camera flag combinations, all nine centre pairings, wrong-address poison memory, null/inactive guards, native focus call argument preservation and corrected HUD root/target rows. Decoder and text renderer interception tests do not execute the complete camera or draw a frame. Retails reacquired from private Drive, all SHA256 match previous research. Both consolidated restoration files match the retail halfwords directly; all guarded writes remain paired. Candidate HUD helper 80059BC0–80059C98 had no incoming direct branch/jump/literal/nearby LUI-immediate reference in retail SLUS/GAME/FLUFF, except impossible-to-rule-out indirect calls. V6 helper ranges previously scanned and reused.

[Exact patch audit](Address_Audit.csv) · [Generator](generate.py) · [Test](test.py) · [Consolidation](consolidate.py) · [Verification](Verification.txt).

Gameplay remains untested for V8. Please first inspect P1/P2 and T1/T2 in ring 3; if ordinary P2/P42 remains unstable, compare the corrected target values with the working S7/S56 view. Use DuckStation's emulator pause (rather than game pause menu) to capture all five HUD lines. Test stability when both wrestlers share ring 3 and separately when P1 is in ring 3/CPU in ring 1. Ring 2 diving remains a separate unresolved issue.

For reproduction, obtain private retail binaries and copy d.py, cpu5.py and generate.py (rename to v7.py) from Gameplay V7. Copy the V7 Complete_100_Diagnostic_Address_Audit.csv as complete.csv; V6, V5, single-ring-complete and V7 Address_Audit.csv as v6.csv, v5.csv, ring.csv and v7.csv respectively. Copy the four published V7 forward/restore text files used by consolidate.py. Run python generate.py, python test.py, python consolidate.py and python caves.py. No original game binaries are distributed.
