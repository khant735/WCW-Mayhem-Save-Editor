# Ring Size Modifier V4 — ringside re-entry (2027-01-01)

USA retail SLUS-00963. User runtime report after V3: "That works and I now exit the ring too, however I can't climb/re-enter the ring or run back into the ring." This confirms the reported V3 improvement and ring exit, not every optional V3 group or all sizes. The precise enabled cheat groups were not reported.

**2027-01-01 follow-up:** The project owner reported "That works." after V4, confirming successful re-entry in their configuration. The selected percentage and individual optional groups were not reported; this is user runtime evidence, not a live test of all scales or all four sides. See [V5 ringside research](../ring-boundary-v5/README.md).

## Install and test

Keep the already-working same-percentage V1 Visual and Gameplay, V2 Body Bounds, and V3 configuration. **First add V4 group 01** (six guarded writes), if V2's optional group 03 was not already active. It is the re-entry-only subset of the previously static-only V2 entry/exit candidate, now executed against the actual instructions. It does not touch the four exit-only comparisons, nor any V1, V2 body/apron, or V3 addresses. If V2 group 03 is already enabled, it already contains all six writes; do not enable duplicate entries. In that case V4 group 01 alone cannot resolve a further issue.

| Size | V4 entry-only | V2 apron (enable separately if not already active) |
|---|---|---|
| 125% | [Code](GS_125_01_Reentry_Eligibility.txt) | [Code](../ring-boundary-v2/GS_125_02_Apron.txt) |
| 150% | [Code](GS_150_01_Reentry_Eligibility.txt) | [Code](../ring-boundary-v2/GS_150_02_Apron.txt) |
| 200% | [Code](GS_200_01_Reentry_Eligibility.txt) | [Code](../ring-boundary-v2/GS_200_02_Apron.txt) |
| 100% restoration | [Restore](GS_100_01_Reentry_Eligibility.txt) | [Restore](../ring-boundary-v2/GS_100_02_Apron.txt) |

V2 Apron is a distinct prerequisite for consistent region-3 movement. If already active keep it unchanged. Do not enable arbitrary extra optional groups initially. Disable the modified entry (including the V2 bundled group if used) before applying stock restoration. Cold boot/reload match. For complete 100% game restoration, also disable and restore previous Visual/Gameplay, V2 and V3 groups. No PPF.

## Findings

The private originals were verified anew:
- SLUS_009.63 SHA256 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR SHA256 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR SHA256 d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426

GAME.OVR RAM base 800B08E0. Each write uses D00B08E0 0006 guard, tested against the supplied GAME and FLUFF; not a general overlay integrity check. R = logical ring half-size, A = apron half-size.

| Size | R | A | Floor entry limit A+240 | Apron entry limit A+24 | Transverse entry strip | Apron root band A-95..A-72 |
|---|---:|---:|---:|---:|---|---|
| 100% | 760 | 952 | 1192 | 976 | -759..759 | 857..880 |
| 125% | 950 | 1190 | 1430 | 1214 | -949..949 | 1095..1118 |
| 150% | 1140 | 1428 | 1668 | 1452 | -1139..1139 | 1333..1356 |
| 200% | 1520 | 1904 | 2144 | 1928 | -1519..1519 | 1809..1832 |

### Manual and running entry share directional eligibility

800BF330 input processing -> 800BF4E8 calls 800BA52C (corner test first, then entry/exit gate). BA52C calls 800BA1D8 at BA550. BA1D8 calls 800B6B40 to obtain direction/control bits. Actor +68 is region, root X/Z +6/+8, control pointer +194 -> +40. The normal action bit is 0x10; region 2 additionally accepts 0x200 (mask 0x210 at BA2C0). Region 1 and region 3 only accept 0x10 at that shared check. Do not change these masks: that could change exits or unrelated actions. BA1D8 applies existing match/cage/opponent restrictions and BA52C calls B7A18 to reject diagonally ambiguous corners (48-unit difference). No change to those restrictions.

- Region 1 exit has four comparisons at BA2E0, BA304, BA320, BA33C; not included in V4.
- Region 2 (floor) uses A+240 at BA374; region 3 (apron) uses A+24 at BA364.
- The perpendicular axis must be in [-R+1,R-1], implemented by add R-1 and unsigned compare <2R-1 at BA384/38C and BA3F0/3F8. Side selection +74: +X = 1, +Z = 2, -X = 3, -Z = 4; inbound direction bits respectively 1,4,2,8.
- With stock gate, 125% floor limit 1192 only extends 2 units past enlarged A=1190, instead of the original 240. At 150% and 200% the stock floor limit is even inside the resized apron. All four scaled outer-edge positions rejected by stock eligibility in isolated tests; all passed after proportional edge correction with fixed entry clearances and original input bits.
- BA52C dispatches region 2 to state 46 at BA580/584, region 3 to state 44 at BA5DC/5E0, region 1 to state 45. B8A14 writes state +60, prior state +64 and initializes animation tracking. No changes to dispatch or state constants.

### Running contact, floor collision and the apron prerequisite

800CB0EC invokes B7F90 movement. B8400 calls D04B0 for action 64; if nonzero, B8414..8428 rolls the root back to the saved position and sets +89. D04B0's region 2 path uses the existing rectangular region table (800D78B0) and the already V1-scaled near-apron clearance at D0808..D08CC (A+96, A bounds, fixed margins). Actual near-apron checks were executed for inward/outward movement, not the entire ringside physics. When movement is obstructed, B8538 calls B6C34 to synthesize direction bits, B8574 sets 0x200 for ordinary region-2 running contact; B8588 sets 0x10 on other branches, then B85A0/A4 save the action flags. This is why correcting the same entry gate affects manual and running entry. Existing V1 geometry/region checks remain untouched. C630C->CDA94 handles outside body collision against apron and region table.

Region 3 movement uses B846C->B7B9C. Stock clamps the dominant root to 857..880 at a side, inside the enlarged ring at every new size. V2 group 02 already corrects this independently (A-95..A-72 with side/corner margins); it was deliberately optional when first published. V4 retests that actual clamp, including a stock-vs-scaled comparison. Do not restore it while using enlarged geometry. V1 projected classifier CC3CC..CC418 maps inside ±R to 1, apron strip to 3, outside ±A to 2. Tested on both axes, signs and exact edges. Projected region +16C is distinct from active region +68.

### Entry animation selection, anchors and destination

State dispatch table 800B0B38 -> 800C6544.
- State 46 floor entry: 800C8480..8534 chooses animation ID 7 (ordinary player action) or 36 (control bit 0x200). CPU/cage variations retained. 800C8554..857C sets transient region 0 and increments root Y by 8 up to 64 for animation 36. 800C8588..85AC sets transient region 0, calls B7D28 with +1 (inward root displacement on both signed axes), increments Y by 1 for animation 7. B71B8 is called with 128; movement speed and animation parameters remain stock.
- State 46 completion 800C85FC..8620: animation 7 selects region 3; other path (36 tested) selects region 1. CF3F8 writes region +68 and height reference +12 (0 here). No absolute new X/Z destination is written by the completion helper; root motion remains animation-driven. CF444 assigns region-specific height (400 for apron/interior as appropriate). Actual completion callsites, mode selection and +1 root update tested.
- State 44 apron-to-ring: 800C8638 calls C3B90 (animation IDs 80/81/61 with wrestler-specific selection), uses sign/dominant-axis logic for +8F, B7D28 with -1 for animation 80; 800C86FC sets transient region 5, then C8738->CF3F8 completes at region 1 and height reference 400. State 45 is the exit counterpart; C8854 sets region 5 and C88D4..88F4 completes at apron region 3. No change to these paths.
- Vertical fields, animation IDs, animation frame thresholds, angular step 128, speed field and wrestler dimensions were not modified. Fixed original root increments are kept. The actual full animation-driven horizontal landing path still needs a live trace, especially where the apron-to-rope distance increases. No new absolute animation-anchor or destination-position patch has been validated. Do not infer successful re-entry solely from state acceptance.

## Offline verification and limitations

[Exact original words and all scale values](Address_Audit.csv) · [Verification.txt](Verification.txt). 2844 isolated instruction-execution cases passed (2304 eligibility, 144 state dispatch, 96 V1 region classifier, 16 region-height setter, 128 V1 near-apron movement rollback, 64 state completion/root step, 12 manual/run animation selection, 80 V2 apron clamp). Tested both signs/axes, exact limits, incorrect inputs and all sizes, with V3's small instruction interpreter extended by a new test script. The corner predicate was stubbed in the dispatcher test, but actual B7A18 executed there; other match conditions are synthetic. These are not full-match tests. All six writes match the previously documented optional V2 values and restore GAME byte-for-byte; FLUFF is rejected under the guard. No new address was needed for the identified gate; V4 isolates and advances the verification of V2's optional six entries. If that group was already enabled during the user's failed test, this is not a newly effective patch. 

Live test on 125%: with existing known-working codes, enable V4 and confirm V2 Apron. Test manual climb from all four sides, then running slide from all four sides, then apron entry; confirm exit, climbing and rebounds remain working. If still blocked, record active cheat list and capture a raw 2 MiB PS1 RAM dump at obstruction, immediately after entry input and when stuck; watch actor +6/+8/+A, +12, +22/+24, +60/+64/+68/+6C/+74/+89/+C8/+D0 and control +194->+40. Read 800BA364/374, 800B7C28 and 800BA384 to confirm active codes. 200% is diagnostic only: A=1904 exceeds the stock region-2 outer square 1704; V4 cannot fix that, arena geometry, cage or camera. 150% also has limited space for the entry clearance. No full world table edits.

To reproduce privately: copy d.py, cpu.py and verify.py plus the original retail files into a directory, copy prior V2 and V3 Address_Audit.csv to v2.csv and v3.csv, supply the V1 ZIP via V1_AUDIT_ZIP or default Mayhem-USA-Ring-Scale-GameShark.zip, run python verify.py. No retail binaries distributed.
