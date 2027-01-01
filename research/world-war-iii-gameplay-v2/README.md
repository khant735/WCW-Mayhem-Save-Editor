# World War III — Gameplay V2: extra-ring apron collision (user-confirmed)

2027-01-01 · USA retail SLUS-00963 · GameShark only

**User-confirmed V1 travel:** wrestlers can walk around all three rings up to the guardrail fences. Rings 2 and 3 have no physical boundary like ring 1: wrestlers can pass through them and cannot climb into them from ringside. This is the gameplay result reported by the owner; no independent emulator gameplay was performed.

**Owner gameplay confirmation (2027-01-01):** V2 adds an outside boundary edge to rings 2 and 3; the wrestler still cannot enter either by climbing onto the apron or running into the ring. Test scale not explicitly specified. [Gameplay V3](../world-war-iii-gameplay-v3/README.md) is the separate offline-tested entry experiment.

V2 is the first **additional apron collision** experiment. It is not a completed three-playable-ring match. The layout and outer travel remain unchanged.

## Install

Keep the working V3 placement and V1 travel (or the existing matching complete V3 + Travel entry). Add exactly ONE of the following additional entries, matching the active ring scale. Start with 100%, ordinary singles, World War III event 0D, unmodified USA retail, fresh boot, preferably interpreter. No other experimental cheats. The larger sizes have not been gameplay-confirmed. Do not combine sizes. Each supplement contains 158 halfword writes, plus two overlay condition lines. If splitting for a cheat device, keep each condition paired with its following write; physical GameShark capacity and timing are not tested. Disable the supplement and reboot to recover V1; the restoration entry restores only the V2-owned addresses and leaves the matching V3+Travel configuration intact. A fresh boot is preferred to changing executable instructions live.

| Ring size | Additional code | Restore V2 only |
|---|---|---|
| 100% | [158 writes](GS_100_WW3_Apron_Collision.txt) | [Restore](GS_Restore_WW3_Apron_Collision.txt) |
| 125% | [158 writes](GS_125_WW3_Apron_Collision.txt) | [Restore](GS_Restore_WW3_Apron_Collision.txt) |
| 150% | [158 writes](GS_150_WW3_Apron_Collision.txt) | [Restore](GS_Restore_WW3_Apron_Collision.txt) |
| 200% | [158 writes](GS_200_WW3_Apron_Collision.txt) | [Restore](GS_Restore_WW3_Apron_Collision.txt) |

## Reverse engineering

The native movement update at 800C630C calls 800CDA94 (original instruction 0C0336A5, delay slot 02002021). The next instructions test v0 and set actor+89 when a collision occurs. The supplement replaces only that JAL, guarded by D00B08E0 0006, with a resident wrapper at 80042414. The wrapper calls the original boundary routine first, preserving its result, and only then runs additional collision for event 0D and actor region 2 (ringside). Ring 1's original behavior is retained. Helper at 8003B99C calls the existing native leaf 800CFF34–800D00AC which uses an apron AABB overlap and projected-position quadrant to push the wrestler out. Rather than setting global ring offsets, the helper copies just eight halfwords into a stack-local actor-shaped scratch region. It translates to ring-local X/Z, calls the native leaf, translates the corrected root back, and copies only X/Z to the real actor if changed. It returns the OR of original and extra collision results. No global active-ring state or persistent actor layout changes; ring ID is effectively selected independently per invocation, not persisted for entry/exit. When both rings can overlap the bounding box, ring 2 has priority for this pass. Corner behavior needs gameplay testing.

| Geometry | 100% | 125% | 150% | 200% |
|---|---:|---:|---:|---:|
| Apron half-width A | 952 | 1190 | 1428 | 1904 |
| Ring 2 world center X/Z | -1904/-1904 | -2380/-2380 | -2856/-2856 | -3808/-3808 |
| Ring 3 world center X/Z | 0/-3808 | 0/-4760 | 0/-5712 | 0/-7616 |

The native leaf's stock ±952 and scaled single-ring values are left in place. 800CFF34 checks xmin/xmax/zmin/zmax at +10C/+10E/+110/+112; signs and magnitudes of projected root +0C/+0E select side, and +06/+08 receive the displacement. The shim feeds a stack-local copy of those fields only. Native bbox generation occurs at 800CD2D0; the validity of cached bounding boxes in all runtime states remains untested.

## Ring travel and height trace (not patched by V2)

| Routine | Finding / risk |
|---|---|
| 800CC3CC–800CC418 | Origin-centered projected region classifier; +16C is region (1 canvas, 2 floor, 3 apron), not ring ID. |
| 800CF7D8 | Uses projected region and actor state; actual +68 must also remain coherent. |
| 800CF3F8–800CF440 | Sets region +68 and associated +12 reference; changing +68 alone is not sufficient. |
| 800CF444 onward | Height/state dispatch, writes actor +0A; retains stock Y/height rather than scaling vertically. |
| 800BA52C / 800BA1D8 | Manual entry dispatcher and proximity/side gate; gate uses origin-centered actual +06/+08. |
| 800C8480 / 800C8638 | Floor entry / apron-to-ring state handlers with animation counters and transitions. |
| 800D0800–800D0838 | Running proximity gate uses stock ±1048, not an extra-ring center. |
| 800B7A70 / 800B7B9C | Rope/run and apron-side logic; B7B9C compares magnitude of root coordinates about zero. |
| 800BD994–800BD9CC | Turnbuckle anchors choose signs from world root; without localizing, anchors point to ring 1. |

Do not simply force the actor region to canvas/apron or relax the entry gate alone: those downstream origin-based calculations can lead to incorrect heights, snapping to ring 1, and broken rebound/exit destinations. A later patch needs persistent per-actor ring context, localized movement and animation anchors plus safe conversion back to world coordinates, including both actors in paired actions. None of these transition, running-entry, rope, rebound, turnbuckle, grappling, diving, cage or AI-pathing fixes is claimed implemented here. The supplement does not modify wrestler size, Y, speed, animation timing or gameplay region.

## Offline verification

Original binaries from private retail archive (not included):
- SLUS_009.63 SHA256: 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR SHA256: 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR SHA256: d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426

158 writes at each scale; exact retail halfword restoration, zero overlapping halfword addresses with single-ring consolidated, V3 placement and V1 travel audits. Resident replacement ranges are in apparently unreferenced routines at 80042414 and 8003B99C; aligned direct branch/jump, literal pointer and nearby LUI/addiu/ori scans of all three binaries found no incoming references into either original function. Indirect references and runtime occupancy are not exhaustively proven. The overlay hook is guarded. The test executes the new MIPS wrapper/helper and actual retail CFF34 leaf with matching scaled immediates; the original outer boundary routine is stubbed to return 0/1 (its previous V1 implementation is not changed). 1,536 isolated tests cover four sizes, both extra rings, all four sides, three bbox radii, contact/no contact, event and region gating and original return preservation. Unchanged test actor bytes other than root X/Z and restored stack/return address are checked. These are not full game simulation or emulator tests.

[Exact halfword audit](Address_Audit.csv) · [Generator and offline tests](generate.py) · [Cave scan](scan_caves.py) · [Verification output](Verification.txt). To rerun, put the original binaries alongside the script and copy d.py from ring-boundary-v4, cpu.py from world-war-iii-gameplay-v1, and Address_Audit.csv from single-ring-complete, world-war-iii-v3, world-war-iii-gameplay-v1 as ring.csv, ww3.csv, travel.csv respectively. Run python generate.py.

## First gameplay test

Use 100%; walk toward each side of rings 2 and 3, both with the player and CPU; verify they stop at the apron rather than walk through it. Then circle the near-touching corners, check guardrails and ring 1 entry/exit remain intact, and approach each apron at a run. Do not expect to enter rings 2 or 3 yet. Report any clipping, trapping, sudden displacement, or changed ring 1 behavior. If it fails, disable V2 and reboot.
