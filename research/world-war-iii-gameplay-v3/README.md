# World War III — Gameplay V3: local ring entry and region transitions (experimental)

2027-01-01 · WCW Mayhem PS1 USA retail SLUS-00963 · GameShark only

**Owner-confirmed Gameplay V2:** rings 2 and 3 now have physical outside apron boundaries, but the wrestler cannot enter through either climbing or running. V1 perimeter travel and final visual V3 remain working. This is the owner's gameplay report, not an independent emulator result. The scale of this V2 confirmation was not explicitly specified.

V3 is a separate additive experiment for manual entry, exit/climb orientation, projected and actual region classification, native height dispatch and destination-facing calculations. It also localizes the running apron-contact gate; automatic running entry and complete animation trajectories remain unverified. It does not implement a new match type, independent ropes/turnbuckles, AI navigation or multiple simultaneous wrestling matches.

**2027-01-01 owner gameplay follow-up:** manual apron climbing and running entry into rings 2 and 3 now work; the camera tracks the human player between all three rings. Opponent exit from ring 1 can disrupt camera tracking, and exiting rings 2/3 and turnbuckle interaction are buggy. The tested scale was not stated. The original offline findings below are retained for historical context. See [Gameplay V4 experiments](../world-war-iii-gameplay-v4/README.md).

## Installation

Keep the matching final visual V3, Gameplay Travel V1 and Gameplay V2 apron-collision codes. Add only ONE matching V3 entry from the table. Start with 100% in World War III (event 0D), ordinary singles, fresh boot, preferably CPU interpreter. No unrelated or optional cheats. Each code contains 522 halfword writes, plus the GAME.OVR condition lines; use an emulator with adequate capacity. When splitting, keep every D00B08E0 0006 condition with its following write. The common restoration entry restores only V3-owned retail values for all four scales. Disable V3 and reboot rather than rewriting active code mid-match. No existing V1–V2 address needs replacement.

| Scale | Additive Gameplay V3 | V3-only restoration |
|---|---|---|
| 100% | [522 writes](GS_100_WW3_Ring_Entry.txt) | [Restore](GS_Restore_WW3_Ring_Entry.txt) |
| 125% | [522 writes](GS_125_WW3_Ring_Entry.txt) | [Restore](GS_Restore_WW3_Ring_Entry.txt) |
| 150% | [522 writes](GS_150_WW3_Ring_Entry.txt) | [Restore](GS_Restore_WW3_Ring_Entry.txt) |
| 200% | [522 writes](GS_200_WW3_Ring_Entry.txt) | [Restore](GS_Restore_WW3_Ring_Entry.txt) |

## Coordinate selection

Ring 1 centre (0,0), ring 2 (-W,-W), ring 3 (0,-2W), W=1904/2380/2856/3808 respectively. The selector derives each actor's nearest ring by squared Euclidean distance (using linear bisectors to avoid multiplication). For Z >= -W, choose ring 2 if X+Z < -W, otherwise ring 1; for Z < -W choose ring 2 if X-Z < W, otherwise ring 3. Ties have deterministic priority; the touching apron corners remain a gameplay test. No single global active-ring variable and no persistent actor ring ID field is allocated. The selection is recalculated from the root for each native helper invocation, or projected root for the projected classifier; ring 1 and non-WW3 remain unshifted. The selector is not a persistent transition lock, so cross-ring corner transitions may need more work.

A generic wrapper saves the first four argument registers and preserved registers, passes the acting wrestler through native routines with temporary local coordinates, and converts the affected fields back into world space. The translated halfwords are root +06/+08, projected +0C/+0E, previous +1E/+20, destination +22/+24, and bbox +10C/+10E/+110/+112. The native return value and other actor state remain native. The actor's Y (+0A), reference height (+12) and animation timings are never scaled. Native ordinary canvas/apron height 400 and ground height 0 are retained; the original special animation-specific Y values remain untouched.

## Hook trace

| Call sites / original target | Scope |
|---|---|
| 800BA550 -> 800BA1D8 | Native manual entry/exit gate for regions 1, 2, 3; side stored at +74. Region 2 uses input bit 0x10 plus an inward directional bit. |
| 800BA560 -> 800B7A18 | Native corner rejection, now based on local X/Z rather than origin. |
| 800C23C4, 800C8AC0 -> 800CF7D8 | Native actual region/height classifier, uses projected root. |
| 800CC3C4–800CC3C8 | Projected-region classifier replacement: uses projected ring-local +/-R and +/-A; keeps s2/s1 in world coordinates for later code. R=760 times scale, A=952 times scale. Returns original region enum at 800CC418. The native animation-12 special-case later in this function remains unmodified. |
| 800C23F4, 800C66BC -> 800CF444 | Native height-state dispatch (jump table at 800B0D38), ordinary Y floor 0 and canvas/apron 400. |
| 800C62A8 -> 800CD79C; 800C63AC -> 800D00B0 | Local canvas bbox/root limits. Paired CD79C branch can apply displacement to another actor; cross-ring grapples untested. |
| 800B846C, 800C23DC -> 800B7B9C | Local apron clamp. |
| 800C85B4, 800C86FC, 800C8864, 800C8A38 -> 800B71B8 | Inward animation-facing destination (calls 800B6E58 with local target coordinates and returns native angle). |
| 800C88B0, 800C8A5C -> 800B7134 | Outward animation-facing destination. |
| 800C8598, 800C86E8, 800C8880, 800C88A4, 800C8A44 -> 800B7D28 | Native inward/outward root nudges use local signs. |
| 800C8660/64 and 800C87D4/D8 | Replace the X/Z loads in the state-44 / adjacent animation orientation blocks with a helper returning local a1=X, a0=Z. Original orientation branches are untouched. |
| 800B8400 -> 800D04B0 | Native running bounds: for region 2 retain the original world/V1 boundary result first. If clear and near a selected extra ring, use original native inner apron crossing code at 800D0800 with local root and destination. For non-region-2 state, localize the normal native routine. |

Manual state dispatcher 800BA52C still calls the native animation dispatcher 800B8A14 (floor entry state 46, apron entry state 44, exit state 45). No artificial teleport, forced state or global ring position is introduced. The actual entry/exit animation sequences have not been emulated end to end.

Running gate 800D0800 checks near-apron root and destination; its return is consumed by 800B8408–800B8428, which restores previous position and sets collision flag +89. The patch does **not** force an entry animation upon contact, so standalone run-in without the game's normal input/state criteria is not implemented or confirmed. Running while using the normal entry control should be tested separately.

## Rope and turnbuckle investigation

800B7A70 reads target +22/+24 and root +06/+08 relative to zero; 800B7524 rejects movement based on the original canvas extents; 800B7570 changes rebound state/animation and reads the linked actor's region. A local canvas clamp alone does not validate ropes or rebounds and these routines are not redirected in V3. 800BD994–800BDA60 is a corner-anchor leaf: chooses signed target from the root, moves each axis in steps capped at 16, and returns when aligned. Call sites 800C7550, 800C758C, 800C8290, 800C8B84, 800C9564 remain unchanged. Corner-entry gate 800BA0D8 is unchanged. Independent rope animation, climbing the turnbuckles, diving, Irish whips and inter-ring jumping require separate patches; static visuals already work.

## Verification and limits

Retail SHA256 hashes were reacquired directly from the private USA Retail archive and match V2. See [Verification.txt](Verification.txt). No retail binaries included. No emulator or console was run. 1,040 isolated MIPS checks execute the native manual entry gate (input routine stubbed), corner gate, native actual region classification, original height dispatch with native jump table, apron/canvas clamping, projected classification, orientation, root nudges and animation facing (downstream angle routine stubbed). Running tests retain a stubbed original world-boundary result, then execute the actual 800D0800 native tail. Two actor pointers select distinct rings independently. Exact code/restore words are checked against original images; zero halfword overlaps with consolidated single-ring, visual V3, travel V1 and collision V2 audits at all four sizes. Non-WW3 event check is tested. The tests do not validate the full animation cycle, actor interpolation, AI input generation, linked actor cross-ring state, corner ties, recompiler or real GameShark behavior.

Resident code uses apparent unused native routine ranges 80058780–80058A37 and 8001825C–8001848B; only the actual emitted words are replaced. Direct branch/jump, literal pointer and nearby LUI/addiu/ori scans of the three original images find no external references to these ranges. Indirect reference absence is not proven. The GAME hook writes are individually conditional on D00B08E0 0006. No PPF or disc changes.

[Exact halfword audit](Address_Audit.csv) · [Generator](generate.py) · [Test](test.py) · [Interpreter](cpu3.py) · [Cave scan](caves.py). To rerun, obtain the original binaries privately, copy d.py from ring-boundary-v4, and the Address_Audit.csv files from single-ring-complete, world-war-iii-v3, world-war-iii-gameplay-v1 and world-war-iii-gameplay-v2 as ring.csv, ww3.csv, travel.csv and v2.csv. Run python generate.py, python test.py and python caves.py from that directory.

## Gameplay acceptance sequence

1. At 100%, first verify ring 1 and all guardrails still work.
2. Walk to the middle of each side of ring 2 or 3, use the normal climb/enter control, and note whether the actor turns toward the correct ring, climbs, stands at the correct height and can move on the canvas.
3. Exit via the normal input, then re-enter from each side. Check no snap to ring 1, fall through, or blocking at apron edge.
4. Try running toward each apron, both without and with the normal entry control; record whether it stops, begins climbing or enters.
5. Try one wrestler in each ring. Record any incorrect position, Y height, rope behavior or camera. Stop if crash or snap occurs, disable V3 and reboot. The previous V2 collision remains the known working fallback.
