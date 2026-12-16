# Disc verification and first archive decoding pass — 16 December 2026

## Verified input

Four numbered ZIP segments were concatenated in numerical order. ZIP CRC test passed for both entries. The extracted BIN is 728381472 bytes, exactly 309686 raw sectors of 2352 bytes. The CUE declares one MODE2/2352 track at index 01 00:00:00. ISO9660 primary volume descriptor at LBA 16, root at LBA 22, logical sector size 2048. All 24 root entries matched the supplied filelist filenames and start LBAs. Exact ISO directory byte counts are in [root_verified.csv](../resources/disc-index/root_verified.csv). XA entries are indexed but their raw sector extraction is not implemented.

BIN SHA-256: e9fd5f4c14df9dfb6d83c1e0f40b6284b453d1f2fc48a33e00961085d34c661a  
CUE SHA-256: 7aeff2865941ede0a5339bfae5b07d3e676e907f0956331e274d8b222fa03cb4

SYSTEM.CNF boots SLUS_009.63;1. The PS-X EXE header identifies load address 0x80010000, entry point 0x80057508, text size 0xED800, and initial stack address 0x801FFFF0. FLUFF.OVR and GAME.OVR are present; their loaders and game code are not yet traced.

## BIGF format: verified Mayhem variant

Header (big endian): magic BIGF, unpadded length, entry count, TOC end offset. Each variable-length record has a 32-bit offset, 32-bit length and NUL-terminated ASCII filename. In all 11 inspected non-audio archives, the header length equals TOC end plus the sum of member lengths (excluding alignment padding). Member offsets are aligned to eight bytes with zero fill. No overlaps or trailing padding were observed in these samples. Use actual ISO/member lengths, not the BIGF unpadded length, when validating physical member bounds.

A rebuild from parsed filenames and member bytes, independently recomputing the header, table and padding, produced exact byte-for-byte matches for every archive below. This verifies archive container decoding/repacking, not decompression or format decoding of individual members. No nested BIGF signatures were encountered among the indexed members; encoded payloads may still contain nested data.

| Archive | Members | Rebuild |
| --- | ---: | --- |
| FILESYS.BIG | 1 | PASS |
| LOADSCRN.BIG | 21 | PASS |
| FONTS.BIG | 2 | PASS |
| HUD.BIG | 94 | PASS |
| DATA.BIG | 115 | PASS |
| MOTEX.BIG | 454 | PASS |
| FE_MAIN.BIG | 107 | PASS |
| FE_JUNK.BIG | 15 | PASS |
| FE_PORT.BIG | 58 | PASS |
| FE_MISC.BIG | 8 | PASS |
| CAW_PSX.BIG | 18 | PASS |
| Total | 893 | 11/11 |

[Member index and SHA-256 hashes](../resources/disc-index/bigf_members.csv) records paths, parent offsets, size and signature hints. As requested, audio, XA and padding contents were excluded.

## Assets and formats discovered

- FILESYS.BIG contains linkinfo.pln (6550 bytes). Its internal format is unknown.
- DATA.BIG contains two KCHR-signature .pch files, 67 .pmc files, a .pmo, event .psh assets and miscellaneous resources.
- MOTEX.BIG contains 226 .ptl and 228 .p3o members. These are paired by filename in many cases; model/texture semantic interpretation and decoding remain pending.
- Candidate ring/backstage assets: ring, ringpsx, ringhigh, arena, arena1–4, stadium1–4, bathroom, boilroom, locker, loading, mediarm, dcarpark, ncarprk, secret, storage, entrance, mat0–17 (PTL), tbuckle1–4, fence, chair and cage. No venue ID/geometry mapping is asserted yet.
- FE_PORT.BIG contains 58 numbered port*.tim entries, including portFFFF.tim. Portrait IDs are not yet verified.
- CAW_PSX.BIG includes heads, chests, backs, arms, legs, boots, eleven skin .psh archives and all.pal.
- 52 SHPP files have validated little-endian sizes and directory bounds: 1257 named directory records. The CAW heads.psh directory has 161 entries, chests 105, backs 97, arms 177, legs 232, boots 32. SHPP directories start at 0x10, with four-byte tags and 32-bit little-endian offsets. [SHPP directory index](../resources/disc-index/shpp_entries.csv). Image payloads, palettes, atlas and UV mapping are not decoded by this pass.
- Signature scan flagged 205 possible TIM members and 105 possible RefPack members; these are signature heuristics, not validated decodes.

## Priority roster comparison

DATA.BIG/wrestler.pch (50532 bytes) and tom.pch (43078 bytes) contain the following name strings. Offsets are member-relative, decimal, first case-insensitive occurrence. These observations establish presence, not record IDs or model links.

| Wrestler | wrestler.pch | tom.pch | Candidate filename stem |
| --- | ---: | ---: | --- |
| Rick Steiner | 32299 | 31068 | RS |
| Chris Jericho | 29621 | 28309 | CJ |
| Curt Hennig | 29713 | 28395 | CH |
| Juventud Guerrera | 30763 | 29423 | JG |

The candidate initials match existing .pmc/.ptl/.p3o filenames, but identity must be verified against the game loader and roster records. TOM uses a different spelling for Juventud. Do not assume the .pch record order is the saved wrestler ID or that similarly named BSA assets are identical.

## Reproduction

```sh
python tools/inspect_disc.py "/path/to/WCW Mayhem (USA).bin" --out output
cd tools
python -m unittest -v
```

Five synthetic regression tests passed, and the actual BIN produced all 11 matching BIGF archives and all 24 expected root entries. This Python read-only research utility is separate from the planned native C++ Windows application. No Windows build or runtime game tests were performed. No copyrighted disc bytes or extracted asset binaries are published. Next: KCHR records and loader traces, PTL/P3O decoding, SHPP/TIM/RefPack payload validation, then exact or decoded-asset comparison with BSA.
