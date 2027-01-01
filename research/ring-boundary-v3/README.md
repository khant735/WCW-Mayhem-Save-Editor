# Ring Size Modifier V3 — running and turnbuckle follow-up (2027-01-01)

USA retail SLUS-00963 only. User's V2 gameplay report: walking now reaches the ropes, running stops short, and climbing leaves the wrestler suspended in the air away from the enlarged turnbuckle. This confirms a walking improvement, not V2's entire collision system. The earlier Goldberg screenshots show the pre-correction gap; they are not V3 screenshots.

**Subsequent user runtime report (2027-01-01):** V3 works and ring exit now works, but climbing or running back into the ring fails. See [V4 re-entry follow-up](../ring-boundary-v4/README.md) for isolated offline-verified entry gates and the V2 apron prerequisite. Exact enabled optional groups and percentage were not reported.

## Installation / independent tests

Use the existing same-percentage Visual and Gameplay codes from the [main README](../../README.md) plus the working [V2 Body Bounds](../ring-boundary-v2/README.md) group. Preserve your tested V2 configuration. On a clean boot at 125%, add group 01 alone and test running on all four sides. Then add group 02 and test all four corners. Group 05 is a separate linked-running-travel candidate (possible Irish whip path). Groups 03 and 04 are optional experimental expansions; do not enable them initially. Never mix percentages. Restore a group with its matching GS_100 file after disabling the modified version; restart/reload the match. To return the entire game to 100%, also disable and restore the V1 and V2 groups separately and cold boot. No PPF.

| Group | Writes | Evidence |
|---|---:|---|
| 01 Running Rope Transition | 8 | Offline branch and setup execution; gameplay untested |
| 02 Turnbuckle Climb Anchor | 2 | Offline actual anchor callsites and stepping; gameplay untested |
| 03 Corner Interactions Experimental | 16 | Anchor callsites executed; saved-root/AI formulas static only |
| 04 Paired Movement Experimental | 24 | Static region-1 projected-position rollback trace; gameplay untested |
| 05 Linked Running Travel | 2 | Offline distance branch execution; exact animation/Irish whip gameplay mapping unconfirmed |

All values and original full opcodes: [Address_Audit.csv](Address_Audit.csv). [Verification results](Verification.txt).

## Retail provenance and arithmetic

SHA256 (private originals, not distributed):
- SLUS_009.63: 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR: 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR: d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426

GAME.OVR RAM base 800B08E0. Each low-halfword write is individually guarded with D00B08E0 0006 (GAME versus FLUFF, not a universal overlay signature). No opcode, register, wrestler dimensions, Y coordinate, speed or animation timing instruction changed. Offsets from scaled horizontal edges are kept fixed rather than inflating wrestler clearances. R is logical half width/length; P is physical rope endpoint.

| Size | R | P | First running trigger abs(root) | Faster original rebound threshold (strictly greater than) | Primary corner anchors | Linked distance limit (inclusive) |
|---|---:|---:|---:|---:|---|---:|
| 100% | 760 | 768 | 481 | 600 | 696 / 728 | 1520 |
| 125% | 950 | 960 | 671 | 790 | 888 / 920 | 1900 |
| 150% | 1140 | 1152 | 861 | 980 | 1080 / 1112 | 2280 |
| 200% | 1520 | 1536 | 1241 | 1360 | 1464 / 1496 | 3040 |

## Running / rope transition and rebound

- 800B8454 calls 800B7A70 after movement in region 1. The latter evaluates actor obstruction (+86), flags (+AB/+40), and directional root/target constraints. 800B7524 tests requested horizontal target coordinates (both outside means reject); V1 already scales its logical ring limit.
- 800B7B18/B7B44 and B7B30/B7B6C implement positive and negative directional checks: stock +481 / -480 (strict asymmetric comparisons yield magnitude 481). New constants R-279 and -(R-280). This delays the rope action instead of changing how fast the wrestler moves.
- 800B7570 sets action 73 with opposite-axis target +/-1600 and inward velocity +/-8, increased to +/-16 above the original 600 threshold. B76BC/B77A0 and B76EC/B77D0 adjust the two threshold pairs, not the velocities. The opposite target and direction/angle math remain original.
- Action 73 dispatch at 800CA0E0 calls 800B7928 (motion advance, frame-14 branch), sets animation ID 87 at 800CA10C; fallback action 6 at 800CA1DC. The original +/-64 adjustment at CA130 and timers are unchanged. Full rope animation alignment, player-to-player collision and actual rebound remain live tests.
- 800C7228 (action 32) switches animation 55 to 89; 800C7258 keeps speed +40 = 6. During animation 89, 800C729C/C72C4 compare absolute differences between root X/Z (+6/+8) and linked wrestler (+18C) saved positions (+38/+3A). If either reaches 1521 (2R+1), 800C72EC transitions to state 3. Group 05 scales the span to 2R+1, leaving both speed and animation IDs intact. This is a genuine linked-running distance cap, but the precise identification as an Irish whip animation/state is not proven by footage. Do not assume every Irish whip now works.

## Corners, climb, stand, dive and dismount

- 800BA52C -> 800BA0D8 selects corner eligibility/direction and state 43; 800C81BC invokes the V1-scaled corner movement target at 800BDED0 (stock 712). Earlier region/direction flag setters (including 800CF5E0 with 472/264 thresholds) remain unchanged because user can already climb.
- 800C828C (stock 240502B8, 696) and 800C8B80 (240502D8, 728) call 800BD994 at 800C8290 and 800C8B84 respectively. The delay slot copies the X argument to Z. BD994 uses the actor's signed X/Z quadrant independently and steps toward the signed target by at most 16 units per axis. This is why a common pair covers all four corners. Group 02 uses P-72 and P-40: it follows the scaled rope endpoint without scaling the wrestler's stance offset.
- State 43 dispatch 800C6544 leads to animation 32 (800C8278), region 4 (800C82D8), then state 49 (800C8308). State 50 at 800C8AE4 has animation 34 path to the 728 anchor; alternate animation-75 path loads 568 in the jump delay slot at 800C8B58. That alternate belongs to optional group 03, not group 02.
- State 49 handler 800C8344 selects animation 106 and sets Y=768 (800C83A8/AC); 800C8434..8460 chooses opponent X/Z or fallback (8,8). State 51 at 800C96AC uses Y=852 (800C96C8..9714), selects animation 104 and transitions to state 48 (800C9774). State 48 at 800C8900 selects animations 17/18/91/103 and invokes landing/transition helpers 800CF7D8 and 800CF3F8 (800C8AC0/AD4). 800CF444 distinguishes region-4 Y=852 for states 50/51 and Y=768 for state 49. None of these heights or animations are patched; animation names/actual gameplay phases are inferred from dispatch and positions, not visually confirmed. No separate dive or dismount fix established yet.
- Group 03 also shifts BD994 callsite targets 568 at C754C and 504 at C7588/C9560 by P-768, saved horizontal references +1E/+20 in BB558..BB5D0 for corner states 51/50 by R-760, and AI region-4 target magnitudes at C0DA4..C0DC8 by R-760. The anchor paths were executed offline; saved-root and AI behavior remain experimental.
- Group 04 shifts 12 paired negative/positive projected horizontal rollback comparisons from -679/+680 to -(R-80)+1 / R-80. These are region-1 coupled movement checks; not proven to be exclusively Irish-whip or grapple interaction code. Optional only.

## Verification and limits

A small original Python instruction interpreter executes ROM-backed instructions with branch/load delay handling. It is not a complete PS1 emulator. Tests include state setter/transition stubs and zero other active actors for isolated running setup. The actual anchor helper and linked-travel comparisons execute without a stub. The matrix covers stock plus all three scales, both directions/axes and all four corner quadrants; 628 isolated cases passed. All 52 writes per scale round-trip GAME.OVR byte-for-byte, avoid V1/V2 addresses, and guard out the supplied FLUFF.OVR. This verifies instruction edits and isolated behavior, not gameplay. Code-cache/recompiler timing, actual rope contact, rebound animations, Irish whips, corner standing/dive/dismount, AI, cage, ringside and camera still require actual matches. 200% may exceed the stock outer geometry; it is diagnostic only. 

Reproduce in a private directory: copy d.py, build.py, test.py and original files there, copy V2 Address_Audit.csv as v2.csv, supply the V1 GameShark ZIP via V1_AUDIT_ZIP (or name it Mayhem-USA-Ring-Scale-GameShark.zip), then run python test.py. Generated files are in out/. No copyrighted retail binaries are included in this directory.
