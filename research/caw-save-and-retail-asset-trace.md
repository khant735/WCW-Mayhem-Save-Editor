# USA retail TESTCAW / hidden assets trace — 2026-12-17

> **In-game test correction (2026-12-17):** The supplied template probes changed the displayed Options username only, according to the user's retail game test. They did not demonstrate a created wrestler appearing or changing. Treat the probe archive as failed gameplay validation, not as working CAW edits. The static record-layout evidence below remains useful, but the association between the fixture and a successfully saved/loaded CAW must be verified independently. Do not distribute these probes as unlocks.

**Update:** A subsequent genuine in-game CAWALPHA save confirms the 216-byte CAW records are persisted in WCWOPT; see the follow-up section below. External edits and cold-boot loading remain unverified.

Evidence: supplied 128 KiB TESTCAW memory card (SHA-256
`63c042d84a78db29350a0ad2b0c5f1f40be52ee34658fcb59bf5110dc67134a9`),
earlier blank-name baseline, original USA SLUS_009.63 and FLUFF.OVR, GAME.OVR,
raw Mode 2 BIN and supplied retail asset index. All offsets below refer to the
specific supplied memory-card layout, not arbitrary card directory placements.
Executable SHA-256: SLUS_009.63 `967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a`;
FLUFF.OVR `d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426`.
No game binaries, game textures or user memory-card images committed.

## Save structure and integrity — verified

| Full-card offset | Size | Purpose |
|---|---:|---|
| 0x2200 | 0x80 | settings section, including checksum and format tag |
| 0x2280 | 0x1580 | WCWOPT secondary section; static CAW-table association, runtime effect unresolved |
| 0x2284 | 0xD8 | first candidate record; starts with TESTCAW (observed as Options username) |
| 0x22C0 | 2 | record +0x3C: signed 16-bit retail KCHR template reference (0x002E in fixture) |

The two 16-bit section headers are CRC, then format tag 0x0138.
MIPS 0x80023110 and 0x80023148 call 0x80072780 with the first two bytes
excluded, lengths 126 and 5502 respectively. 0x80023198 and 0x80023214
write the format tag. 0x800285D0–0x800285E8 recompute both in the combined
5632-byte save path. FLUFF 0x800CCD38–0x800CCD40 checks the tag.
The CRC table at 0x800976C0 is two 256-byte arrays; all 256 entries match
reflected polynomial 0xA001, initial state 0xFBEA, no final XOR. Result stored
little-endian. Tested independently by translating the MIPS table recurrence
and bit-at-a-time algorithm.

| Card | Settings CRC | CAW CRC |
|---|---|---|
| Baseline | 0x1804 | 0x1552 |
| TESTCAW | 0x9BB8 | 0x3C64 |

Four matches out of four. Only 49 bytes differ between baseline and TESTCAW.
First candidate record begins at 0x2284. Main 0x80022D60 extracts bits
8–11 as bank, and 0x80022D6C extracts the low byte as record index.
0x80022D74 uses 0x8009AE54 + index * 216 for local bank 15.
FLUFF 0x800C8650 and 0x800C88FC construct local IDs as 0x1F00 + index.
FLUFF 0x800C8794–0x800C87B4 scans nonempty names in steps of 216,
and 0x800C8800–0x800C889C copies a full 216-byte record.
Do not infer slot count from section length alone; the remainder is unresolved.

### Directory and save-path recheck after failed gameplay test

The supplied card has two separate allocated single-block directory entries:

| Name | Data block | Payload start |
|---|---:|---:|
| BASLUS-00963WCWOPT | 0x2000 | 0x2200 |
| BASLUS-00963WCWGAM.A | 0x4000 | 0x4200 |

The executable pointer table at 0x8008B13C names WCW MAYHEM OPTIONS,
0x8008B144 names WCWOPT, and 0x8008B148 names WCWGAM. The combined
5632-byte write at 0x800285B0–0x800285E8 targets WCWOPT. A separate
128-byte path at 0x80027C20–0x80027C44 targets offset zero of that file;
0x80028024–0x8002804C targets the secondary 5504 bytes at offset 128.
The WCWGAM.A header has version 0x0138 and CRC 0x4710, matching the
384-byte section at 0x4200. It was not changed by any probe.

FLUFF contains distinct Save Wrestler / SAVE WRESTLER MENU / LOADING
CREATED WRESTLER strings. The correct validation is a memory card made
by explicitly saving a created wrestler with a unique name and confirming
that the wrestler survives a cold boot and can be selected. Compare that
card against the original while leaving the Options username unchanged.
No new offsets should be promoted to verified writable CAW fields until
that comparison and load-path validation succeed.

## CAW appearance and template fields — static candidate mapping

0x80022E50 reads record +0x3C and calls 0x800242E0 / 0x8003B5E8.
The latter searches loaded KCHR rows for a signed halfword at row +0x1F2;
0x8003B444 copies the matching 508-byte row. The main executable at
0x80013BE4 and 0x80013F28 loads **wrestler.pch**, not tom.pch, before
initialising the KCHR table. Thus this field is a retail template selector,
not a direct arbitrary disc-model index. Fixture 0x2E resolves Bobby Blaze.

The separate appearance decode at 0x80023C84–0x80023FD4 reads bytes
+0x44 through +0x6F into the CAW editor state (with gaps and reordered
destinations); 0x8003D5F0 copies a series of bytes from +0x70 onward into
eleven part/colour parameter tables, and separately reads +0x44, +0x45,
+0x46 and +0x48. The ninth through twenty-first lines of that function
show 5-byte destination stride for each parameter. The exact named
garment/texture association of each byte and selector range is not yet
verified. Do not overwrite these fields with PCH row numbers or atlas IDs.
Packed nibbles at +0x3E (high byte), +0x40, +0x42 are copied separately
by 0x80022EB4–0x80022F54; preserve them during template-only tests.

## Meng / Tokyo Magnum — model and texture evidence

Both are absent from the 56 rows of retail wrestler.pch. The alternate
tom.pch has 54 rows of 0x1FC bytes, with name strings addressed via
16 + count*stride + row's first u32. Its +0x1F2 selector is **not unique**.

| Candidate | tom row (zero-based) | Name offset within tom.pch | Template key | Same retail key |
|---|---:|---:|---:|---|
| Meng | 35 | 0x76C8 | 0x16 | Lex Luger |
| Tokyo Magnum | 52 | 0x7C3C | 0x1C | Psychosis |
| Sting | 50 | 0x7B9E | 0x27 | Sting |

The original character-specific two-letter code at row +0x1F8 is ME for
Meng, TM for Tokyo Magnum, ST for Sting. The retail Sting row at ordinal
53 uses WS; Wolfpac Sting at ordinal 54 uses ST. Do not confuse the
alternate-table key with the two-letter mesh reference.
The model material names and texture entries corroborate both hidden pairs:

| MOTEX.BIG member | Archive offset | Size |
|---|---:|---:|
| ME_psx.p3o | 0xA13238 | 53785 |
| ME_psx.ptl | 0x3CD930 | 39428 |
| tm_psx.p3o | 0xC1AFB8 | 55221 |
| tm_psx.ptl | 0x62D578 | 37508 |

ME model material names: MEbootp, MEarmbp, MElogop, MElegp, MEheadp,
MEbackp, MEarmtp, MEchestp (model table begins at 0xD198).
TM: TMbootp, TMlegrp, TMarmbp, TMlegfp, TMheadp, TMbackp, TMchestp,
TMarmtp (model table begins at 0xD734). All eight names for each model
occur in its PTL directory, in 32-byte entries beginning at offset 4.
MG is Mean Gene (retail row code MG), **not Meng**.
A standalone original appearance selection or CAW part selector for
either character has not been proven; no unique retail IDs assigned.

## Sting prototype costume

FLUFF literal strings JEANS (file 0x574, pointer 0x800E495C), CUT JEANS
(file 0x480, pointer 0x800E49CC), STINGER (file 0x1C8, pointers
0x800E4840 and 0x800E49F4) are verified. They are table entries, not
verified costume IDs. Both ST and WS PTLs exist, each with seven named
body/material entries. Neither confirms the early prototype top/jeans
combination; texture visual comparison and selector mapping remain pending.

## Hidden Mayhem arena

SLUS table 0x8008D824 is a 17-entry event texture pointer array.
0–14 correspond in order to nnitro, thunder, saturday, souledot, suprbrwl,
uncensrd, stampede, slambore, ambash, bshbeach, roadwild, fallbrwl,
haloween, wwiii, starcade; **15 = mayhem.psh**, 16 = nitro.psh.
MIPS 0x8001D5EC–0x8001D620 indexes this array using a byte at +0x1B
of an in-memory object; a companion array at 0x8008D8B0 has pointer
0x8008D728 for index 15. 0x8001E698 also loads the Mayhem texture
directly without dynamic indexing. This establishes a genuine executable
event texture index, not a proven playable arena or save field.
The assets in the retail disc include:
- DATA.BIG/mayhem.psh 0x772A20 (39272 bytes)
- MOTEX.BIG/mayhemh.ptl 0x3B2618 / mayheml.ptl 0x3BC260
- MOTEX.BIG/mayhemh.p3o 0x9FA2C8 / mayheml.p3o 0xA02D88 /
  mayhemb.p3o 0xC6B610.
Next investigate writers of object +0x1B and the gameplay geometry loader
before enabling index 15. No arena save patch generated.

## Test probes and validation

The companion script is deliberately fixture-specific and withdrawn from normal use following the failed in-game test. Generated four
separate 128 KiB cards: Meng shared template 0x16, Tokyo shared template
0x1C, Sting control 0x27, and rename-only control retaining 0x2E.
These are **template probes**, not original-model unlocks. Costume bytes
remain untouched. Changed bytes (including checksum): 9, 14, 10, 11.
Checksum, file size, original hash and strict changed-byte whitelist
all passed. Five preexisting archive tests passed. Original card unchanged.
No emulator boot/load, actual moves, outfit rendering, or gameplay test performed.

## Follow-up: CAWALPHA retail save confirms record persistence (2026-12-17)

The user's new card (SHA-256 `36b776acd306a0a949fda4df909c748ba2b63cd1a5464679e1c7530040f2f40f`) and three in-game screenshots establish that CAW data is written to WCWOPT, despite the earlier failed edited-card gameplay test. The Edit Name screen explicitly displays CAWALPHA, Bobby Blaze move set, and Belly/Belly Suplex finisher. The appearance screen displays Bald and Sunglasses Style 6. The card contains two new records and retains TESTCAW unchanged:

| Zero-based record | Card offset | Name | +0x3C | +0x4C | +0x77 |
|---|---:|---|---:|---:|---:|
| 0 | 0x2284 | TESTCAW | 0x002E | 0 | 0 |
| 1 | 0x235C | CAWALPHA | 0x002E | 6 | 6 |
| 2 | 0x2434 | CAWALPHA | 0x002E | 0 | 0 |

The new records differ from one another at precisely two bytes, +0x4C and +0x77. The Style 6 screenshot and matching values make these strong sunglasses selector / related part parameter candidates. MIPS 0x80023D18–0x80023D20 loads +0x4C into editor state +0x28; 0x8003D634–0x8003D644 copies successive bytes from +0x70 into part parameter tables, covering +0x77. The exact dependency and permitted values beyond 0 and 6 require controlled reload testing. Preserve both bytes together in any future experiment.

The two new records account for all 82 changed payload bytes; only two additional bytes are the secondary checksum. CRC at 0x2280 changes from 0x3C64 to 0xA040 and independently recomputes correctly. The 128-byte settings section (CRC 0x9BB8), original TESTCAW record, separate WCWGAM.A section (CRC 0x4710), card directory and all unrelated bytes are identical. This is positive evidence of actual CAW persistence on disk, not proof of cold-boot selection or external edits. The earlier user's username-only gameplay observation remains unresolved; previous probe generation remains gated.

The screenshot labels +0x3C's matching 0x002E as the Bobby Blaze **move set**, not original appearance. Do not use this field alone with the shared Meng/Tokyo template keys to request their original models.
