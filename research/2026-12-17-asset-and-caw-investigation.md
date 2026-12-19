# WCW Mayhem USA PS1 research checkpoint — 2026-12-17

This records findings reported during the investigation, with observations and hypotheses distinguished from confirmed mappings. Preserve original disc data; never substitute invented portraits, moves, biographies, music or costumes. Temporary Lex Luger/Meng and Psychosis/Tokyo Magnum slot probes are not final independent roster entries.

## Resource identity and revisions
FILESYS.BIG (6590 bytes) contains linkinfo.pln (6550 bytes), 192 12-byte records, first 2304 bytes: model-name pointer, texture flag, texture-name pointer. 174 nonempty texture references, 18 absent. Case-insensitive MOTEX audit: 228 P3O (192 linked, 36 outside), 226 PTL (146 linked, 80 outside), 116 outside total. Earlier 124 count was a case-folding error.
454 archive entries checked by CRC32, MD5, SHA256 and byte equality; 421 unique, eight duplicate groups (41 files, 33 redundant); no identical P3O files. Exact PTL groups: arena1–3; AT/LU/PO base and 1–6 (21); fence1–4; fence5–6; FU/TM; nitrofx/nnitrofx; stadium1–3; tbuckle1–4.
TM/FU texture 37508 bytes CRC F33856B8 MD5 54ecb5b6b191dca0811ea598039142d6; models TM 55221 CRC B7BD20BA, FU 55157 CRC 846D6D79. AT/LU/PO texture 59588 CRC 10791107 MD5 36033c268222fad8214293dc6e23073b. BG/GO distinct textures and models; WS/ST distinct textures and models.
Raw same-offset model similarity: TM/FU 53.35%, WS/ST 53.24%, BG/GO 42.39%, LU/PO 48.49%, LU/AT 56.66%, PO/AT 53.78%. Not geometry similarity or chronological proof.

## ID crosswalk
110 PCH records (54 alternative, 56 retail); 192 reverse model IDs; 533 reverse animation IDs. Separate namespaces, not interchangeable.
| Wrestler | Alternative roster | Retail roster | Model |
|---|---:|---:|---:|
| Goldberg |19|22|58|
| Meng |35|—|45|
| Tokyo Magnum |52|—|63|
| Stevie Ray |49|52|67|
| Crow Sting |50|53|9|
| Wolfpac Sting |—|54|20|
Stevie Ray retail code SY, model SR_psx.p3o / SR_psx.ptl, animation SY_pw.pmc, portrait port0037.tim. Tokyo model tm_psx.p3o links FU_psx.ptl; FU model ID66. Rey masked model0, unmasked16. SJ1, TF2, TA3, NN4, WF5. User observes SJ/TF appear female/male child-like variants; identities not established. WF wireframe. LU24–30, PO31–37, AT38–44 CAW families; expansions Luchador/Powerhouse/Athletic tentative.
Runtime model selector SLUS RAM 0x8008ECD8 file 0x7F4D8, 56 bytes. Rey index42 default 0x10, MSKDLTLRY writes zero at 0x8008ED02. Lex default BA, Psychosis34. Model/name probes succeeded in game, original stats remained substituted-slot stats.

## Internal P3O names
228 scanned, 187 recognized name tables, 1219 records, 894 distinct names, 1140 candidate sections, nine identical-name-set groups. 16-byte record example TMheadp NUL FD FD FD FD 00 00 00 00. BG and GO share GOheadP, GOchestP, GObackP, GOarmP, GOlegfoP. FU and TM share TMheadp, TMchestp, TMbackp, TMbootp, TMlegrp, TMlegfp, TMarmbp, TMarmtp. Strong related-model evidence, not proof of revision chronology. CAW names CW_head1, CW_chest1, CW_boot1, CW_armdl. Identical component sets among numbered LU/PO/AT variants, arena/stadium groups, fences, turnbuckles. 41 models lack recognized trailing format; geometry/UV/joint decoding outstanding.

## CAW menu and runtime
FLUFF.OVR master descriptor table file 0x34728: 42 tables, 599 entries, 327 unique names. STINGER string 0x1C8, CUT JEANS 0x480, JEANS 0x574. Upper STINGER ID15 pointer 0x33F60; lower STINGER47 pointer 0x34114; JEANS9 0x3407C; CUT JEANS37 0x340EC; WOLFPAC23 0x340B4; BLACK TIGHTS15 0x34094; JERICHO32 0x340D8; SUPER CALO13 0x3408C. Other named parts: GOLDBERG GLOVES7, REY JR.9, LIZMARK JR8, SUPER CALO29, CICLOPE24, DAMIAN14 (candidate masks); LASH29, JUVI28 (lower clothing). IDs table-relative, categories inferred unless verified.
SLUS component descriptors RAM 0x8008CD34; layers 0x8008C890; archive pointers 0x8008F720; resolver 0x8003DAAC; setter 0x8003E160 (a0 component, a1 layer, a2 selector); composition region 0x80056A60. 103 five-byte layer records, 11 components: 0 cw_head1,1 cw_hair (heads.psh); 2 cw_chest1 (chests.psh); 3 cw_back1 (backs.psh); 4 cw_armul,5 cw_armur,6 cw_armdl,7 cw_armdr (arms.psh); 8 cw_legf1,9 cw_legb1 (legs.psh); 10 cw_boot1 (boots.psh).
Prefixes: hd/hda/hdp, hg/hdh/hdm/hds, ch/ct/chc/chl/chn, bk/bt/bkc/bkl/bkn, lgf/lf/lpf/lbf/lkf, lgb/lb/lpb/lbb/lkb, bot/bc. Arm remaps 0x8008CBA8 and 0x8008CBC8. Formatter 0x8003DFE4–0x8003E048: three-character prefixes use alphanumeric suffix 0–9,A–Z; two-character prefixes decimal.
34 upper +55 lower clothing selections, 178 component candidates; initial 110 filename matches, improved 155, 23 unresolved. STINGER upper15→21 chcL/bkcL; lower47→48 lf48/lb48; JEANS9→lf9/lb9; CUT JEANS37→lf37/lb37. All eight exist; complete menu-to-runtime mapping still unverified.
890 CAW vs 1430 MOTEX decoded RGB textures (1,272,700 possible pairs): only two exact matches, skin11.psh/bk11 and backs.psh/bk11 to WF_psx.ptl/WF_back1 (64x64). No exact Sting clothing matches. Palette, crop, flip, resize, compositing similarity remains outstanding. User suspects BAD top resembles Buddy Lee Parker/Sarge (DeWayne Bruce); unverified, inspect original art and period references.

## CAW templates
User verified menu templates in game; BIONIC resembles RoboCop. FLUFF descriptor 0x34730 count13, pointer table 0x33E90. IDs 0 NONE,1 WASP,2 BIONIC,3 INVISIBLE,4 GRID,5 MAYHEM,6 SAMURAI (user initially transcribed SAMUARI),7 DEATH,8 DIABLO,9 HILLBILLY,10 NUKE,11 CICLOPE,12 REF. Matching named part counts respectively WASP7 BIONIC7 INVISIBLE6 GRID5 MAYHEM2 SAMURAI5 DEATH6 DIABLO6 HILLBILLY2 NUKE4 CICLOPE4 REF4. BIONIC descriptor:selection pairs 7:26,12:31,25:15,27:6,28:51,36:12,37:23. CICLOPE 7:24,12:27,28:11,36:10. 91 name relationships including NONE. These are name matches, not applied preset records. Trace application routine, all colours, body proportions, attributes, rendering flags and possible unused presets. RoboCop WCW Capital Combat 19 May 1990 context, intentional reference unproven.

## Hidden roster and other research
Meng and Tokyo original alternative PCH names and models recovered; independent roster entries outstanding. PCH records stride508 at12, height +0x19 inches, weight +0x1A LE pounds; alternative Meng/Lex77/265, Tokyo/Psychosis70/200; retail Lex76/270, Psychosis70/200. Frontend Lex displayed 6'4 275; separate stats. FE_MAIN stats.psx offset0x2A590 size2077, 112 pointers for 56 hometown/signature pairs, no extra. No verified original Meng/Tokyo biographies, music, portraits or speech. PCH +0x1F faction Meng0 WCW Tokyo4 Cruiserweight. +0x1F2 moveset keys Meng16h/Tokyo1Ch same as alternative Lex/Psychosis; not proof of authentic movesets. 64 PMC archives,5454 entries,375 labels,533 numeric IDs max573. No ME_pw/TM_pw. SR alternate and SY retail. NERVHLD/FACLOKF candidate Tongan Death Grip unproven. PCH move block +0x28–0x14F 148 u16; secondary 28-byte records alt367 at0x7CE8 retail570 at0x823C. No substitute data.
Surfer Sting and jeans prototype Sting unresolved; Crow and Wolfpac are distinct retail entries. Prototype leads https://www.youtube.com/watch?v=Esi7PIqQ1cY and https://www.youtube.com/watch?v=uhl4MHlWgMo ; Meng https://www.youtube.com/watch?v=g3LEw7JaWFA .
Mayhem arena event index15, SLUS table0x8008D824, direct load0x8001E698; DATA mayhem.psh offset0x772A20 size39272; MOTEX mayhemh.ptl0x3B2618, mayheml.ptl0x3BC260, mayhemh.p3o0x9FA2C8, mayheml.p3o0xA02D88, mayhemb.p3o0xC6B610. Playability unproven.
CAW memory card WCWOPT block0x2000, settings0x2200 length128, CAW0x2280 length5504, CRC16 reflected A001 init FBEA no xor; 216-byte records0x2284,25 capacity. CAWALPHA glasses6 vs0 differ +0x4C/+0x77; +0x3C moveset key. User verified MEMORY CARD SLOT1 shows CAWs; local CREATED WRESTLERS not equivalent.
Disc audit 309686 sectors, first23 system,309513 listed,150 trailing zero payload; no unexplained allocation gaps, PAD zero. Four XA videos VCRUISE,VHEAVY,VEADOLBY,VMAYHEM excluded from audio extraction.
Audio: 26 music, 4611 speech streams,566 speech bank samples,535 ZSOUND distinct compressed samples; total 5738 decoded recordings (one cross-set duplicate noted). ZSOUND 501 entries:467 BNKl,31 MIDx,1 CRDl,2 other; 899 nonzero bank pointers,535 distinct compressed SHA256. Bank count u16+6, table+20, relative q=20+4*j+x, PT marker; TLV 88 payload offset,85 sample count,84 rate. 8 provisional rates. MIDx 14658 events,425 note on/off each,11943 controllers,93 program,1525 pitch,216 timing,31 end. 100Hz scheduler, 24 SPU voices. Sequences 0–22 bank31; 23 dynamic; 491→33,492→35 candidate,493→38,494→39,495→36,496→42,497→39/43 ambiguous. MIDI register0x80080440, start0x800805E0, interpreter0x8007C050, scheduler0x8007C28C, timer0x80074B80. No MIDx WAV rendering yet; 979 unclassified speech entries outstanding.
Prior extracted texture archive (2997 images) https://drive.google.com/file/d/1JUGeElOHFZh2B0KPX6fN0iImDAI7_xfI/view ; sheets https://drive.google.com/file/d/1Cu45DvXzgtNW-BXCsGK0Fm5YltE-FA_4/view ; PSXRecomp code https://drive.google.com/file/d/1L3B29-LqefA0CUdq8aw9E5IbGhupAu19/view .
## Preservation scope
This checkpoint is a textual research record, not a fresh independent validation of every previous result. Generated CSVs and raw evidence should be archived separately; do not commit original disc binaries or copyrighted artwork/audio. Preserve uncertainty and original spellings. No game assets modified by this documentation.

## 2026-12-19 — Retail and prototype model identity tables

Retail SLUS_009.63 file offset 0x7F4D8: 56/56 selectors resolved in the user's native Windows build. Prototype PSX.EXE file offset 0x838D8: unique scan candidate, 56/56 valid model references and 56/56 roster-code matches in the supplied diagnostic. Difference 0x4400 bytes. Both tables index the 192 records of FILESYS.BIG/linkinfo.pln. Primary wrestler.pch record stride is 508 (header +8), character code at row +0x1F4 (not +0x1F8); tom.pch supplements missing identities. Retail user screenshot reports 59 roster names, 191 model links and 65 linked texture identities. Prototype before direct integration reports 59, 191 and 64 respectively.

Prototype selectors: `61,179,49,50,22,6,12,8,71,180,47,183,48,188,187,46,190,72,11,59,10,64,58,184,51,68,181,65,18,54,57,53,182,14,15,186,70,21,56,52,23,189,16,17,13,178,60,7,69,19,62,185,67,9,20,55`.

Prototype row 42 selects RM_psx.p3o (16), not masked model 0. Prototype masked appearance is not established by this table. Direct prototype integration commit d2a79ca requires runtime confirmation. Portrait and costume mapping remain incomplete; resolving a selector is not visual verification of its identity.
