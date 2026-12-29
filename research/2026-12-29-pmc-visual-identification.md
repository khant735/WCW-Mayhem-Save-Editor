# Build 173 — PMC visual identification census (WIP)

## Scope and reproducibility

Starting from Build 172 (190cc84804228e98a691bc88569d45ecc7397159), the private original USA retail and July prototype DATA.BIG, MOTEX.BIG, GAME.OVR, main executables and FLUFF.OVR were read from the existing SHA-256-verified archive copies. Shared FE_MAIN.BIG matches 84f9dfd67fa04ce2896e7444046271424f6f55c63a67e98b190c555da33bda04; roster titles are from that shared archive, not an independently recovered July copy. No source assets modified, and no extracted original meshes, animation streams or rendered game imagery are included in the repository.

The audit uses the existing executable-derived rotation channel profiles, P3O hierarchy and Build 172 authored-pair preview. Each valid PMC directory record is decoded and cross-referenced against revision-local wrestler.pch metadata, contextual row/column assignments, native controller routing and roster/CAW titles when available. The retail FLUFF title anchor does not match July; prototype CAW titles are left blank, not copied from retail. Context columns refer to the existing native PCH table, not necessarily a proven in-game trigger.

Deduplication is exact **decoded timing + rotation + root SHA-256, animation mode, eligible response decoded SHA-256 and response mode**. It is deliberately stricter than duration or label equivalence, and does not assert byte equality (see earlier fingerprint census for raw hashes). Response eligibility uses the Build 172 guard with native class, role, namespace and executable anchors. The group representative is first encountered in retail, otherwise July. Character-associated bank mesh is used where possible; shared/alternate/legacy banks use a Goldberg reference mesh, and the response is drawn with the same representative mesh in orange. All ticks are sampled for camera bounds; each group has a two-angle contact sheet at seven integer ticks over the native clip/pair span. Eligible response tracks share authored XYZ, no time stretching; shorter tracks hold their final pose. Standalone tracks use the default root trajectory. No ring ropes, turnbuckle, weapon props, collision, dynamic state transitions or native renderer simulation are implied by these silhouettes.

```sh
g++ -std=c++20 -O2 -I native-cpp native-cpp/pmc_visual_audit.cpp -o pmc_visual_audit
./pmc_visual_audit private-output \
  retail/DATA.BIG retail/MOTEX.BIG retail/SLUS_009.63 retail/GAME.OVR retail/FLUFF.OVR \
  july/DATA.BIG july/MOTEX.BIG july/PSX.EXE july/GAME.OVR july/FLUFF.OVR shared/FE_MAIN.BIG
```

Default renders all sheets and every integer 30 Hz frame of 18 priority groups (2,673 frames). Optional `--all-frames` renders every tick of every distinct group (large disk requirement); `--index-only` regenerates the crosswalk without images and checks the compiled visual names against the original inputs. Output PPM files are deliberately local. To play an individual full sequence at 30 FPS, e.g. `ffplay -framerate 30 private-output/motion-500/frame%04d.ppm`. Review means manually inspecting representative rendered frames, **not** having executed the game. Consecutive native tick strips were additionally inspected for seven groups (209, 500, 56, 67, 558, 572, 518). Other full sequences were rendered but not claimed as continuously inspected.

## Coverage

| Metric | USA retail | July prototype | Combined |
|---|---:|---:|---:|
| PMC bank entries | 67 | 67 | 134 |
| Decoded records | 5,556 | 5,550 | 11,106 |
| Eligible paired records | 1,246 | 1,250 | 2,496 |
| Distinct groups present | 816 | 816 | 844 |
| Records represented by manually inspected groups | 1,403 | 1,309 | 2,712 |
| Equipped finisher records represented by inspected groups | 56/56 | 56/56 | 112/112 |

All 844 contact sheets rendered successfully (120 paired groups, 724 solo); 28 groups unique to each revision, 788 shared by exact decoded/response criterion. **154 groups manually inspected**, 64 high, 75 medium and 15 low confidence; 690 groups remain rendered but not visually reviewed. A high-confidence pose name is not an assertion of real-game trigger, exact contact or full animation chain. Medium and low labels express candidate/uncertain identification. The complete census includes unreviewed records, not fictional names. Prioritised finishers, submissions, selected grapples, strikes, running moves, turnbuckle actions, weapons (actor motion only), reversals, taunts, pin and general movement.

- [Group census and review evidence](pmc-visual-173/groups.tsv): one row per exact group; names, confidence, evidence, inspection status and whether consecutive ticks were examined.
- [Retail record crosswalk (gzip TSV)](pmc-visual-173/records-retail.tsv.gz) and [prototype crosswalk (gzip TSV)](pmc-visual-173/records-prototype.tsv.gz): original bank/row/ID/label, decoded digest, mode, duration, group, eligible response ID/row/hash, category, PCH class/role, context cells, numeric control bitmask, and independent title strings. Decompress with gzip -d or 7-Zip; join on group. Original IDs differ by revision; don't translate IDs by a universal offset.
- `native-cpp/pmc_visual_names.inc` is the reviewed subset of groups; viewer checks exact mode and decoded/paired fingerprints before showing the descriptive name; unmatched/unreviewed rows retain native labels. No label-only propagation, no changes to playback, native assignment or existing filters. Find move / label / title is an AND-token case-insensitive search within selected bank, combined with existing filters. F8 distinguishes the reviewed representative evidence and confidence from native metadata; title search may intentionally find a differently named equipped clip.

## Priority identifications and player observations

Retail IDs below; July IDs remain in the crosswalk. Names are descriptive pose identities rather than a mapping from real-world wrestler to every context.

| Case | Native evidence | Visual result |
|---|---|---|
| Hogan | HH row 84 PWRSLAM 237/238; roster RUNNING LEG DROP versus CAW RUNNING PWRSLAM | Running powerslam, group 465. HH row 57 LEGDROP 334 (context 5:2, group 209) is the stationary leg drop; row 68 RNGLGDR 367 (6:2, group 475) is a separate jumping leg drop. User observed direction + Triangle triggers leg drop; exact input-to-context dispatch is not established by this visual audit. |
| Goldberg | GO PWRSLAM 222/221 | Jackhammer, group 597: vertical hold into falling slam, not Hogan's running powerslam. Goldberg's grounded toe hold is a distinct native assignment from prior research. |
| Scott Hall | SH PWRBOMB 225/226 | Elevated crucifix-style powerbomb / Outsider's Edge (609); exact hand grip remains uncertain. |
| Kevin Nash | KN PWRBOMB 232/231 | Jackknife-style powerbomb (435), distinct sequence from Hall. |
| Sting / Wolfpac Sting | ST/WS MLTDWN 223/224 equipped; DDTINV 450/449 rear; LEGLOKS 368/369 and LEGLOKI 335/336 | User confirmed Scorpion Death Drop (572), Scorpion Death Lock (500) and Meltdown pumphandle-style slam (482); inverted leg hold (547) involves arched pose, exact name uncertain. |
| Bret Hart | BH LEGLOKS 368/369 contextual; RDAWKNG 242 equipped | Sharpshooter (500), user confirmed; separate equipped jumping neckbreaker candidate 34. |
| Chris Jericho | CJ LIONTAM 365/366; DTHVYDR 199 equipped | Liontamer (558), user confirmed; separate fireman's carry drop (492). |
| Chris Benoit | CB CRIPFAC 329/328; PWRBOMB 233 equipped | Crippler Crossface (56), user confirmed prone opponent, arm trap and head pull; separate underhook-style powerbomb (459). |
| Ric Flair | RF LEGLOKF 361/362; LEGSWFD 209 equipped | Figure Four Leg Lock (67), user confirmed; equipped forward leg sweep (587) separate. |
| Bam Bam Bigelow | BB PILDRVR 229/230 | Sit-out piledriver / Greetings from Asbury Park candidate (457). User described sit-down suplex/piledriver; exact grip and name uncertain. Shared sequence does not imply same wrestler-specific title. |
| Billy Kidman | BK TBKSHOT 321 row 73 (contexts 7/9), 306 row 74, HURAA 220/219 equipped | 321 backward-rotating aerial landing (518), Shooting Star Press candidate only; 306 separate motion/reaction candidate, not the same clip. Hurricanrana (522) is equipped and matches Rey's identical decoded group. |
| DDP | DP DIAMCUT 202/201 | Diamond Cutter (580). |

Alternate anim01 records 95/96 (groups 170/171) show gait very similar to base_pw rows 116/117 WLKBWD/WLKFWD (112/113, groups 430/431), as user observed; they have the same 22-tick duration and similar visual sequence but distinct decoded hashes and modes 2 versus 0. Do not claim exact identity or alias IDs. Legacy BA/LM samples and other unlabelled clips remain uncertain. User's animfe female-bank and Hogan hulking-up suggestions remain hypotheses, as the namespace and exact appearance are not independently established here.

## Verification and limits

Portable PMC catalogue, motion decoding, weapon, scene, diagnostics and fingerprint/search suites passed. The real-data audit validates both executable profiles and all directory records, and checks that the new descriptive name lookup matches its group identity. Windows CI is the build mechanism; interactive Windows preview and PS1 emulator runtime were not available. This is the first visual review pass, not a completed manual audit of all 844 groups. Rendering all contact sheets is not equivalent to inspecting them. Next pass should cover the 690 unreviewed groups, particularly prototype-only differences, legacy namespaces, unidentified reactions/taunts and weapons with their PMO prop tracks. Full per-tick motion review and actual native triggers/looping/release/chaining/contact validation remain outstanding.
