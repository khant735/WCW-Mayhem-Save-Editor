# World War III Three Ring Modifier V3 — full-width diagonal layout (WIP)

2027-01-01 · WCW Mayhem PS1 USA retail SLUS-00963 · GameShark only

The project owner supplied a photograph identified as the 1995 World War III setup and corrected the earlier interpretation: rings 1 and 3 align longitudinally, while ring 2 is a full ring width to the right relative to the entrance. Adjacent apron corners appear to meet diagonally. The former 384-unit gap and half-width lateral offset are superseded. The photo is qualitative evidence, not a calibrated measurement; V3 uses the owner-approved nominal layout.

```text
                 ENTRANCE (+Z)
                  ┌─────┐
                  │  1  │
                  └─────┼─────┐
                        │  2  │
                  ┌─────┼─────┘
                  │  3  │
                  └─────┘
                       (−Z)
```

W = 1904 × scale. Ring 1 = (0,0), ring 2 = (−W,−W), ring 3 = (0,−2W). Negative X retains the entrance-relative orientation from V2. This makes the nominal apron gap zero between adjacent rings; it does not mean rings 1 and 3 touch. Their longitudinal gap is one nominal apron width.

## Original apron geometry

Rechecked the original retail MOTEX.BIG (SHA-256 64d7896c54cb6b1ef127b4620d503965644a65ec164986d43a9671c80af4c047). The native coordinate count is the little-endian u16 at offset 6; vertex start is at offset 8, stride 8. The 51-vertex ring.p3o and 153-vertex ringhigh.p3o both have native X bounds −950..949 and Z bounds −949..948, with heights unchanged. All four turnbuckle model horizontal bounds fall within or immediately alongside these mat bounds. The nominal 1904-unit centre spacing thus leaves only 5 units of lateral and 7 units of longitudinal apron clearance at 100%, avoiding coincident/overlapping mat geometry. No literal mesh contact is asserted. At larger scales, fixed-point floor rounding produces proportionally small clearances. See [Apron Clearance](Apron_Clearance.csv).

## GameShark codes

| Preset | Ring 2 X/Z | Ring 3 X/Z | Ring instances | World extension | Static ropes | Edit existing V2 | Restore V2 |
|---|---|---|---|---|---|---|---|
| 100% | −1904 / −1904 | 0 / −3808 | [Ring](GS_100_Ring_Instances_Experimental.txt) | [World](GS_100_World_Extension_Experimental.txt) | [Ropes](GS_100_Static_Ropes_Experimental.txt) | [Upgrade](GS_100_Upgrade_From_V2.txt) | [Revert](GS_100_Revert_To_WW3_V2.txt) |
| 125% | −2380 / −2380 | 0 / −4760 | [Ring](GS_125_Ring_Instances_Experimental.txt) | [World](GS_125_World_Extension_Experimental.txt) | [Ropes](GS_125_Static_Ropes_Experimental.txt) | [Upgrade](GS_125_Upgrade_From_V2.txt) | [Revert](GS_125_Revert_To_WW3_V2.txt) |
| 150% | −2856 / −2856 | 0 / −5712 | [Ring](GS_150_Ring_Instances_Experimental.txt) | [World](GS_150_World_Extension_Experimental.txt) | [Ropes](GS_150_Static_Ropes_Experimental.txt) | [Upgrade](GS_150_Upgrade_From_V2.txt) | [Revert](GS_150_Revert_To_WW3_V2.txt) |
| 200% | −3808 / −3808 | 0 / −7616 | [Ring](GS_200_Ring_Instances_Experimental.txt) | [World](GS_200_World_Extension_Experimental.txt) | [Ropes](GS_200_Static_Ropes_Experimental.txt) | [Upgrade](GS_200_Upgrade_From_V2.txt) | [Revert](GS_200_Revert_To_WW3_V2.txt) |
| Retail restore | — | — | [Restore](GS_Restore_Ring_Instances.txt) | [Restore](GS_Restore_World_Extension.txt) | [Restore](GS_Restore_Static_Ropes.txt) | — | — |

Replace the corresponding WW3 V2 groups with V3 rather than enabling both. The six-write upgrade is an edit to the full, matching WW3 V2 groups, not a complete independent cheat. The six-write rollback restores V2 settings only; retail restoration files are unchanged. At 100%, use the stock underlying ring scale; at 125%, 150%, and 200%, retain the matching older Ring Size Modifier V1–V7 groups, particularly V1 Visual, V5 Fence Visual, and V6 World Visual. Enable before new WW3 event 0D match construction. First test ring instances and world extension, then add static ropes on a fresh match. Disable cheats before restoring and cold boot; for full stock 100%, restore the original single-ring scale modifiers too. No PPF.

## Complete copy-and-paste presets (no prior WW3 V1/V2 required)

These are direct concatenations of the already offline-verified V3 groups, not new instruction patches. Use only one matching preset. A single complete code contains 404 halfword writes; the optional ring/world-only first test contains 260, excluding the experimental static ropes.

| Scale | Complete V3 (ring, world, static ropes) | First test (ring + world only) |
|---|---|---|
| 100% | [Complete](GS_100_Complete_V3.txt) | [Ring + world](GS_100_Ring_World_V3.txt) |
| 125% | [Complete](GS_125_Complete_V3.txt) | [Ring + world](GS_125_Ring_World_V3.txt) |
| 150% | [Complete](GS_150_Complete_V3.txt) | [Ring + world](GS_150_Ring_World_V3.txt) |
| 200% | [Complete](GS_200_Complete_V3.txt) | [Ring + world](GS_200_Ring_World_V3.txt) |
| Retail restoration | [Restore all WW3 groups](GS_Restore_Complete_WW3.txt) | — |

At 100%, start from the original stock single-ring scale. No earlier WW3 cheat is needed. At larger scales the matching underlying single-ring V1/V5/V6 visual scale groups are still required as explained above. Do not use the full entry simultaneously with the first-test entry or individual V3 groups. Disable all WW3 modifications before restoring, and cold boot. This is not a test of native cheat-device line capacity; if the cheat engine limits entry length, use the individual V3 groups.

### Future ring-to-ring gameplay

Near-touching diagonal apron corners suggest a natural turnbuckle-to-turnbuckle transfer opportunity, as the owner observed from the 1995 photograph. This is an interpretation, not verified historical footage of such a jump. A future gameplay implementation must first track active ring ID, convert ring-local collision and turnbuckle coordinates, and independently handle destination selection, animation landing, height, collision, rope state and AI. The present V3 creates decorative rings only; no ring transfers are implemented or gameplay-tested.

## Six native halfword changes per preset

| Address | Function | Retail | WW3 V2 100% | WW3 V3 100% |
|---|---|---|---|---|
| 8004E7B4 | Mat/post X addiu | 11EF | FC48 | F890 |
| 8004E7B8 | Mat/post Z addiu | 00FF | F710 | F890 |
| 8005E348 | Arena lateral delta addiu | 0000 | FC48 | F890 |
| 8005E34C | Arena longitudinal delta addiu | 0007 | EE20 | F120 |
| 80068C3C | Static rope X addiu | 0000 | FC48 | F890 |
| 80068C44 | Static rope Z addiu | 0008 | F710 | F890 |

The mat/post and static rope loops already use zero X and twice the signed Z for the third ring. V3 changes only the two translation immediates in each loop. Both share the same signed centre translations; all original Y coordinates, the original ring at (0,0), wrestler scale, movement and animation speed remain untouched.

V3 retains the signed world comparison 014E782A (slt t7,t2,t6). The world loop maps X < −600 × scale to X−W, Z < 0 to Z−2W, keeping Y and the fourth vertex word unchanged. Original arena.p3o, ww3b.p3o, fence.p3o and fencehi.p3o are extended consistently. The longitudinal delta is reduced by 768 units vs V2 at each scale; the lateral delta is twice V2. Stage/ramp/TitanTron remain on the +Z entrance end with their existing same-scale V6 world geometry. No additional stage transformation is applied. Bounds are sufficient for the intended layout; piecewise stretching is not a new arena mesh and does not prove seam/texture/camera correctness.

See [exact original/replacement halfwords](Address_Audit.csv), [model bounds](Geometry_Audit.csv), [offline verification](Verification.txt), [V2 research](../world-war-iii-v2/README.md) and [native V1 analysis](../world-war-iii-v1/README.md).

## Verification and limitations

V3 is offline instruction-tested. The only earlier WW3 gameplay evidence is the user's partial 100% V1 test; V2 and V3 have no reported gameplay confirmation. No extra code-cave addresses or hooks are introduced, and the original code/restoration audit is retained. The native allocator, GPU/VRAM, reload/cleanup, actual ropes and corner projection, arena seams, camera clipping, independent collision/AI, weapon placement in extra rings, rebounds, climbing, transitions, cage and 60-wrestler play remain unverified. Extra rings are decorative: the underlying collision remains for ring 1 only.
