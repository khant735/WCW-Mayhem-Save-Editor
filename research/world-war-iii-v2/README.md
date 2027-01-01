# World War III Three Ring Modifier V2 — mirrored middle ring (WIP)

**Historical update:** the project owner subsequently corrected the historical layout to a full-width offset and zero nominal apron gaps. See [V3](../world-war-iii-v3/README.md); the original V2 experiment is retained below.

2027-01-01 · WCW Mayhem PS1 USA retail SLUS-00963 · GameShark only

## Gameplay evidence and correction

The owner tested WW3 V1 at **100%** and reported that it partially works, but the middle ring is offset left rather than right. The original screenshot is preserved unmodified:

![User's 100% WW3 V1 test](evidence/ww3-v1-100-percent.webp)

*V1 gameplay evidence: two visible ring mats/post/rope sets, and the owner's report of incorrect lateral alignment. This is not evidence of all three simultaneously rendered or independently playable.*

The entrance is +Z and rings 1 and 3 remain X=0. Native type-1 transform 80044CFC–80044D5C subtracts camera X/Y/Z from the entity translation before projection; the stock Game and Tur1 cameras face opposite longitudinal directions (camera.dat). The user's entrance-relative view establishes that V1's +X is the wrong direction for the intended offset. V2 uses **−X**, not a universal screen-right direction under every camera.

```text
             ENTRANCE (+Z)
                  Ring 1 [0,0]
                      ↓ 384
                          Ring 2 [−A,−P]
                      ↓ 384
                  Ring 3 [0,−2P]
                      (−Z)
```

A = 952 × preset scale; P = 2A + 384. The logical apron gaps are 384 units, with slightly larger actual mesh gaps. All Y coordinates, wrestler dimensions, movement/animation speeds, and the original ring at the origin remain unchanged. Additional ring posts follow the same translated native type-1 instances; all 12 rope indices use the same ring translations as their corresponding mats and corner posts.

## Codes

| Preset | Ring 2 X/Z | Ring 3 X/Z | Ring instances | World extension | Static ropes | Upgrade only | Undo upgrade |
|---|---|---|---|---|---|---|---|
| 100% | −952 / −2288 | 0 / −4576 | [Ring](GS_100_Ring_Instances_Experimental.txt) | [World](GS_100_World_Extension_Experimental.txt) | [Ropes](GS_100_Static_Ropes_Experimental.txt) | [5-write upgrade](GS_100_Upgrade_From_V1.txt) | [Revert to V1](GS_100_Revert_To_WW3_V1.txt) |
| 125% | −1190 / −2764 | 0 / −5528 | [Ring](GS_125_Ring_Instances_Experimental.txt) | [World](GS_125_World_Extension_Experimental.txt) | [Ropes](GS_125_Static_Ropes_Experimental.txt) | [5-write upgrade](GS_125_Upgrade_From_V1.txt) | [Revert to V1](GS_125_Revert_To_WW3_V1.txt) |
| 150% | −1428 / −3240 | 0 / −6480 | [Ring](GS_150_Ring_Instances_Experimental.txt) | [World](GS_150_World_Extension_Experimental.txt) | [Ropes](GS_150_Static_Ropes_Experimental.txt) | [5-write upgrade](GS_150_Upgrade_From_V1.txt) | [Revert to V1](GS_150_Revert_To_WW3_V1.txt) |
| 200% | −1904 / −4192 | 0 / −8384 | [Ring](GS_200_Ring_Instances_Experimental.txt) | [World](GS_200_World_Extension_Experimental.txt) | [Ropes](GS_200_Static_Ropes_Experimental.txt) | [5-write upgrade](GS_200_Upgrade_From_V1.txt) | [Revert to V1](GS_200_Revert_To_WW3_V1.txt) |
| Retail restore | — | — | [Restore](GS_Restore_Ring_Instances.txt) | [Restore](GS_Restore_World_Extension.txt) | [Restore](GS_Restore_Static_Ropes.txt) | — | — |

Replace the corresponding V1 cheat groups with V2 in a fresh match. Do not enable both versions of the same group concurrently. The five-write upgrade is a reference for editing the complete V1 groups (not a standalone cheat); the reversal restores the V1 values only. At 100% use stock ring scaling; at larger presets retain matching older single-ring V1–V7 codes, particularly V1 Visual, V5 Fence Visual and V6 World Visual. Select World War III event 0D. Start with ring instances and world extension, then add static ropes separately after restarting. Disable modification entries before applying retail restore groups and cold boot. For full stock 100% also restore the older size modifiers. No PPF.

## Native instruction correction

| Address | Function | Retail halfword | WW3 V1 100% | WW3 V2 100% |
|---|---|---|---|---|
| 8004E7B4 | Mat/post X addiu | 11EF | 03B8 | FC48 |
| 8005E348 | World delta X addiu | 0000 | 03B8 | FC48 |
| 8005E350 | World X threshold addiu | 0002 | 0258 | FDA8 |
| 8005E35E | Signed comparison operand order | 0C01 | 01CA | 014E |
| 80068C3C | Rope X addiu | 0000 | 03B8 | FC48 |

The full world comparison changes from 01CA782A (slt t7,t6,t2) to 014E782A (slt t7,t2,t6). V1 stretched X > 600 × scale by +A. V2 stretches X < −600 × scale by −A. All Z < 0 vertices still subtract 2P, and Y is preserved. The same transform applies to original arena.p3o, ww3b.p3o, fence.p3o and fencehi.p3o, preserving the entrance opening at the original center and extending the enclosure on the side occupied by the offset middle ring. The stage/ramp/TitanTron remain at +Z with their existing V6 scale; moving them independently would break the entrance alignment. Mesh stretching can distort textures; world collision and camera are not expanded.

[Original V1 research](../world-war-iii-v1/README.md) documents original retail hashes, event selection, native object allocation, per-instance ownership, model registry, exact loader/attachment and rope packet hooks and code-cave scan. V2 changes no hook or allocator instruction, only five halfwords. See [exact address audit](Address_Audit.csv), [geometry bounds](Geometry_Audit.csv), [offline verification](Verification.txt).

## Limitations

V2 is **offline-tested**, not gameplay-confirmed. The user's partial 100% V1 result is the only WW3 runtime evidence. All 125%, 150%, 200% WW3 presets, entire-scene rendering, allocation/VRAM headroom, rope packet order, match reload/cleanup, stage and entrance alignment in-game, camera clipping, independent collision, rope reactions, turnbuckle interaction, ring transitions, weapons, cage and AI remain unverified. Extra rings are decorative. Existing V1–V7 collision still describes one ring at the origin; do not attempt normal play in rings 2/3. This is not yet a playable 60-wrestler mode.
