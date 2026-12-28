# 2026-12-28 — Prototype / retail L2 targeting comparison (partial verification)

**Status:** Loading-screen differences confirmed directly. Native L2 targeting equivalence is **unresolved**. No original game binary was modified, patched or redistributed.

## 1. Direct comparison of the supplied loading screens

All twelve user-supplied WebP images (512 × 240) were opened and visually compared by combat situation rather than numeric filename. The six prototype screens are prefixed `P-`.

| Situation | Prototype | USA retail | L2 wording (prototype → retail) |
| --- | --- | --- | --- |
| Standing, standing defender | P-load2.webp | load2.webp | CHANGE ATTACKER → CHANGE OPPONENT |
| Grapple | P-load5.webp | load1.webp | CHANGE ATTACKER → CHANGE OPPONENT |
| Standing, defender on back | P-load3.webp | load3.webp | CHANGE ATTACKER → CHANGE OPPONENT |
| Standing, defender face down | P-load4.webp | load4.webp | CHANGE ATTACKER → CHANGE OPPONENT |
| Standing, defender in turnbuckle | P-load6.webp | load5.webp | CHANGE ATTACKER → CHANGE OPPONENT |
| Standing with weapons | P-load1.webp | load6.webp | CHANGE ATTACKER → CHANGE OPPONENT |

The visible face-button/directional move combinations, L1 (block or pin as appropriate), R1 run, R2 taunt, START pause and grapple-specific R1 + directional input (Irish whip) retain their displayed assignments. The prototype weapon screen's L2 label and the retail weapon screen's label differ exactly as on the other five screens. The six images show no other visible **button assignment** difference. These screenshots are not a substitute for runtime input/behavior evidence.

The image filename mapping also shows a three-screen permutation: prototype weapon 1 → retail 6, grapple 5 → retail 1, turnbuckle 6 → retail 5. Standing, face-up and face-down keep the same numbers. This refers to the supplied exports, not a verified change to the original BIG archive order or the runtime selection table.

## 2. Executable identities and evidence availability

The following identities are recorded in earlier direct binary research; the original binaries were not available for rehashing in this investigation.

| Revision / module | Size (bytes, previously recorded) | SHA-256 (previously recorded) |
| --- | ---: | --- |
| July prototype PSX.EXE | 976896 | `e9e68ac2f9e9f71c43526ea2744555849bb5f2ae1a622e36305f1080a1cefd8a` |
| USA retail SLUS_009.63 | 974848 | `967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a` |
| July prototype GAME.OVR | Not established here | Not established here |
| USA retail GAME.OVR | 314244 | `9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7` |

Sources: [prototype native executable comparison](2026-12-23-prototype-pmc-native-verification.md), [USA recomp preparation and hash checks](../tools/prepare_recomp.py), [verified retail disc inventory](../resources/disc-index/root_verified.csv), [USA static research](../docs/PSXRECOMP_USA.md).

The repository tree was inspected and relevant prior research was read. Neither revision's raw main executable nor GAME overlay was present in the available workspace. Google Drive searches for Mayhem, WCW, GAME.OVR, PSX.EXE, SLUS_009.63, prototype, retail and PSXRecomp returned no matching binary/source-code archive; the Mayhem crowd-texture folder was unrelated. Library filename searches also did not locate the four binaries or the previously supplied private USA PSXRecomp research archive. Thus no new cross-build disassembly or binary comparison was performed. This is an access limitation, not evidence that the code does or does not differ.

## 3. Previously verified retail input chain to use as a starting point

From the [retail camera/controller trace](camera-debug-retail-trace.md), which previously checked original retail instruction words:

| Module | Retail virtual address | Prior observation |
| --- | --- | --- |
| Main | 0x80048B60 / call to 0x8006CC3C | Controller status read |
| Main | 0x8008E338 | Default hardware button masks; first entries SELECT and START |
| Main | 0x8009E788 | Per-pad copied mapping table |
| Main | 0x80048C0C | Per-button held-counter update/reset |
| Main | 0x8009E580 + padSlot*0x40 + buttonIndex*4 | Held counter array |
| Main | 0x8003B834 | Button counter query |
| Main | 0x80014D84 | Player-to-pad mapping and constructed gameplay mask |
| Main | 0x8009CC7C + player*2 | Player-to-pad slot |
| Main | 0x8009ACA0 + player*0x44 | Mapped controller structure |
| Main | 0x8009ACE0 + player*0x44 | Mapped gameplay button mask (controller structure +0x40) |
| GAME | 0x800B6158–0x800B6160 | Attaches mapped controller struct to player |
| GAME | 0x800B69DC | Reads controller +0x40 mask |

Both main executables load at 0x80010000, with a 0x800-byte PS-X EXE header; a RAM address in the loaded text maps to file offset RAM - 0x80010000 + 0x800. The retail GAME overlay loads at 0x800B08E0. Verify the prototype overlay base independently from its main loader rather than assuming the same base.

Do **not** assign a gameplay mask bit to L2 just from standard controller bit positions: the game remaps physical buttons. The conventional PS1 raw L2 bit is 0x0100 (active-low on the wire); verify the actual raw mask table, status normalization, mapping index, translated bit, and all consumers in each revision. Previous SELECT-specific analysis did not establish these for L2.

The prior GAME reference at 0x800BF54C concerns R2/SELECT and a local +0xB6 flag consumed at 0x800C37C4 by an animation selector. It is not evidence of L2 targeting and must not be conflated with the focus-selection routine.

## 4. Read-only investigation required to close the question

1. Obtain the four original extracted files in separate prototype/retail directories (or original user-owned disc images). Verify size, SHA-256, headers and overlay load bases before analysis. Preserve original bytes.
2. Identify L2 in both raw input tables, trace through button normalization, edge/held counters and configurable player mapping to the internal gameplay action. Compare actual MIPS with delay slots; relocate addresses based on instruction/control-flow matching, not numeric address equality.
3. Find all relevant GAME mask consumers and native callees. Trace reads and writes to current opponent/focus fields, eligibility filters (self, teammate, inactive/eliminated, etc., if present), candidate ordering, press-vs-hold behavior, and state-dependent gates. Identify how downstream strike/grapple targeting consumes those fields. Separate native behavior from camera changes and appearance/animation selection.
4. Compare corresponding branches, constants, structures and reachable callees in both revisions. An equal entry point or equal button assignment alone is insufficient; differences limited to address relocation are not behavioral changes.
5. Confirm in a clean emulator with breakpoints/watchpoints, not patches: use the same wrestler roster and match settings in both builds; test one-versus-one, three/four-person matches, tag and handicap where available; tap and hold L2; record selected target identity and whether eligible candidates cycle identically. Repeat in standing, grapple, face-up, face-down, corner and weapon states as feasible. Disable cheats and debug patches during tests.

If equivalent code and observable target transitions are demonstrated, conclude the wording was a terminology correction for the tested paths. If eligibility, selection order, input semantics or intended target field differ, document the exact difference and scope. Until then, terminology correction is a plausible hypothesis, not a verified result.

## Conclusion

**Confirmed:** six L2 labels changed; no displayed button assignment changed; three supplied control-screen exports map to different numeric names. The prior retail input path gives concrete anchors for further disassembly. **Not confirmed:** whether the actual L2 targeting functionality was identical between prototype and retail. No binaries were modified, and no runtime test was performed in this investigation.
