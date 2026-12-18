# WCW Mayhem Save Editor

Native C++ PlayStation (PS1) save-editor and disc asset research project for WCW Mayhem (1999).

**Status: disc decoding in progress.** The US disc root and 11 non-audio BIGF archive containers have been verified, including byte-exact reconstruction. The native editor and cross-game asset compatibility are not yet implemented or verified.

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
| Obtain user-supplied disc image and LBA filelist | Complete |
| Verify disc identity, file boundaries and format inventory | 24/24 root entries matched |
| Decode archives and compression, validate round trips | 11/11 BIGF container rebuilds; payload decoding pending |
| Investigate texture, palette, model and animation formats | SHPP directories indexed; payload decoding pending |
| Build asset cross-reference database | Pending |
| Reverse-engineer Mayhem memory-card save layout and checksums | First options card inspected; field mapping pending |
| Implement Windows GUI and regression-tested editor | Pending |

## Disc inventory

The supplied 24-entry Mayhem PS1 filelist has been indexed. See the [source filelist](resources/disc-index/Mayhem_FileList.txt), [LBA-sorted CSV](resources/disc-index/disc_root.csv) and [initial comparison with Backstage Assault](docs/DISC_INVENTORY.md). The supplied BIN confirms all 24 root entries. See the [verified disc research](docs/DISC_VERIFICATION.md), [exact root inventory](resources/disc-index/root_verified.csv), [893 BIGF members](resources/disc-index/bigf_members.csv) and [1257 SHPP directory entries](resources/disc-index/shpp_entries.csv). A [read-only Python research tool](tools/inspect_disc.py) verifies the archive round trips; five synthetic tests passed. The older inventory is preserved as the pre-disc baseline.

## Rings, backstage areas and save research

Mayhem includes wrestling rings and backstage areas. Both asset classes will be independently indexed, including geometry, textures, collision, venue IDs and potential cross-game compatibility. The first supplied memory-card image contains one active 8 KiB options save with three icon frames. See [arena scope and memory-card baseline](docs/ARENAS_AND_SAVE_BASELINE.md). Game-specific field meanings and arena mappings remain unverified.

## PSXRecomp code research

The USA executable and both overlays have been translated to research C and analyzed as MIPS with upstream PSXRecomp. The [results and PAL comparison](docs/PSXRECOMP_USA.md) and [reproduction helper](tools/prepare_recomp.py) are available. Generated game code is kept local; overlay coverage and runtime behavior are not yet verified.

## Retail PS1 texture research — 17 December 2026

The USA retail disc texture audit recovered 2,997 decoded texture images, arranged into 43 labelled PNG contact sheets by source BIG archive. The sheets cover CAW parts, wrestler materials, arena assets, portraits, menus, loading screens and HUD graphics.

[Download all 43 PNG texture sheets and CSV index (Google Drive)](https://drive.google.com/file/d/1Cu45DvXzgtNW-BXCsGK0Fm5YltE-FA_4/view?usp=drivesdk).

### Findings

- SHPP/SHPS indexed textures use palette data and, for compressed entries, EA RefPack (0x10FB). The audit also decodes TIM and PTL texture resources.
- Meng and Tokyo Magnum have retained retail MOTEX model and texture resources (`ME_psx` and `tm_psx`). Both can now be made playable through roster hacks; neither is normally selectable in the unmodified retail game.

### Restoring unused wrestlers: Meng and Tokyo Magnum

Assets for Meng and Tokyo Magnum were left in WCW Mayhem before its retail release. Roster hacks now allow their retained appearances to be used in playable matches, restoring characters otherwise unavailable through normal selection. The appearance patches use Lex Luger for Meng and Psychosis for Tokyo Magnum as donor slots; this does not by itself establish restoration of their original movesets, entrance music or portraits.

Tokyo Magnum was primarily an enhancement wrestler (jobber) in WCW. Meng later won the WCW Hardcore Championship at Sin in January 2001 and departed for the WWF after his WCW contract expired, returning as Haku. These events occurred after Mayhem's 1999 release and are historical context, not evidence for why his character was omitted.

The in-game test screenshots confirm both restored names appear in the wrestler selection menu and both models can compete in a Monday Nitro match. The donor slot metadata still needs correction: Meng displays the Torture Rack and Tokyo Magnum displays the Guillotine Legdrop. Their original movesets and biographical statistics are not yet verified.

![Meng restored roster selection](Screenshot%202026-12-17%20053013.png)

![Tokyo Magnum restored roster selection](Screenshot%202026-12-17%20053228.png)

**Meng vs Tokyo Magnum — in-game gameplay**

![Meng vs Tokyo Magnum in-game screenshot](Screenshot%202026-12-17%20053317.png)

- The ST and WS retail Sting texture sets correspond to Wolfpac and Crow appearances. These are not evidence of a blond Surfer Sting or the early prototype jeans costume.

### Early Sting prototype attire — Loose in Los Angeles (1999)

EA Sports and WCW promoted Mayhem at E3 in Los Angeles in May 1999. A promotional segment broadcast on WCW Monday Nitro on 24 May 1999 shows an early build marked 50% complete. Sting appears in a black sleeveless scorpion-logo top and dark trousers rather than his retail singlet. The footage also shows a different logo and momentum-meter design.

- [WCW Mayhem Prototype Footage / Loose in Los Angeles '99 — Blast Master](https://www.youtube.com/watch?v=uhl4MHlWgMo) — original promotional segment followed by a slowed-down replay of the brief gameplay footage at 0:42.
- [Additional WCW Mayhem prototype footage](https://www.youtube.com/watch?v=Esi7PIqQ1cY) — further early footage supplied as a development reference.

The early footage is visual evidence of an alternative Sting costume during development, not proof that its original model or textures survive on the retail PlayStation disc. The precise trouser material (jeans or slacks) remains unconfirmed.
- Mayhem arena resources include mayhem.psh, mayhemh.ptl, mayheml.ptl and associated P3O models. Playability is not yet verified.
- Decoded sheets are research previews, not proof of correct runtime UV mapping, transparency, costume assembly or cross-game compatibility.

The PNG archive is currently hosted externally; the repository's existing asset-preservation policy is retained until the binary sheets can be committed directly.

## Cross-game compatibility

Mayhem and Backstage Assault will maintain independent wrestler, costume, part, move, arena and save mappings. Numerical IDs and filenames are not evidence of equality. Atlas construction, mesh formats, skeletons and animation formats must be verified independently.

Compare individual decoded texture layers before atlas assembly. Record exact hashes, palette-normalized or pixel comparisons, model topology and UV differences, and animation structure. Classify assets as exact matches, compatible after verification, requiring conversion, exclusive, incompatible, or unverified. Each mapping should include its source path, LBA, ID, hash, evidence and test status.

First investigation targets: Rick Steiner, Chris Jericho, Juventud Guerrera and Curt Hennig, based on the Backstage Assault experimental CAW research. Similarity alone is not proof of shared assets.

## Data and preservation

Keep original disc images, game binaries, copyrighted assets and personal save files out of the repository. Use locally supplied copies for research. Publish original tooling, metadata, documented findings and synthetic test fixtures. The disc inspector must be read-only. Save editing remains disabled until the game-specific layout is independently verified; preserve unrelated data and work on copies.

The Mayhem project is separate from Backstage Assault development to avoid regressions in the existing editor. Shared code will be considered only after its compatibility has been established.


## Animated stage, entrance and main menu textures

The WCW Mayhem Save Editor Asset Browser now extracts, decodes, previews and exports the original low-resolution animated sprites and textures used for stages, entrances and TitanTron screens, including APNG and GIF export. Extracted examples include Halloween Havoc, Mayhem, Monday Nitro, Nitro Classic and the spinning WCW main menu logo.

| Halloween Havoc | Mayhem | Monday Nitro | Nitro Classic | Main menu WCW logo |
| --- | --- | --- | --- | --- |
| ![Halloween Havoc](HH.png) | ![Mayhem](Mayhem.png) | ![Monday Nitro](Nitro2.png) | ![Nitro Classic](Nitro.png) | ![Spinning WCW logo](Main%20Menu%20WCW%20logo.png) |

| Bash at the Beach | Fall Brawl | Road Wild | Saturday Night |
| --- | --- | --- | --- |
| ![Bash at the Beach](Bash%20at%20the%20Beach.png) | ![Fall Brawl](Fall%20Brawl.png) | ![Road Wild](Road%20Wild.png) | ![Saturday Night](Saturday%20Night.png) |

| Slamboree | Souled Out | Spring Stampede | Starrcade |
| --- | --- | --- | --- |
| ![Slamboree](Slamboree.png) | ![Souled Out](Souled%20Out.png) | ![Spring Stampede](Stampede.png) | ![Starrcade](Starrcade.png) |

| SuperBrawl | The Great American Bash | Thunder | Uncensored |
| --- | --- | --- | --- |
| ![SuperBrawl](SuperBrawl.png) | ![The Great American Bash](The%20Great%20American%20Bash.png) | ![Thunder](Thunder.png) | ![Uncensored](Uncensored.png) |

| World War III |
| --- |
| ![World War III](World%20War%20III.png) |

Original animated PNG exports at native resolution. Open an image directly if the README preview does not animate.

WCW Mayhem used animated sprites rather than wrestler entrance video footage. WCW Backstage Assault featured video footage but lacked conventional ringed arenas. A future enhanced Mayhem could potentially display actual wrestler entrance footage on arena screens instead of sprites, or use higher-resolution AI-upscaled sprite sequences (up to 16× native resolution), preserving transparency and animation consistency. These are proposed enhancements, not implemented features.
