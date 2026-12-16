# WCW Mayhem Save Editor

Native C++ PlayStation (PS1) save-editor and disc asset research project for WCW Mayhem (1999).

**Status: pre-decoding research / work in progress.** The editor is not yet implemented. No Mayhem-specific save offsets, asset formats, texture atlas layouts, or compatibility claims have been verified against a disc image in this repository.

## Objectives

- Read-only inspection of user-supplied PS1 BIN/CUE and ISO disc images, starting with the USA release (SLUS-00963).
- Import and validate LBA filelists; inventory disc files, nested archives, compression and other encodings.
- Develop format decoders, recursive extraction and lossless round-trip verification where applicable.
- Investigate textures, palettes, meshes, UVs, atlas layout, skeletons, animation and moveset data.
- Build a standalone native C++ Windows editor with asset preview and, once verified, save editing.
- Cross-reference Mayhem assets with the [WCW Backstage Assault Save Editor](https://github.com/khant735/WCW-Backstage-Assault-Save-Editor/tree/native-cpp).

## Research roadmap

| Stage | Status |
| --- | --- |
| Create repository and research baseline | Complete |
| Obtain user-supplied disc image and LBA filelist | Filelist received; disc image pending |
| Verify disc identity, file boundaries and format inventory | Pending |
| Decode archives and compression, validate round trips | Pending |
| Investigate texture, palette, model and animation formats | Pending |
| Build asset cross-reference database | Pending |
| Reverse-engineer Mayhem memory-card save layout and checksums | First options card inspected; field mapping pending |
| Implement Windows GUI and regression-tested editor | Pending |

## Disc inventory

The supplied 24-entry Mayhem PS1 filelist has been indexed. See the [source filelist](resources/disc-index/Mayhem_FileList.txt), [LBA-sorted CSV](resources/disc-index/disc_root.csv) and [initial comparison with Backstage Assault](docs/DISC_INVENTORY.md). Exact file sizes, disc identity and archive contents still require the disc image.

## Rings, backstage areas and save research

Mayhem includes wrestling rings and backstage areas. Both asset classes will be independently indexed, including geometry, textures, collision, venue IDs and potential cross-game compatibility. The first supplied memory-card image contains one active 8 KiB options save with three icon frames. See [arena scope and memory-card baseline](docs/ARENAS_AND_SAVE_BASELINE.md). Game-specific field meanings and arena mappings remain unverified.

## Cross-game compatibility

Mayhem and Backstage Assault will maintain independent wrestler, costume, part, move, arena and save mappings. Numerical IDs and filenames are not evidence of equality. Atlas construction, mesh formats, skeletons and animation formats must be verified independently.

Compare individual decoded texture layers before atlas assembly. Record exact hashes, palette-normalized or pixel comparisons, model topology and UV differences, and animation structure. Classify assets as exact matches, compatible after verification, requiring conversion, exclusive, incompatible, or unverified. Each mapping should include its source path, LBA, ID, hash, evidence and test status.

First investigation targets: Rick Steiner, Chris Jericho, Juventud Guerrera and Curt Hennig, based on the Backstage Assault experimental CAW research. Similarity alone is not proof of shared assets.

## Data and preservation

Keep original disc images, game binaries, copyrighted assets and personal save files out of the repository. Use locally supplied copies for research. Publish original tooling, metadata, documented findings and synthetic test fixtures. The disc inspector must be read-only. Save editing remains disabled until the game-specific layout is independently verified; preserve unrelated data and work on copies.

The Mayhem project is separate from Backstage Assault development to avoid regressions in the existing editor. Shared code will be considered only after its compatibility has been established.
