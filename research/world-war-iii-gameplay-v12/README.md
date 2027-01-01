# World War III Gameplay V12 — CPU apron routing and attack diagnostics (100%, USA retail)
2027-01-01. GameShark only. Experimental.

## Confirmed prior gameplay
The owner reports V11 corrects the ring-2 rope-midpoint exit warp. V8 camera and V9 ring-3 exits previously confirmed. The CPU sometimes enters/exits ring 2 repeatedly until the human wrestler approaches and it retargets. The CPU can also follow then stop attacking and stand still in **all three rings**. These are two separate symptoms; not evidence that the same fault causes both.

**Subsequent owner gameplay test (2027-01-01):** V12 Complete still exhibits long-distance CPU pursuit loops and inefficient walking routes. It also fails to resume normal attacks across all rings. Ring 3's left/right rope exits can incorrectly select turnbuckle climbs. Optional AI diagnostics were not enabled. See [V13](../world-war-iii-gameplay-v13/README.md) for the offline-reproduced ring 3 corner defect and experimental pursuit routing corrections.

## Codes
Start from a cold boot, stock USA retail SLUS_009.63, World War III event 0D, ordinary singles, 100%. Use only one Complete entry, or retain Complete V11 and add Additional. No PPF, DBGMNU, other WW3 Complete codes or optional landing. V11's complete text is an exact prefix of V12.

| Module | Halfword writes | Undo |
|---|---:|---|
| [Complete V12](GS_100_Complete_WW3_V12.txt) | 3115 | [Stock](GS_Restore_Stock_WW3_V12.txt) |
| [Additional only](GS_100_WW3_V12_Additional.txt) | 230 | [Rollback V11](GS_Rollback_WW3_V12_to_V11.txt) |
| [Apron Routing](GS_100_WW3_V12_Apron_Routing.txt) | 220 | [Undo](GS_Restore_WW3_V12_Apron_Routing.txt) |
| [Transition Facing](GS_100_WW3_V12_Transition_Facing.txt) | 10 | [Undo](GS_Restore_WW3_V12_Transition_Facing.txt) |
| [Optional AI Diagnostic](GS_100_WW3_V12_AI_Diagnostic.txt) | 210 | [Undo diagnostic](GS_Restore_WW3_V12_AI_Diagnostic.txt) |

The diagnostic is NOT in Complete or Additional. It records RAM snapshots, not a new HUD or a gameplay fix. It also does not force attack buttons, increase aggression, change timers, or skip valid native attack checks. Stock restoration includes optional diagnostic instructions and runtime scratch original values. Disable the diagnostic before applying its undo or reverting to V11; then reboot. Restoration restores original binary halfwords, not in-flight animation state.

## Native apron routing trace
* 800C4B00 checks actor region 3, opponent region 2, and actor +B8 override; 800C4B38 uses root X/Z, dominant absolute axis, and target sign, with tangential world delta <240. At ring 2 centre (-1904,-1904) the same physical apron side can incorrectly fall into the other axis or wrong sign. The V12 shim at 800586E0 localizes the actor root and opponent sign in the actor's ring frame; the tangential difference is still evaluated in world space. Region and +B8 checks unchanged.
* 800C063C is a CPU pursuit state selector. 800C07B4 normally differentiates a floor target (region 2; state 48 path, including its original eligibility/distance checks) from a canvas/apron target (state 4 path). The resident helper at 8007EA5C compares both physical roots through existing event-aware selector 800588C4. A CPU actor on an apron with a canvas/apron target in a different ring is directed to the same native state 48 transition used for departure toward a floor target. Same-ring, floor target and other region cases retain the original routes. All earlier pursuit gates remain native, including active opponent, distance, and busy state.
* 800C4C30, when an actor is on its apron, defaults to facing a point on the original ring's centre line (800C4CD0–800C4D24). V12 computes the dominant side in ring-local coordinates and supplies a world-space inward target. For a live canvas/apron/corner target on a different ring, it invokes the existing V4 wrapper for the outward-facing native helper 800B7134 (local +/-1600). No force-moving or teleporting actor; no stored region changed. Existing enabled-slot and +B8 gates are unchanged.
* Additional direct calls to native facing helpers at 800C1374, 800CA6EC, 800CA700, 800CA910, 800CAA80 are routed through the already installed V4 local-frame wrappers 80058990/800589A0. The first is in the attack selector's apron-to-canvas branch; the remaining sites are transition/paired-state code. The previously localized state48 centre-facing call 800C89B4 is preserved. This is not a new attack-selection algorithm.

## Global attack-idle investigation
800BF8D8 invokes per-frame CPU decision routine 800C1754 at 800BF958 when actor +82 is zero. Native decision code checks +F8 cooldown, +81, +A8, CPU enabled byte at 800D8B24+slot, +9A and state 4; 800C1974 checks +BE mask 006A. 800C10F8 chooses attack inputs and uses projected coordinates +0C/+0E in native 800B881C range tests, target availability 800BA614, facing 800B6E58 and +9E; 800C1F3C writes selected input. 800BF330 may subsequently replace the input from actor +FC depending on native flags; 800BF97C receives its result. The relevant main decision, range, target availability and facing code is unchanged by V11; the static evidence does not identify the cause of all-ring idle. Some state transitions remain dependent on the original single-ring engine, including 800D2948 floor waypoint routing; those are not rewritten here. Do NOT assume these local corrections resolve the all-ring idle report.

### Optional diagnostic RAM
Enable alongside V12 Complete only if CPU idle persists. Pause after the CPU stands still, open DuckStation's RAM debugger/memory viewer and inspect **80048F00–80048F77** (physical RAM offset 00048F00). A capture of the same span while CPU is actively fighting is useful for comparison. Little-endian words, packed actor fields as indicated. No savestate needed. Snapshot counters start from the existing scratch bytes rather than zero; compare changes across captures, not absolute counts. Selector and post-dispatch snapshots can be older than the current main snapshot; use counters and actor pointer to correlate. The main snapshot is refreshed only if the CPU decision function returns. If two CPUs are active, last caller wins.

| RAM address | Content |
|---|---|
| 80048F00 | Actor pointer |
| 80048F04 | Main CPU decision return |
| 80048F08 | Actor slot (+4 low half), root X (+6 high half) |
| 80048F0C | Root Z (+8 low), height (+A high) |
| 80048F10 | Projected X/Z (+C/+E) |
| 80048F14 / 18 | State +60 / region +68 |
| 80048F1C | Packed actor bytes +80..83 |
| 80048F20 / 24 | Packed bytes +98..9B / +9C..9F (includes +9A/+9E) |
| 80048F28 | +BC/+BE flags |
| 80048F2C | +F8 timer / +FA |
| 80048F30 / 34 / 38 | +C0/+C2; +C8/+CA; +D0/+D2 |
| 80048F3C / 40 | Target pointer / input at +194 pointer, +40 |
| 80048F44 / 48 / 4C / 50 | Target slot/root X; Z/height; projected X/Z; region |
| 80048F54 | Main decision snapshot counter |
| 80048F58 | Actor +A8..AB at last attack-selector return |
| 80048F5C / 60 / 64 | Attack-selector actor pointer / returned native input mask / counter |
| 80048F68 / 6C / 70 / 74 | Post-800BF330 actor pointer / return / input / counter |

The trace hooks original epilogues 800C1F40, 800C1730 and return-site 800BF97C, replay displaced instructions, and do not write to either wrestler or input controller. Resident code/data ranges were screened against direct static references in all three retail binaries. No runtime proof of scratch exclusivity or mod compatibility beyond these tested inputs.

## Offline verification
Retail files reacquired from owner's private Drive; SHA-256:
- SLUS_009.63: 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR: 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR: d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426

20,441 isolated instruction assertions passed: same-side native apron predicates on signed thresholds in three translated rings and both wrestler slots, unchanged override, regional and non-WW3 conditions, correct native branch continuations in selected cross-ring apron cases, native inward/outward facing arguments with heading math stubbed, unchanged actor bytes after wrapper translation, exact preservation of return and restored stack registers for diagnostic hooks, code overlap and stock rollback. Prior V11 42,707 and V10 10,005 isolated assertion suites rerun. All writes are guarded independently for GAME.OVR. See [halfword audit](Address_Audit.csv). Code caves are not proven safe in full gameplay. No emulator match, physics, AI transition animations, attack behavior or real console test was run.

Reproduction: obtain private retail files, V9–V11 Complete/Stock text files from corresponding research directories, and use included generator/test/disassembler/CPU helper scripts. Run python v12.py and python test12.py; prior scripts v10.py/test10.py/v11.py/test11.py. No copyrighted original binaries or game assets distributed.

## Gameplay test
1. CPU follows from ring 1 into ring 2; move to ring 3 and wait. Watch whether CPU leaves apron and follows or still cycles. Try the reverse and other sides.
2. Allow CPU to reach human inside each of three rings. Do not attack it for a short period; note if CPU resumes normal strikes and grapples or remains idle.
3. If the loop persists, test Apron Routing alone with V11, then Transition Facing separately. If idle persists, use optional RAM trace and provide a normal vs idle screenshot of the range above.
4. Re-test camera, player-controlled rope exits and turnbuckle moves. No changes to ring dimensions, camera parameters, movement or animation speeds.
