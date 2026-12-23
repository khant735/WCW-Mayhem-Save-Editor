# July prototype executable PMC verification — 23 December 2026

Supersedes the experimental profile in [the initial prototype preview](2026-12-23-prototype-pmc-preview.md). All original inputs were read only.

| Input | SHA-256 |
| --- | --- |
| Prototype PSX.EXE (976,896 bytes) | e9e68ac2f9e9f71c43526ea2744555849bb5f2ae1a622e36305f1080a1cefd8a |
| Retail SLUS_009.63 | 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a |
| Prototype DATA.BIG | 96178b512f7b06249a76aa79552d5c69ded7b297cff5c3545afeddb533a86c6a |
| Retail DATA.BIG | 9bc84905477c232adce31721d3e8e173b54048aae73b32861976d847bc693816 |

## Native code and lookups

Both PS-X EXEs load at 0x80010000; file offset = RAM address - load + 0x800. The July unpacker and bit extraction helper are 120 MIPS words (480 bytes), 117 identical to retail, with the only three differences relocated JAL instructions to the same corresponding helper. Native quantization branch/delay slots are identical: FE -> 10, FF -> 11, anything else -> 12. The unsigned LSB-first extraction and multiplier 46603 are unchanged. Signed base angles are scaled by 336 (364 for joint 1), with the low 16 bits of signed result plus unpacked delta retained.

| Function/table | July RAM | Retail RAM |
| --- | --- | --- |
| PCH metadata traversal | 0x80016304 | 0x80014D44 |
| PCH payload relocation | 0x80022400 | 0x80021140 |
| Descriptor base loader mode check | 0x80048BF4 | 0x8004584C |
| Rotation scale word | 0x8008F764 | 0x8008B344 |
| Bank loader | 0x800570A0 | 0x800540A0 |
| Wrestler bank selector function | 0x80057554 | 0x80054554 |
| 56-pointer wrestler code table | 0x80093114 | 0x8008ED14 |
| Normal channel map | 0x800937A0 | 0x8008F3A0 |
| Mirrored channel map | 0x800937B4 | 0x8008F3B4 |
| Descriptor unpacker entry | 0x80058B60 | 0x80055BC0 |
| Bit extraction helper | 0x80058C8C | 0x80055CEC |

Normal map = 0 through 19. Both mirror permutations = 0,1,12,13,14,15,16,17,8,18,10,11,2,3,4,5,6,7,9,19. July references normal at 0x80057FE4, 0x80058250 and 0x800584EC and mirror at 0x800582B8 / 0x800584D8. The previous pattern matcher expected an addiu to v0 and stack store, but July uses fp and eliminates the store. Verified profile uses guarded July instruction anchors at these relocated addresses, validates map permutations, scale, and gameplay bound. It fails closed to the explicitly labelled compatibility preview on an unrecognized executable.

**Correction:** the July interpolation paths at 0x80058580–0x8005859C and 0x8005874C–0x8005876C test only joint 1 for scale 364. Retail additionally tests four move IDs (376,377,503,504). The previous shifted-ID special-scale hypothesis is incorrect for July. Remove the July special-ID override, preserving the retail rule. The mirrored permutation is now inspected and stored but not applied as a new mirroring feature; sign rules, interpolation, native GTE rounding, transitions and in-game placement are not established as bit-exact.

## Native IDs, roster and six extra slots

July loader SLTIU comparisons at 0x800571A0 and 0x800573B4 use 0x234 (564); its initialization at 0x80057038 also uses 0x234. Retail counterparts use 570. Both PCHs have 56 roster rows at stride 508 and 28-byte ID rows. All 56 native pointer-resolved wrestler bank codes agree in order with each other and PCH. The two 56-byte model-selector arrays (file offsets 0x838D8 and 0x7F4D8) are byte-identical. BA, LM and SR are absent from both native selector arrays. Do not infer wrestler ownership from their names.

The six extra retail slots appear only in base_pw.pmc. Their PCH action classes are all 0, response-role flags 0 and all five response fields -1. They are new hit-related labels rather than six newly equipped finishers:

| Retail ID | Native label | Duration ticks | Keys |
| ---: | --- | ---: | ---: |
| 68 | FRSTHIT | 24 | 12 |
| 69 | FRSTHIT | 23 | 11 |
| 70 | FRSTHIT | 59 | 16 |
| 71 | FRHDHIT | 41 | 14 |
| 72 | BKHITV | 31 | 13 |
| 73 | BKHDHIT | 44 | 12 |

Native indices preserved through 67; prototype IDs from 68 correspond to retail IDs +6 (actual payload and PCH comparison in prior report). No gameplay behavior is inferred solely from these names.

## Eight previously rejected records

| Bank | One-based directory row | Raw ID | Label / mode | Resolution |
| --- | ---: | ---: | --- | --- |
| animfe.pmc | 1 | 0 | mode 01 | Numbered compact; shift 12 |
| animfe.pmc | 2 | 0 | mode 01 | Numbered compact; shift 12 |
| animfe.pmc | 3 | 0 | mode 01 | Numbered compact; shift 12 |
| animfe.pmc | 4 | 0 | mode 01 | Numbered compact; shift 12 |
| BA_pw.pmc | 103 | 572 | PWRBMBR / FE | Legacy namespace |
| BA_pw.pmc | 104 | 571 | PWRBMBR / FE | Legacy namespace |
| LM_pw.pmc | 69 | 571 | SHAMRK / 00 | Legacy namespace |
| SR_pw.pmc | 41 | 573 | STMPCLP / 00 | Legacy namespace |

All eight rows are byte-identical between prototype and retail. Their footer extents, timelines and descriptor bounds are valid. Legacy parsing permits IDs below 574 **only** in BA/LM/SR; active gameplay banks retain the native 564/570 bounds. Those three banks and the alternate banks are excluded from the mounted gameplay metadata/partner join in both revisions. The raw IDs and row ordinals remain visible. Four animfe rows have layout 1, numbered footer with ID 0, mode 01 and unique row offsets. Direct execution of the native unpacker gives shift 12 for mode 01. No animfe or anim01 name appears in either executable; original loader/usage of these banks is not verified. Accordingly compact playback is an explicitly labelled preview, not a claim of exact FE animation behavior. ID-less anim01 mode 2 retains its previously researched empirical shift 14.

## Tests

- Both actual archives: 67 banks, 5,550/5,550 July records and 5,556/5,556 retail records decode; zero structural rejections. Active gameplay bounds remain revision-specific.
- Direct bounded MIPS instruction execution (including delay slots) on ten real numbered clips: all eight recovered records plus one base/one BB sample; 13,800 angle components per executable, zero disagreements with the reference arithmetic. The test initializes signed scaled base independently, then executes the real decoder, not the entire PS1 animation engine.
- Real prototype DATA/MOTEX/PSX.EXE geometry check: 56 skeletal models, 4,945 own-bank clips, 29,670 sampled poses (in-place and root-motion endpoints/midpoints), zero failures. Geometry validity does not establish exact visual fidelity.
- Synthetic C++ tests exercise July instruction anchors, invalid mirrored permutation and mutated scale/limit branches, compact mode-1 and explicit legacy limits, metadata isolation and unchanged retail move-ID special scaling.

Reproduce locally (do not place original files in Git):

```sh
python tools/verify_prototype_pmc.py PSX.EXE SLUS_009.63 prototype/DATA.BIG retail/DATA.BIG
MayhemPmcAudit --prototype-exe PSX.EXE prototype/DATA.BIG
MayhemPmcAudit --exe SLUS_009.63 retail/DATA.BIG
MayhemPmcPoseAudit prototype/DATA.BIG prototype/MOTEX.BIG PSX.EXE
```

Windows Actions build/tests and the user's visual in-app comparison are separate checks.
