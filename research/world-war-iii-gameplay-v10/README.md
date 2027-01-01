# World War III Gameplay V10 — 100% — SLUS-00963 USA retail
2027-01-01. Experimental GameShark-only turnbuckle/paired motion corrections.

Owner gameplay confirmation: V8 camera worked; V9 now allows proper ring 3 exit. Turnbuckle moves in rings 2 and 3 remain problematic in V9. Preserve V9 complete unchanged as the base. V10 is not gameplay-confirmed and does not claim every corner move is fixed.

## Use
Fresh boot of the original USA retail game, World War III event 0D, ordinary singles, 100% geometry. DuckStation interpreter recommended; disable other WW3 codes, DBGMNU, V5/V6, V7 lock and optional landing. Use one Complete file OR V9 Complete plus Additional (or selected independent modules), not both. All overlay halfword writes retain independent D00B08E0 0006 guards. No PPF.

| Code | 16-bit writes | Undo |
|---|---:|---|
| [Complete V10](GS_100_Complete_WW3_V10.txt) | 2775 | [Stock restoration](GS_Restore_Stock_WW3_V10.txt) |
| [Additional only](GS_100_WW3_V10_Additional.txt) | 504 | [V10 → V9 rollback](GS_Rollback_WW3_V10_to_V9.txt) |
| [Paired anchor](GS_100_WW3_V10_Paired_Anchor.txt) | 78 | [Undo](GS_Restore_WW3_V10_Paired_Anchor.txt) |
| [Bone proximity](GS_100_WW3_V10_Bone_Proximity.txt) | 42 | [Undo](GS_Restore_WW3_V10_Bone_Proximity.txt) |
| [Approach gate](GS_100_WW3_V10_Approach_Gate.txt) | 100 | [Undo](GS_Restore_WW3_V10_Approach_Gate.txt) |
| [Predicted landing](GS_100_WW3_V10_Predicted_Landing.txt) | 42 | [Undo](GS_Restore_WW3_V10_Predicted_Landing.txt) |
| [Paired motion](GS_100_WW3_V10_Paired_Motion.txt) | 168 | [Undo](GS_Restore_WW3_V10_Paired_Motion.txt) |
| [Paired landing](GS_100_WW3_V10_Paired_Landing.txt) | 74 | [Undo](GS_Restore_WW3_V10_Paired_Landing.txt) |

Disable the outgoing codes first. Rollback returns V10 sites to V9/original values (504 writes); stock restores 2785 halfwords, including the dormant V9 optional landing sites. Neither restoration resets live wrestler/object state; reboot to reload clean overlay and match state.

## Retail trace
Actor slots 800F99A8 and 800F9B48, stride 0x1A0. Root signed X/Z at +06/+08; projected coordinates +0C/+0E originate in native 800C2608–800C2628; opponent pointer +17C; target +22/+24. Ring centres at 100%: (0,0), (-1904,-1904), (0,-3808). V3 selector 800588C4 supplies offsets to add world→local, subtract local→world. It selects using actor root (heuristic, not persistent membership). Y untouched; actor world positions and native animations remain world-space.

- Paired anchor: 800B8E04–800B8E3C sets fixed ±504 target and twice-local facing point for paired state 50. Evaluate signs in local root frame, return world anchor and world facing point separately (not twice the world anchor). 800B92CC localizes the ±664 rectangle check; original branches retained. The paired target is tied to the initiating wrestler's selected ring.
- Bone proximity: 800BDA64 uses native skeleton point cache 800A2590, indexed by slot at actor +04, stride 0xA0. 800BDACC reads X and Z from each 8-byte point. Offset only these reads; cached world pose remains unchanged. Original margins, region and native scan retained.
- Approach gate: 800B9A04 follows the skeletal check, selects dominant opponent root axis and compares actor target +22/+24 against opponent's position. Both in the opponent's local frame; stock quadrant/directional semantics and epilogue preserved. No change to reach, run speed or position.
- Predicted landing: state 97 (dispatch table 800B0B38+97*4 → 800CC91C), native 800439A4 returns a projected world point in shared scratch at 8008E0C0. 800CC988 redirects classification and trajectory-correction math to a local copy of this X/Y/Z in dead input stack space +90. Scratch remains world; original ±760 and ±952, height/state logic, delta and later timing stay native.
- Paired motion: states 100/101/102 dispatch to 800CBC14/800CBAE0/800CBA28. 100 compares opponent projected X/Z to ±760 then own projected position to ±625, computes native signed 16.16 velocity delta over 10 frames and copies it to partner. Correct opponent and actor independently using their own root selectors; no forced movement. States 101/102 select directional deltas from projected coordinate signs with native 15/10-frame divisors. Redirect to scratch local X/Z and keep all native quadrant branches and original rate stores +130/+134. Neither modifies animation duration.
- Paired landing: states 95/98 share 800CC100, state 99 starts 800CBFCC. Native projected world output at 800CC164/800CC030 is classified with ±952. Keep world XYZ in original stack slots (later 800CC4FC/800CC510/800CC570 subtract world roots/targets), use independent scratch local X/Z for the region comparisons only (800CC170/19C/1D4/1F4 and 800CC03C/068). This avoids subtracting a world root from a local target. No cross-ring trajectory is added.

V9 apron and running exit, corner helper and V8 camera addresses unchanged. No new camera, ring height, wrestler scale, speed, weapon, collision radius, object allocation, rope count or animation-data modifications. Existing V3/V4 local entry, rope and turnbuckle helpers remain. No earlier optional landing clamp is added.

## Offline validation
Original private retail files SHA-256:
- SLUS_009.63: 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR: 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR: d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426

10,005 isolated MIPS assertions passed using actual native instructions with delay-slot and load-delay handling. Translated ring 2/3 behavior compared to native/V9 ring 1 for paired anchor and facing, rectangle thresholds, bone tables, approach, state 97 classification and integer delta calculation (before duration division), state 100–102 rate writes including division, state 95/98/99 projected classification and world stack retention. Both actor slots, positive/negative axes, native boundary edges, both opponent region categories, and V9 apron exit state effects compared. V9 complete exact prefix and V10 zero overlaps with all V9 stock restore sites (including optional restore); exact original halfwords in [Address audit](Address_Audit.csv). Seven resident islands screened for external direct jumps, branch targets and apparent pointers in the three binaries by scan.py; no static external references found, but dynamic calls/memory reuse cannot be ruled out. No actual full-game emulation, recompiler, hardware, move-animation sequence, cross-ring jump or CPU AI test performed.

Reproduce with private retail binaries in working directory; copy [V9 Complete](../world-war-iii-gameplay-v9/GS_100_Complete_WW3_V9.txt) and [V9 Stock](../world-war-iii-gameplay-v9/GS_Restore_Stock_WW3_V9.txt) there, unchanged. Run python scan.py, python v10.py, python test10.py. No retail binaries distributed.

## Remaining gameplay validation
1. Same 100% WW3 singles match as V9. Verify normal ring 1, V8 camera and ring 3 exit still behave normally.
2. Test each of four corners of rings 2/3: walk/run to corner, climb, stand, dismount. Test CPU and player.
3. Corner grapple and diving attacks on standing/grounded opponents; note whether problem is initiation, pose/paired placement, travel, overshoot, or recovery height. Record move name, ring and corner. Test opponent in same and other ring separately.
4. Test ring re-entry, apron standing/exits, Irish whip/rebound regression. Report any camera change.
5. If regression, reboot into V9 or isolate modules using their undo files. Shared state/animation trajectories, cross-ring travel near touching apron corners, CPU decisions and ring identity remain experimental; a complete turnbuckle fix is not established until gameplay tests pass.

## Subsequent owner gameplay report (2027-01-01)
At 100% V10, attempting to exit from the middle of the ropes in ring 2 warped the wrestler to a turnbuckle climb. Owner confirmed this occurred only in ring 2. V10 turnbuckle/dive improvements remain unconfirmed. See [V11 focused correction and offline reproduction](../world-war-iii-gameplay-v11/README.md).
