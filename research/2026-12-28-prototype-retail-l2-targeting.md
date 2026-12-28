# 2026-12-28 — Prototype / retail L2 targeting comparison (partial verification)

**Current status (all four binaries supplied):** The overlays differ. L2 input mapping and the central opponent-cycling algorithm are equivalent, but the called eligibility helper changed. A synthetic execution of the original instructions demonstrates a conditional targeting difference. Real match-state reachability and the visible meaning of state 0x49 still require emulator validation. See section 6 for the final binary comparison. No original game binary was modified, patched or redistributed.

**Subsequent full PMC archive audit:** state 0x49 requests native RPRN (prototype motion 81, retail 87); its exact visible meaning is unverified. The conditional L2 eligibility difference below is unchanged. See [full PMC bank audit](2026-12-28-gameplay-state-pmc-audit.md).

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

## 2. Executable identities and evidence availability (initial investigation)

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

## 5. Uploaded executable follow-up — 2026-12-28 (before prototype overlay was supplied)

The owner supplied three files. All sizes and SHA-256 digests exactly match the previously recorded identities in section 2: prototype PSX.EXE, retail SLUS_009.63 and retail GAME.OVR. The main images have PS-X EXE load address 0x80010000. SHA-256 rechecked after analysis, with no changes. Only one overlay was supplied.

### 5.1 Actual prototype/retail main L2 input path

Direct little-endian MIPS inspection, including branch delay slots:

| Item | Prototype RAM | Retail RAM |
| --- | --- | --- |
| Default mask table (64 bytes, 16 32-bit entries) | 0x80092738 | 0x8008E338 |
| Mask-table copy routine | 0x8003F3D4 | 0x8003BAB4 |
| Per-pad mask array | 0x800A2168 | 0x8009E788 |
| Polling function | 0x8004BCC0 | 0x80048B60 |
| Status read call | 0x8004BD40 | 0x80048BE0 |
| Poll mask test | 0x8004BD6C | 0x80048C0C |
| Held-counter array | 0x800A1F60 | 0x8009E580 |
| Button counter query | 0x8003F154 | 0x8003B834 |
| Player mapped controller structure base | 0x8009E6B0 | 0x8009ACA0 |
| Slot mapping halfword array | 0x800A068C | 0x8009CC7C |
| L2 action query call | 0x80016414 | 0x80014E64 |
| L2 action bit OR | 0x8001642C | 0x80014E7C |

Both 64-byte default tables are byte-identical. At zero-based index 6 the value is 0x0100 (physical L2); both poll loops test the mask and increment the corresponding held counter, resetting it on release. The 29-word counter-query function is identical except for two immediate operands locating the relocated counter array. Both player mapping routines pass index 6 to the respective counter query and, when nonzero, OR 0x0400 into the mapped controller's +0x40 mask. The addressed controller stride is 0x44 bytes in both. The fourteen ordinary digital action mask assignments (including the L2 mapping) match in sequence; this does not establish equality of all controller options or other input paths.

**Direct conclusion:** physical L2 → input index 6 → mapped gameplay mask 0x0400 is the same in both versions. The main-executable input mapping is not the source of a different L2 assignment.

### 5.2 Retail GAME.OVR: confirmed target-cycling path

The verified retail overlay attaches the mapped controller pointer at wrestler +0x194 (0x800B6154–0x800B6160). At 0x800BE47C–0x800BE490 it follows this pointer, reads controller +0x40 and tests 0x0400. A controller byte at +0x0E is tested and set to 1 at 0x800BE498–0x800BE4A8; on release the branch clears that byte at 0x800BE58C. Thus this path has a held-button latch.

The subsequent code (0x800BE4DC–0x800BE578) increments the index from the current object at wrestler +0x17C, wraps at the halfword count at 0x800D8192, and consults the pointer table at 0x800F9990. It excludes the calling wrestler's index and checks candidate +0xA8, caller +0xA9, and caller +0x180 pointer equality. It writes the selected pointer back to wrestler +0x17C (0x800BE578), and copies the pointer to +0x184 at 0x800BE588. A match-state branch and previous eligibility gates also affect the path. This is direct static evidence of a target-cycle operation in retail, not a complete semantic identification of each eligibility field or every match state. No emulator test was performed.

Two other immediate 0x0400 tests in GAME at 0x800B75B4 and 0x800B84D4 read wrestler +0xBE rather than the mapped controller. They must not be treated as direct L2 input consumers without a separate producer trace.

### 5.3 Is GAME.OVR identical?

The available overlay's SHA-256 is the retail identity, not independent evidence of prototype identity. More importantly, the main executable comparison provides evidence against straightforward byte-identical reuse:

- Corresponding overlay-loader wrappers at prototype 0x80016A38 and retail 0x80015484 pass destination addresses 0x800B4260 and 0x800B08E0 respectively (difference 0x3980). The respective call destinations are 0x80076A20 and 0x80073C00.
- Retail GAME.OVR contains 15 aligned JAL words targeting the retail button counter routine at 0x8003B834, including the native pause call at 0x800D6CA8 (raw overlay offset 0x263C8). On the prototype, the same virtual address contains unrelated code; its corresponding button counter routine instead begins at 0x8003F154. The retail call word 0x0C00EE0D would therefore reach the wrong code if used unchanged.
- Retail GAME.OVR also embeds controller structure base 0x8009ACA0 at 0x800B6154–0x800B6158, whereas the prototype input mapping uses 0x8009E6B0.

These are independent code/address incompatibilities, not a byte-comparison result. An identical raw overlay could only be compatible through some additional relocation/translation mechanism or different loading arrangement not established here. The working conclusion is that the original prototype overlay is likely a separately linked binary, even if the actual target-selection algorithm is functionally the same.

**Remaining input:** only the prototype GAME.OVR, extracted from the original July prototype disc. Compare its hash directly, then trace its 0x0400 mapped-mask consumer, latch, candidate filters, target fields, and corresponding native calls against section 5.2. A wording correction is now supported by identical input mapping but full targeting equivalence is not yet proven.

## 6. Both GAME.OVR files compared — 2026-12-28

The owner supplied the fourth original input. SHA-256 and sizes were checked directly, then checked again after analysis:

| Overlay | Bytes | SHA-256 | Load base |
| --- | ---: | --- | --- |
| July prototype GAME.OVR | 301532 | `997d30dbe5aa2184a1d9f625ced31339073111d5a1c29917206827f8f0c534c4` | 0x800B4260 |
| Retail GAME.OVR | 314244 | `9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7` | 0x800B08E0 |

**Not byte-identical.** Retail adds 12,712 bytes (4.22%). These are original overlay file lengths, not the amount of new code. The prototype overlay contains 51 aligned direct JAL words to the prototype button counter routine at 0x8003F154, validating the revision-specific main addresses; the retail overlay has 15 to its corresponding query. Counts alone do not establish number of gameplay features.

### 6.1 Matching L2 handler and its caller

| Operation | Prototype virtual address | Retail virtual address |
| --- | --- | --- |
| Controller pointer attachment | 0x800B95C0–0x800B95CC | 0x800B6154–0x800B6160 |
| Target handler entry including initial count load | 0x800C12C8 | 0x800BE410 |
| Call site | 0x800C2794 | 0x800BFA24 |
| Eligibility helper call | 0x800C1314 → 0x800BD824 | 0x800BE45C → 0x800BA614 |
| L2 mask test | 0x800C1344 | 0x800BE48C |
| Button latch set | 0x800C1360 | 0x800BE4A8 |
| Candidate pointer table | 0x800FCF68 | 0x800F9990 |
| Candidate count (signed halfword) | 0x800DBA1E | 0x800D8192 |
| Candidate loop start | 0x800C13B0 | 0x800BE4F8 |
| Target assignment (+0x17C) | 0x800C1430 | 0x800BE578 |
| Copy target to +0x184 | 0x800C1440 | 0x800BE588 |
| Release latch clear | 0x800C1444 | 0x800BE58C |
| Final return delay-slot word | 0x800C1458 | 0x800BE5A0 |

The entire entry-to-return routine contains 101 MIPS words (404 bytes) in each build; **93/101 words are bit-identical**. All eight differences are accounted for by changed addresses (including the eligibility-helper direct call and return jump) and the moved controller-pointer field from wrestler +0x190 to +0x194. Both attachment routines independently confirm the latter structure change. All relative branches, L2 mask, latch, count threshold, candidate order, wraparound, self-exclusion and target-pointer update instructions match. The 0x0400 input tests that read wrestler +0xBE rather than controller input also have counterparts in prototype (0x800BA964 and 0x800BB7F8); they are not direct L2 input tests.

### 6.2 Eligibility helper is NOT equivalent

The L2 handler invokes its helper before reading the L2 bit and returns zero if it rejects. Its body extends to the next function prologue at 0x800BDC08 (prototype) and 0x800BAA8C (retail), spans of 996 and 1,144 bytes respectively (including any padding). Analysis finds real branch and test changes rather than just relocated addresses.

Examples:
- Retail 0x800BA658–0x800BA690 adds a target +0x104 descriptor byte +9 classification test for values 5 or 6, conditionally invokes 0x800BE920 and rejects for a signed result >= 0x201. That secondary subroutine uses position differences and a transformed vector; its exact geometric units/meaning are not claimed here.
- Retail 0x800BA694–0x800BA69C adds an early rejection when caller's signed halfword +0xD0 equals 0x39.
- **State 0x49:** prototype 0x800BD8DC–0x800BD8F8 returns 1 when the caller's signed halfword +0xC8 is >= 0x17 (23), and 0 below it. Retail 0x800BA720–0x800BA724 branches directly to the zero-return path 0x800BA650–0x800BA654 for this same state. Earlier gates still apply in both.
- Retail also introduces other checks, including a conditional test of state 0x44 at 0x800BA850–0x800BA85C and descriptor/timing checks around 0x800BA928–0x800BA958. The full semantic mapping of the fields and all match-mode eligibility paths is not established.

The state 0x49 difference is sufficient to disprove full code-level behavioral equivalence of the target change path. It does not identify the exact visible animation or prove that this state/counter combination is reachable during an ordinary match.

### 6.3 Synthetic original-instruction execution

A bounded, read-only MIPS subset interpreter at [tools/verify_l2_targeting.py](../tools/verify_l2_targeting.py) executes the actual supplied overlay instructions (including branch and load delays) on a synthetic three-wrestler fixture with L2 active and state 0x49. Both original overlay hashes are mandatory. Synthetic data are in private sparse memory, not patched into either input. Initial target index is 1; next eligible target index is 2. The fixture uses caller +0x82=1, +0xBE=0, +0x18C=0, target descriptor type 0, match-state 0 and clear latch. Tests invoke the actual handler and its native helper, not a hand-coded high-level substitute.

| Caller +0xC8 | Prototype return / target / latch | Retail return / target / latch |
| ---: | --- | --- |
| 22 | 0 / 1 / 0 | 0 / 1 / 0 |
| 23 | 1 / 2 / 1 | 0 / 1 / 0 |
| 24 | 1 / 2 / 1 | 0 / 1 / 0 |
| 120 | 1 / 2 / 1 | 0 / 1 / 0 |

All four cases passed. At 23 or greater the prototype changes target in this fixture, while retail does not. The script does not implement general PS1 hardware or establish the availability of this fixture during gameplay. Run against the owner's untouched extracted overlays:

```sh
python tools/verify_l2_targeting.py /path/to/prototype/GAME.OVR /path/to/retail/GAME.OVR
```

### Final conclusion

The L2 label change is real, and the meaning of L2 as an opponent-target cycle was already implemented in the prototype. The physical mapping and central selection algorithm are unchanged apart from data/code address relocation and a moved controller field, so the label correction does not represent a new control or a fundamentally different selection algorithm. **However, genuine functional revisions occurred in the eligibility checks**, with a reproducible conditional difference on original MIPS instructions. It is therefore inaccurate to say that the two implementations are completely equivalent or that only the text changed. The reason for the wording edit itself is not established. A clean emulator test is still needed to identify the visible state 0x49 and validate the difference under real match conditions. No game binary was edited.
