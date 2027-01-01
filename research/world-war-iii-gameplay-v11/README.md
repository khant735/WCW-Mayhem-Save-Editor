# World War III Gameplay V11 — ring 2 rope-exit correction (100%, USA retail)
2027-01-01. GameShark only. Experimental: user reported that at 100% V10, attempting to leave ring 2 from the middle of the ropes warped the wrestler into a turnbuckle climb. User confirmed this symptom is exclusive to ring 2. V8 camera and V9 ring exits previously confirmed. No new report confirming V10 turnbuckle/diving improvements.

**Subsequent gameplay confirmation (2027-01-01):** the owner reports V11 works for the ring 2 rope-midpoint exit. The CPU sometimes loops entering/exiting ring 2 until the human approaches and retargeting occurs; the CPU can also follow then stand idle instead of attacking in all rings. See [V12 AI routing and diagnostics](../world-war-iii-gameplay-v12/README.md). V10 turnbuckle/diving improvements are not independently confirmed.

## Codes
Use one Complete code on a fresh boot, World War III event 0D, ordinary singles, 100%. Disable other WW3 codes including optional landing and DBGMNU. Alternatively keep V10 Complete and add Additional only. All overlay writes guarded independently.

| Code | Halfword writes | Restore |
|---|---:|---|
| [Complete V11](GS_100_Complete_WW3_V11.txt) | 2885 | [Stock](GS_Restore_Stock_WW3_V11.txt) |
| [Additional only](GS_100_WW3_V11_Additional.txt) | 110 | [Rollback V10](GS_Rollback_WW3_V11_to_V10.txt) |
| [Corner Flag](GS_100_WW3_V11_Corner_Flag.txt) | 36 | [Undo](GS_Restore_WW3_V11_Corner_Flag.txt) |
| [Corner Dispatch](GS_100_WW3_V11_Corner_Dispatch.txt) | 74 | [Undo](GS_Restore_WW3_V11_Corner_Dispatch.txt) |

Disable outgoing codes and reboot when changing versions. Stock restores 2895 halfwords including dormant V9 optional sites. Restoration restores instructions/data, not live animation state.

## Native trace
The symptom can be reproduced in isolated native code, not merely inferred from the picture. At 100% ring 2 centre is (-1904,-1904); (700,0) locally is (-1204,-1904) in world space. The original per-wrestler corner-flag update at 800BDB94 reads world X/Z at 800BDC94/800BDC9C; if both absolute components are at least 472 (actor +40 < 5) or 264 (otherwise), 800BDD2C sets bit 0 of byte +79. Both world components exceed these bounds even at ring 2 rope midpoints. In ring 1 the equivalent local coordinate has one component zero. This is an existing unlocalized path, not a demonstrated V10-specific change.

Input dispatch 800BF4E8 calls 800BA52C. It calls corner gate 800BA0D8 first; 800BA150 reads +79, 800BA158 tests bit 0, the original direction tests follow (V4 already localizes quadrant at 800BA170). If successful, 800BA54C sends state 43 to 800B8A14. Only after corner gate fails does 800BA550 call the V3-localized 800BA1D8; standing on canvas then uses state 45 at 800BA5E4. This priority explains why the wrong corner flag supersedes the intended exit. No warp or animation trajectory is emulated here.

V11 Corner Flag redirects 800BDC94 using resident shim 800592F0: calls existing event-aware selector 800588C4 with root, only adds offsets when X offset is nonzero (=ring 2, event 0D). Restores timer v0, loads region s3, resumes original 800BDCA0. Original threshold, +79 and +C2 writes remain native. Corner Dispatch redirects 800BA150 via 80047EBC: preserves input return v0 and reads +79; for ring 2 canvas only, suppresses stale corner bit in register if either local absolute component is below applicable native threshold. Does not force a corner bit or change flag memory. Outside that condition the old flag is unchanged. This independently protects the input gate if another routine left a stale flag. Actual actor world position, height, input bits, animation data, camera, ring 1 and ring 3 code paths are retained.

Existing selector uses nearest-centre geometry; touching-corner ambiguities remain. This fix does not claim to correct all turnbuckle dives, landing trajectories or paired animation motion. V10 modules remain unchanged; further gameplay evidence required before altering them. No new ring scale support.

## Offline verification
Private original binaries reacquired and SHA-256 matched:
- SLUS_009.63: 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR: 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR: d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426

42,707 isolated instruction assertions passed: native flag producer across signed thresholds and two actor slots, exact original ring 1/3 and non-WW3 behavior, full native state selection up to 800BA5E8, four rope midpoints and four real corners, stale flag, action present/absent, identical actor data except native expected flag/timer/side changes, zero V10 overlaps, exact V10 prefix and restoration. 32 sampled V10 false-climb dispatches (state 43) changed to state 45, all tested true corners remain state 43. V10 previous 10,005 assertion suite rerun. Resident caves screened for outside direct references in three retail binaries; absence of static references cannot establish runtime safety. See [retail/V11 halfword audit](Address_Audit.csv). No full emulator, console, CPU AI, animation sequence or live gameplay validation.

Reproduction: private original binaries, [V9 Complete and Stock](../world-war-iii-gameplay-v9/) and [V10 Complete and Stock](../world-war-iii-gameplay-v10/) in working directory, unchanged. Run python v11.py, python test11.py. V10 generator/CPU/disassembler/static scanner retained; run python scan.py, python v10.py, python test10.py for prior suite. No retail binaries distributed.

## Gameplay test
1. Enter ring 2 and exit from the middle of each of four sides, holding the outward direction with the exit action as usual. Expected: normal rope exit, not a climb.
2. Climb all four real turnbuckles in ring 2; then test dives, dismount and recovery.
3. Test ring 1 and ring 3 exits, re-entry and camera. Report whether V10 diving behavior improves or remains problematic.
4. If needed test each independent module with V10 Complete, rather than combining Complete presets.
