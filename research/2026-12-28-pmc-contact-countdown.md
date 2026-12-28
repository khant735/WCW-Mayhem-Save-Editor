# PMC contact, pending-action countdown and response inspection (WIP)

Baseline: 7d47e490d2db3b5189c024103a6817933a529ac0.
Build 135's Windows workflow (run 52364760170) completed both the
Vulkan shader and Windows build jobs successfully. This pass uses
the two original DATA.BIG files, main executables and distinct
 GAME.OVR files, without altering them. Addresses below are virtual
addresses, mapped from the overlay bases July 0x800B4260 and retail
0x800B08E0. They describe static code evidence, not a runtime capture.

## Pending action and linked actor evidence

| Observation | July | Retail |
|---|---|---|
| Link pointers +0x18C and +0x17C, call state helper with 0x10 | 0x800BDCE4–EC | 0x800BAB78–80 |
| Response initializer call, arguments 1 and 1 | 0x800BDD18 | 0x800BABA4 |
| Metadata +0x19 nonzero path sets +0x92/+0x91 to 1, +0xCE to 5 | 0x800C54CC–F0 | 0x800C2AF0–B14 |
| Reciprocal +0x188 actor links when +0x18C non-null | 0x800C54F4–FC | 0x800C2B18–20 |
| Zero +0xCE on other path | 0x800C5508 | 0x800C2B2C |
| Store new/pending ID in +0xD2, set +0xAC to 1 | 0x800C5540 / 0x800C5584 | 0x800C2B64 / 0x800C2BA8 |
| Decrement nonzero +0xCE, skip downstream update while still nonzero | 0x800C50B8–D0 | 0x800C26DC–F4 |
| +0xAC gated update clears flag, transfers +0xD2 to +0xD0 | 0x800C5154–90 | 0x800C2778–B4 |
| Separate caller reads linked actor +0xCE before class-dependent handling | 0x800C00DC–0x800C0128 | 0x800BD1F0–0x800BD23C |

A real countdown exists and is initialized to 5 for this
metadata branch. The pending/current-action transfer is gated by it.
The two revisions share this pattern. However the animation
initializer can itself call a main-executable routine BEFORE the
countdown expires (July 0x800C5570, retail 0x800C2B94), depending
on the previous ID. Thus five handler invocations is **not**
verified as five visible PMC frames, nor does it establish an
attacker-to-victim timeline for every move. Other paths also
write +0xCE. Do not apply a universal five-tick automatic delay.

## Orientation and contact

Both revisions contain matched computations in the first response
selector caller. July 0x800BC16C–0x800BC2EC / retail
0x800B8E54–0x800B8FD4 call an executable helper twice on applicable
paths, use 4096-unit angular wrapping, a conditional 2048-unit
adjustment, combine linked actor +0x44 with an angle and write
+0xEE. The resulting helper coordinates contribute to a
position difference against the linked actor +0x6/+0x8.
July 0x800BC558–C8 / retail 0x800B9240–B0 conditionally snap
two halfword coordinates when absolute differences are less than
9 and store target coordinates in +0x22/+0x24. These are native
contextual contact/orientation mechanisms, not a constant
opponent spacing or always-180-degree rule.

The desktop controls remain independent user-chosen position,
yaw and relative root travel. No reconstructed actor behavior
or collision logic is introduced. Exact helper semantics, axis
mapping, native timing of translation and contact are unverified
without an emulator/runtime trace. The decoded root stream
remains preserved, and both delayed rotation and root samples
are evaluated at the same local integer tick.

## Hogan and remaining namespace gaps

The original banks re-confirm Hogan row 84 equipped PWRSLAM
(July 231 / retail 237), row 85 response (232 / 238), durations
105/83. The separate LEGDROP row 57 (328 / 334) has class 9,
default response 264 / 270 and two conditional candidates
267/262 / 273/268. None of this proves the ground leg-drop
record is the second stage of the Running Leg Drop finisher.
No equipped ID, move title, record or bank association is changed.
The linked countdown/current-action mechanism is not evidence
of a specific chained suplex, running grapple, cutter, submission
or finish sequence.

The previous numbered-slot inventory counts 30 July gaps with
no same-numbered legacy footer, and 40 retail gaps, not 30
confirmed gameplay states. Recounting its action classes:

| Class | July | Retail |
|---|---:|---:|
| 20 | 19 | 19 |
| 4 | 6 | 3 |
| 18 | 3 | 5 |
| 10 | 1 | 5 |
| 14 | 1 | 4 |
| 17 | 0 | 1 |
| 12 | 0 | 1 |
| 9 | 0 | 1 |
| 5 | 0 | 1 |
| Total | 30 | 40 |

The 19 consecutive class-20 slots 122–140 in July correspond
numerically to retail 128–146; only two in each have the response
role flag set (136/138 and 142/144). This cluster is a useful
investigation target, not proof of its gameplay meaning or that
the other IDs are unused. See the [full gap inventory](pmc-census-2026-12-28/numbered-slot-gaps.tsv)
and [legacy fingerprint crosswalk](pmc-census-2026-12-28/legacy-crosswalk.tsv).
No additional legacy owner is established.

## Editor inspection correction

Character scene now allows a manual response start delay of
0–255 ticks per Automatic response slot, default zero. Select
the participant and response variant, enter the offset, then
Apply slot/Save scene. The response holds the first pose while
waiting and its last pose after completion. Its root and attached
prop use the same shifted local tick. The scene span extends
through the delayed end; the primary remains at its terminal
sample rather than restarting. Idle/manual/bind modes do not
use the offset. Existing zero-delay playback is unchanged.
The older side-by-side Compare pair remains simultaneous.
This is an optional inspection tool, not a native automatic
delay or proof of reconstructed contact. Use the existing yaw,
root travel and position controls to inspect alignment.

## Validation

All six portable PMC tests passed; the scene test covers zero
and positive offsets, start and end holds, unaffected idle,
one-tick response and bounds. MayhemPmcAudit --list additionally
samples each strict pair at 1, 30 and 255 tick inspection offsets
(artificial test values, not native timing estimates).

| Result | July | Retail |
|---|---:|---:|
| Original banks | 67 | 67 |
| Decodes / rejected | 5550 / 0 | 5556 / 0 |
| Strict pairs | 1330 | 1326 |
| Delayed scene ticks tested (three offsets) | 777005 | 774310 |

Both main executable profiles matched scale 336. SHA-256 before
and after matched for all six inputs. No game binaries were
modified or included in the commit. Windows build for the
updated commit is tracked separately by GitHub Actions. Original
model archive and emulator runtime captures were not available;
visual contact, native reaction start, and full chains remain WIP.
