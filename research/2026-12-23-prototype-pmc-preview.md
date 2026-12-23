# July 1999 prototype PMC animation preview — 23 December 2026

**Historical first pass:** the uploaded executable subsequently confirmed the July decoder, corrected the special-scale hypothesis and recovered the eight rejected records. See [native verification](2026-12-23-prototype-pmc-native-verification.md). The original first-pass measurements below are retained for chronology.

## Why the dropdown was unavailable

The asset browser correctly recognizes the July prototype from the disc root (PSX.EXE rather than SLUS_009.63, with CAW.BIG, FE_SHAPE.BIG and FE_TITLE.BIG). CloneCD CCD/IMG mounting is already supported. The fault was downstream: `load_motion_catalog()` in main.cpp returned on `disc->prototype` before reading DATA.BIG, leaving the bank vector empty and disabling the bank/record controls. The command-line audit also explicitly rejected prototype discs. This was a deliberate earlier research limitation, not missing animation files.

Both paths now read the currently mounted archive. Model selection starts in bind pose; skeletal models can choose a bank and record, play/pause, single-step, toggle root travel and compare same-duration response records. The existing 30 ticks/s elapsed-time loop and rendering backends are unchanged. A new disc mount clears the previous catalogue, profile, roles, titles and playback selection. Static/non-skeletal geometry still cannot be animated: in this prototype BG_psx.p3o is a one-group static model; use GO_psx.p3o for the skeletal Goldberg model. SR_psx.p3o uses the SY gameplay bank.

## Original archives (read-only)

| Measurement | July prototype | USA retail |
| --- | ---: | ---: |
| DATA.BIG bytes | 8,215,848 | 8,215,000 |
| PMC banks | 67 | 67 |
| Directory records | 5,550 | 5,556 |
| Decoded records | 5,542 | 5,548 |
| Rejected records | 8 | 8 |
| wrestler.pch bytes | 50,352 | 50,532 |
| Native gameplay ID slots | 564 | 570 |
| Roster roles | 56 | 56 |

Prototype DATA.BIG SHA-256: `96178b512f7b06249a76aa79552d5c69ded7b297cff5c3545afeddb533a86c6a`.

Retail DATA.BIG SHA-256: `9bc84905477c232adce31721d3e8e173b54048aae73b32861976d847bc693816`.

Prototype MOTEX.BIG SHA-256: `8644da52e841714b7953c700db919ffab39f088ee3100ce25b9f8c5e4b21ec7f`.

All 67 bank names match; six entire banks are byte-identical (anim01, animfe, BA_pw, LM_pw, SR_pw, fluff). The other 61 differ. Matching each numbered row by label plus record bytes excluding its footer ID and extent gives 5,029 uniquely matched rows within the same named bank: 335 retain their ID and 4,694 shift by +6 in retail. Among changed banks all matched records through prototype ID 67 retain their IDs and all matched records from 68 onward shift by six. The six additional retail slots are 68–73. No assumption is made that every unmatched motion is identical.

| Example | Prototype ID | Retail ID |
| --- | ---: | ---: |
| DBLXHND | 373 | 379 |
| TOE HOLD (first record) | 370 | 376 |
| TOE HOLD (response record) | 371 | 377 |
| THRTLFT (matched record) | 498 | 504 |

The mounted `wrestler.pch` has the same 508-byte roster stride and 28-byte animation metadata stride. After applying the cross-build ID correspondence to compare the two PCHs, all 564 action-class bytes and all 564 response-role bytes agree, 2,815/2,820 raw response fields agree, and all 56 finisher plus 112 taunt assignments agree. The five differing response fields are why native prototype responses are read directly instead of translating a retail table. Move-family semantic candidates translate rule IDs only, and still require matching label, native action class and (for submission/sleeper families) response evidence. Native IDs in lists, filters, metadata captions and partner selection remain prototype IDs. BA/LM/SR are old byte-identical banks without verified prototype loader assignment; they can be manually viewed but are not joined to the prototype gameplay PCH. Front-end and ID-less records remain separate. The verified retail overlay title parser remains strict; literal roster titles can be read only when the mounted stats.psx structure and roster order match. Unconfirmed CAW titles remain unavailable.

## Executable profile and model selection

Retail uses the already verified SLUS_009.63 channel table at 0x8008F3A0, base scale at 0x8008B344 and decoder anchors at 0x8004584C / 0x80055BD4. Its default is identity channel order and scale 336. The existing model-selector tables are at file offsets 0x7F4D8 (retail) and 0x838D8 (prototype). The prototype model-to-bank join is applied alongside its existing 56-row identity validation; unmatched models retain the existing filename-based bank suggestion, including GO/BG and SY/SR aliases, only if the bank actually exists. Masked Rey is absent from the prototype archive; this change does not create that model.

The actual prototype PSX.EXE was not supplied with the archives used for this test. The new prototype lookup probe searches the mounted executable for invariant MIPS descriptor/quantization instructions and LUI + signed-low references for the channel permutation and scale, checks uniqueness, range and valid permutation, and uses the relocated values if matched. This probe was validated against the actual retail executable and synthetic relocated lookup fixtures (including invalid permutation, corrupt decoder and ambiguous reference rejection); matching the original prototype executable remains to be checked. If the probe cannot confirm the expected instructions, the viewer reports **Prototype compatibility preview (WIP)** and uses the identity map and scale 336, not retail absolute addresses. A matching lookup alone does not establish native interpolation or exact poses. Special angle scaling uses the shifted prototype IDs 370/371 (TOEHOLD) and 497/498 (THRTLFT), with matching label required; the retail rule remains unchanged. This is an archive-derived candidate, not a prototype executable trace.

## Validation

- All 11 portable native regression executables built locally and passed (including PMC motion/catalogue, model/OBJ, texture, GPU data, and resolution). Added regressions for relocated lookup validation, prototype-only fallback, shifted rule IDs and same-bank native response pairing, legacy bank isolation and unchanged retail scale/ID rules.
- Actual archive audit: 5,542/5,550 prototype entries decoded; retail 5,548/5,556 decoded with its executable profile. Eight pre-existing unsupported entries in each revision: the four animfe alternate quantization records and four legacy BA/LM/SR footer records outside the accepted format. No invalid entry is forced to play. Both audit commands deliberately return nonzero for the eight rejections.
- BB_pw first record is DBLXHND ID 373 in prototype; it is categorized as a strike, with native default response 280. The prototype audit finds 56 finisher records and 327 within-bank unique same-duration response comparisons. These are side-by-side pose comparisons, not guaranteed contact-aligned grapples.
- Actual prototype MOTEX/DATA pair: all 56 skeletal roster models, 4,945 own-bank clips, 29,670 sampled poses (start/mid/end, in-place and root travel), zero topology mismatch or decode failures and every clip has a non-bind sampled pose. This is a geometric validity test, not game-accurate visual confirmation.
- Windows build and tests are provided by the existing Actions workflow. Local environment has no Windows compiler or GUI; prototype in-app visual testing and native executable trace remain outstanding.

Repeat locally with user-provided files (no game data required for the synthetic tests):

```sh
MayhemPmcAudit --prototype --list path/to/prototype/DATA.BIG
MayhemPmcAudit --prototype-exe path/to/prototype/PSX.EXE --list path/to/prototype/DATA.BIG
MayhemPmcAudit --exe path/to/retail/SLUS_009.63 path/to/retail/DATA.BIG
MayhemPmcPoseAudit path/to/prototype/DATA.BIG path/to/prototype/MOTEX.BIG
```

The first uses the explicitly provisional compatibility profile, the second requires the executable lookup probe to succeed. Mounting a prototype disc directly selects the same profile automatically, with the fallback explained in its diagnostic. Neither originals nor prior patches are modified.
