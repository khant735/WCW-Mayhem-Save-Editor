# USA retail CAW preset and texture resolution — 2026-12-19

Source: user-supplied `01-WCW-Mayhem-USA-PSXRecomp-Code-Research.zip` (SHA-256 `4eb46e2ab37f016c5720154dbab6dfd27b8cf07d735f5c7cc47e0f318cd5beb8`). All 357 ZIP members passed the integrity check. The package contains generated C and annotated MIPS for SLUS_009.63, FLUFF.OVR and GAME.OVR, not original executables or recovered developer source. The overlay heuristic output can misclassify data. The following trace uses main-executable annotated assembly and cross-checks the generated C entry points (not a runtime test). Do not publish the private code ZIP.

## Confirmed control flow

| Main RAM address | Role / supporting evidence |
|---|---|
| `0x8003C4EC` | Initialise 11 group descriptors, writing base selectors from `0x8008CFD4` and clearing subsequent layer selectors. |
| `0x8003E160` | Store selector byte at `*(group_descriptor+4) + layer*5`; set dirty flag `0x8009EA80` and per-group byte `0x8009EA98+group`. |
| `0x8003D4FC` | Copy byte zero of every five-byte layer record into the CAW record, consecutively from +0x70. Also copy the separate +0x44/+0x45/+0x46/+0x48 state values. |
| `0x8003D5F0` | Inverse copy of +0x70 onward into runtime layer records; reload separate state values. |
| `0x8003D6C0` | Reset appearance (`0x8003E4D4`, `0x8003C4EC`), select base via `0x8003D264`, apply an indexed preset's parameter overrides. |
| `0x8003C6B0` | Dispatch a preset parameter/value pair through a 60-entry jump-table range (parameter IDs 0–59; not 60 distinct garment names). |
| `0x8003DAAC` | Resolve group/layer into a short texture key, including conditional remaps. See below. |
| `0x80056A50` | Compose selected layers; calls the resolver at `0x80056BD0`, `0x80056D20`, `0x80056F6C` with key type 0. |
| `0x80055DC0` | Search directory: count at +8, first entry at +16, 8-byte entry stride, key comparison via `0x80072FF4` with argument 4; missing key returns -1. Comparator folds ASCII letter case. |

### Preset application

`0x8003D6E4–0x8003D734` indexes an eight-byte descriptor at `0x8008CF6C + preset_id*8`. Byte 0 is a signed base selector; -1 uses state byte `0x800FBFC8`. The 32-bit pointer at +4 is optional. If non-null, `0x8003D740–0x8003D774` walks two-byte parameter/value pairs, treating each value as signed and stopping when the parameter byte is `0xFF`. Each pair invokes `0x8003C6B0`. The table range ends at the adjacent known default selector table `0x8008CFD4`, consistent with 13 eight-byte descriptors and the previously recorded 13-entry FLUFF menu. Actual descriptor contents and frontend-to-preset mapping have not been freshly verified against original binaries. Menu labels are already documented in `2026-12-17-asset-and-caw-investigation.md`; ordinal matching is a candidate until the call-site mapping is confirmed.

### Selector and archive name distinctions

The resolver reads a byte from the five-byte runtime row. It tests upper bits (`0x40`, `0x80`, `0xC0`), masks `0x3F` in relevant branches, may select layer zero or the alternate layer from `0x8008D050`, and can adjust prefixes/indices for specific groups, layers and state. This means menu index, saved byte, resolved texture key and archive index are distinct namespaces. Do not name textures by assigning sequential IDs. The resolver writes the formatted key into a caller-provided buffer and terminates byte 4 with NUL (`0x8003DFC4`, `0x8003DFE0`, `0x8003E04C`). Directory lookup and composition follow, rather than a direct numeric texture index. The existing checkpoints report 103 layers, followed consecutively in the CAW record at `+0x70..+0xD6` inclusive; the final record byte `+0xD7` is outside that copy if the recorded count is correct. These counts require original-table readback; do not overwrite save files based on the new extractor alone.

## Read-only extraction tool

`python tools/mayhem_caw_tables.py /path/to/SLUS_009.63 /path/to/FLUFF.OVR > caw-tables.json`

The tool accepts the exact retail binary hashes already recorded in `caw-save-and-retail-asset-trace.md`; it rejects other revisions rather than assuming offsets. It reads 11 group descriptors, attempts to validate the prior 103 five-byte rows, reads 13 preset descriptors and signed override pairs, and reads the documented 42 FLUFF menu tables (599 entries). It preserves raw selector/prefix information, gives CAW record offsets, and marks ordinal menu-to-preset labels as candidates. It only reads the supplied files and prints JSON. Avoid committing or publishing private extracted game data.

`python -m unittest discover -s tools -p test_mayhem_caw_tables.py -v` — five synthetic tests passed 2026-12-19, covering full counts and offsets, signed pair values, invalid pointer/parameter/count rejection and PS-X EXE input range. These fixtures are synthetic and do not independently validate the real data tables. The recovered ZIP omits raw data sections needed for a verified output; neither original binary was found in the accessible Library/Drive search this session. No runtime build, save patch, asset label replacement or verified preset output generated. The next step is to run the inspector on the original retail files already used by earlier research; then cross-reference actual preset parameters against menu dispatch, and test exact texture keys against the existing archive index.
