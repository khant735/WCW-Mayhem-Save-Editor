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

`0x8003D6E4–0x8003D734` indexes an eight-byte descriptor at `0x8008CF6C + preset_id*8`. Byte 0 is a signed base selector; -1 uses state byte `0x800FBFC8`. The 32-bit pointer at +4 is optional. If non-null, `0x8003D740–0x8003D774` walks two-byte parameter/value pairs, treating each value as signed and stopping when the parameter byte is `0xFF`. Each pair invokes `0x8003C6B0`. The table range ends at the adjacent known default selector table `0x8008CFD4`, consistent with 13 eight-byte descriptors and the previously recorded 13-entry FLUFF menu. Verified against both supplied retail binaries: FLUFF `0x800BA194–0x800BA1A4` indexes the eight-byte descriptor bank using the UI parameter ID; `0x800CA5F0–0x800CA5F8` passes that ID and selection to main dispatcher `0x8003C6B0`. Parameter 3 branches through the jump table at `0x80011E88` to `0x8003C784`, which calls `0x8003D6C0` at `0x8003C7FC`. This confirms the preset menu ordinal.

### Selector and archive name distinctions

The resolver reads a byte from the five-byte runtime row. It tests upper bits (`0x40`, `0x80`, `0xC0`), masks `0x3F` in relevant branches, may select layer zero or the alternate layer from `0x8008D050`, and can adjust prefixes/indices for specific groups, layers and state. This means menu index, saved byte, resolved texture key and archive index are distinct namespaces. Do not name textures by assigning sequential IDs. The resolver writes the formatted key into a caller-provided buffer and terminates byte 4 with NUL (`0x8003DFC4`, `0x8003DFE0`, `0x8003E04C`). Directory lookup and composition follow, rather than a direct numeric texture index. The existing checkpoints report 103 layers, followed consecutively in the CAW record at `+0x70..+0xD6` inclusive; the final record byte `+0xD7` is outside that copy if the recorded count is correct. Original-table readback now confirms 103 layers. This research is read-only; it does not modify saved CAW records.

## Read-only extraction tool

`python tools/mayhem_caw_tables.py /path/to/SLUS_009.63 /path/to/FLUFF.OVR > caw-tables.json`

The tool accepts the exact retail binary hashes already recorded in `caw-save-and-retail-asset-trace.md`; it rejects other revisions rather than assuming offsets. It reads 11 group descriptors, validates the 103 five-byte rows, reads 13 preset descriptors and signed override pairs, and reads all 60 FLUFF parameter slots at file offset 0x34718 (42 populated tables, 599 entries, 327 distinct exact labels). It preserves raw selector/prefix information, gives CAW record offsets, and reports verified ordinal menu-to-preset labels. It only reads the supplied files and prints JSON. Avoid committing or publishing private extracted game data.

`python -m unittest discover -s tools -p test_mayhem_caw_tables.py -v` — five synthetic tests passed 2026-12-19, covering full counts and offsets, signed pair values, invalid pointer/parameter/count rejection and PS-X EXE input range. These fixtures are synthetic. The extractor was subsequently run successfully on the original binaries supplied by the user; both SHA-256 checks passed.

## Original binary verification and selector replay

| Input | Bytes | SHA-256 |
|---|---:|---|
| SLUS_009.63 | 974848 | 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a |
| FLUFF.OVR | 314916 | d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426 |

The head-choice menu for parameter 5 is dynamic, using the pointer table at 0x8008CEC8 (six base groups plus the seventh fallback). The 13 template descriptors contain 46 override pairs in total.

| Preset | Base skin package | Override pairs |
|---|---|---:|
| NONE | Current base | 0 |
| WASP | skin8.psh | 2 |
| BIONIC | skin9.psh | 2 |
| INVISIBLE | skin10.psh | 2 |
| GRID | skin11.psh | 2 |
| MAYHEM | skin1.psh | 5 |
| SAMURAI | skin1.psh | 5 |
| DEATH | skin1.psh | 5 |
| DIABLO | skin1.psh | 5 |
| HILLBILLY | skin1.psh | 4 |
| NUKE | skin1.psh | 5 |
| CICLOPE | skin1.psh | 4 |
| REF | skin1.psh | 5 |

The one-based package numbering is confirmed at 0x8003D224–0x8003D230. The original preset and texture selector routines were evaluated using a bounded MIPS instruction tracer with branch/load delay handling, synthetic CAW state and hooks for disc-only skin loading, strlen and sprintf. This is not a full emulator, runtime screenshot test or game build. The skin archive loader is not exercised.

```sh
python tools/mayhem_caw_tables.py /path/to/SLUS_009.63 /path/to/FLUFF.OVR > caw-tables.json
python tools/trace_caw_labels.py /path/to/SLUS_009.63 /path/to/FLUFF.OVR > caw-trace.json
python tools/generate_caw_texture_labels.py caw-trace.json native-cpp/caw_texture_labels.hpp
```

The replay produced 7,352 scoped texture-reference rows with zero trace errors, yielding 758 package/key combinations, 787 distinct associations and 24 keys with multiple valid menu labels. Hair style and colour are replayed in combination. Examples:

| Package | Key | Menu label |
|---|---|---|
| chests.psh | chcL | STINGER |
| backs.psh | bkcL | STINGER |
| legs.psh | lf48 | STINGER |
| legs.psh | lf9 | JEANS |
| legs.psh | lf37 | CUT JEANS |
| heads.psh | hda6 | MOUNTAIN MAN |
| heads.psh | hg5 | SHORT HAIR / BLONDE |

The Asset Browser displays the exact scoped label next to existing SHPP resource names in CAW_PSX.BIG; multiple valid names are retained, not collapsed into an exclusive wrestler identity. The lookup is enabled only on USA retail images whose executable and overlay lengths and CRC-32 values agree with the verified files. The stricter offline generation tools require SHA-256 matches. Prototype/other revision labels are not assumed. Original resource names and bytes are unchanged.

Five extractor unit tests and a standalone native C++20 lookup test passed, including the supplied file revision gate, mutated input rejection, case folding, shared aliases and unknown-scope rejection. No game files are included in the commit. The original CAW_PSX.BIG was not available for inventory verification during this pass: 758 is the number of resolver keys, not a count of confirmed archive members. The Asset Browser only names entries actually present. The Windows GUI build and visual verification are separate from the standalone tests.
