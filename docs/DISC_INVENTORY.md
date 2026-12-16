# Mayhem PS1 disc inventory — 16 December 2026

## Evidence and limitations

Source: user-supplied `Mayhem_FileList.txt`, 2,742 bytes, UTF-16LE with BOM, SHA-256 `bce78c4826988252d93660e49c93a9ff981c0229406afdf1e2d3c21a7db5a1e2`. The [transcription](../resources/disc-index/Mayhem_FileList.txt) is UTF-8 with normalized newlines. The [CSV](../resources/disc-index/disc_root.csv) is sorted by numeric LBA and retains the displayed sizes and timestamps.

24 distinct root entries: 14 BIG, 4 XA, 2 PAD, 2 OVR, SYSTEM.CNF and SLUS_009.63. The executable filename indicates a likely US release; disc identity must be confirmed from SYSTEM.CNF and disc hashes.

The supplied sizes are rounded, not exact byte counts. For the first 23 rows, the CSV span is the next listed start LBA minus the current start LBA. The byte-span column assumes 2048 logical bytes per sector and may include padding; it is not an exact file length or a raw BIN byte offset. XA sector layout, any omitted extents and final disc boundary remain unverified. No disc image has been inspected and no archive members have been decoded.

## Comparison with Backstage Assault

Reference: [Backstage Assault native-cpp disc map](https://github.com/khant735/WCW-Backstage-Assault-Save-Editor/blob/native-cpp/resources/Filelist.txt). Mayhem displayed sizes are rounded; Backstage Assault sizes below are the reference map's exact byte counts.

| File | Mayhem LBA | Mayhem size | BSA size (bytes) | Research significance |
| --- | ---: | ---: | ---: | --- |
| FILESYS.BIG | 113116 | 6.44 KB | 16 | Potential index; inspect magic and executable access |
| CAW_PSX.BIG | 126975 | 1.57 MB | 2470385 | Same name, no internal compatibility established |
| DATA.BIG | 115737 | 7.83 MB | 10594505 | Compare archive structures and records |
| MOTEX.BIG | 119749 | 12.79 MB | Not in reference root list | Investigate whether it contains motion, texture or model records; name alone is insufficient |
| FE_MAIN.BIG | 126300 | 171.42 KB | 365500 | Compare front-end resources |
| FE_JUNK.BIG | 126386 | 129.46 KB | Not in reference root list | Unknown contents |
| FE_PORT.BIG | 126451 | 204.21 KB | Not in reference root list | Possible portrait resources; unverified |
| FE_MISC.BIG | 126554 | 840.10 KB | Not in reference root list | Unknown contents |
| FLUFF.OVR | 112808 | 307.54 KB | 400552 | Compare code and data loaders |
| GAME.OVR | 112962 | 306.88 KB | 403052 | Compare code and data loaders |

Mayhem's supplied root list does not contain BSA's CAW_DATA.BIG, COSTUMES.BIG, MOD3D.BIG, FE_ONCE.BIG, FE_PINUP.BIG or FE_SEC.BIG. Their Mayhem equivalents might be nested, combined, renamed or absent; this cannot be inferred from the root list.

## Investigation order

1. Validate BIN/CUE or ISO geometry and filesystem extents, confirm boot executable and hash disc and files.
2. Inspect FILESYS.BIG and SLUS_009.63 / FLUFF.OVR / GAME.OVR loader references. Determine archive magic, index boundaries, endianness, compression and alignment.
3. Inspect CAW_PSX.BIG, MOTEX.BIG, DATA.BIG, and FE archives recursively; only reuse BSA decoders where verified against samples. Track original bytes and round-trip results.
4. Locate wrestler-specific records, palette and texture layers, meshes, UVs, skeletons, animation data and costume IDs. Treat file paths and IDs independently for each game.
5. Compare Rick Steiner first, followed by Chris Jericho, Curt Hennig and Juventud Guerrera. The BSA CAW wireframe selection portrait is not a model comparison; use rendered models, source texture hashes, UV topology and palette data. Record exact matches, convertible formats, and unverified similarities separately.
6. Add standalone read-only Mayhem disc inspection, and document tested cross-game mappings for the BSA editor without changing its save format. Defer audio, FMV and padding analysis.

No proprietary game data beyond the supplied file metadata is included.
