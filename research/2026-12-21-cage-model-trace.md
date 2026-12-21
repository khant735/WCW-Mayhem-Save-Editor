# USA PS1 cage model investigation — 21 December 2026

## Result and scope

Retail has a registered cage model, not just two orphaned archive members. Model ID 175 (0xAF) resolves to cage.p3o + cage.ptl. Its position next to four turnbuckles and two ring models supports a ring-cage interpretation. A shipped, selectable cage match has **not** been established. The retail model is not proved unused in every context. An experimental fence-slot substitution is provided below; it is not a restored cage match.

Inputs: the existing retail disc index, the three original extracted retail executables, the prior PSXRecomp annotated MIPS archive, and five available emulator RAM dumps (Mayhem, Nitro, slow, secret-area disabled and working). No original full retail BIN, prototype PSX.EXE, prototype FILESYS.BIG, prototype MOTEX.BIG or prototype overlays were available in this session. The remembered prototype roster ID audit is not evidence that the prototype cage is identical. No prototype patch is made.

Retail source identities (SHA-256):
- SLUS_009.63: 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR: 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR: d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426
- PSXRecomp analysis ZIP: 4eb46e2ab37f016c5720154dbab6dfd27b8cf07d735f5c7cc47e0f318cd5beb8

Source indexes: [bigf_members.csv](../resources/disc-index/bigf_members.csv), [root_verified.csv](../resources/disc-index/root_verified.csv), [PSXRecomp research](../docs/PSXRECOMP_USA.md).

## 1. Registered model and textures

The 6,550-byte linkinfo.pln is present intact at RAM 0x801154A8 in the examined dumps; its SHA-256 ff0af581e0bfb67b2fa562b7a54a8dd7140d5306d3757ca46000154a0048f492 exactly matches the retail disc index. Global 0x800A4DA0 points to it in the Mayhem and Nitro dumps. The zero-based 192-record table has 12-byte entries: model string offset, texture count/flag, texture string offset. The original record at file/table offset 0x834 (175 x 12) is (0x1833, 1, 0x183C). The two strings resolve to cage.p3o and cage.ptl. This is independently recovered from RAM, not an inference from similar filenames.

| ID | Model | Linked texture |
|---:|---|---|
| 139 / 0x8B | fencehi.p3o | fence.ptl |
| 140 / 0x8C | fence.p3o | fence.ptl |
| 170 / 0xAA | arena.p3o | arena.ptl |
| 171–174 / 0xAB–AE | tbuckle4,3,2,1.p3o | tbuckle1.ptl |
| 175 / 0xAF | cage.p3o | cage.ptl |
| 176 / 0xB0 | ringhigh.p3o | ring.ptl |
| 177 / 0xB1 | ring.p3o | ring.ptl |

Numbered fence1–6 P3O files are not in these 192 model records. They should not be mistaken for the registered main fence models or cage. The retail index records the following separate cage members:

| Member | MOTEX.BIG-relative offset (decimal) | Bytes | SHA-256 |
|---|---:|---:|---|
| cage.p3o | 8261160 | 12253 | 3539a490f8e88b4bd508e73a168f61956dd9f376a7ec0fca59ca3b1c5bc3e877 |
| cage.ptl | 1249664 | 9348 | 8b1c930ae688c464d5af87cb271a385e594d173a4aefa223b467d3a60ededae6 |

The PTL header starts 02 00 29 50, indicating two entries by the established PTL parser. The original payloads were not independently recovered. Scanning the five dumps for the cage members' indexed eight-byte prefixes and full SHA-256 produced no matches (the filenames do occur). This only establishes that intact raw cage data was not found in those snapshots; assets could be transformed, partially loaded or freed.

## 2. Actual model-loader references

Main executable:
- 0x8004BD80 opens filesys.big, calls 0x80073AF8 with linkinfo.pln and stores its result at 0x800A4DA0 (0x8004BDB0).
- 0x8004BDC0 accepts a model ID in a1, multiplies it by 12 at 0x8004BDD4–0x8004BDE0, adds the global base and resolves the model string at 0x8004BE14–0x8004BE20.
- It opens motex.big (0x8004BE50 etc.); at 0x8004C01C checks the record's second word, and at 0x8004C064 and 0x8004C088 obtains the texture string offset. The loop at 0x8004C830 compares the texture-entry counter against that second word. The loader result is attached to an object by 0x80044758 (object+0x10).

An aligned raw-word scan of the stock images found 15 direct calls to 0x8004BDC0 in the main executable, two in GAME.OVR (0x800B1684, 0x800B2160) and one in FLUFF.OVR (0x800CD330). Addresses in the overlays are relative to their shared load base 0x800B08E0 and are not interchangeable. None of these direct call sites supplies a verified constant 0xAF in a1. Indirect calls and dynamically computed IDs are not excluded.

Important false positive: the only two raw ADDI/ADDIU/ORI instructions with immediate 0xAF in the main executable are 0x80015EBC and 0x80034230; no such immediate was found in either overlay. The first is an offset added to a byte in a separate event selection path; the second passes event 175 to 0x80084F98 through a stack descriptor, not to the model loader. Its caller at 0x8003B088 is in the 0x80039FB0 state machine. The event lookup (0x80084D2C → 0x80084CA4 → 0x80084C80) searches banks rooted at 0x800B08C8. In the Nitro dump that pointer is 0x801BF158, and event 175 exists at RAM 0x801C1930 (bank entry 133 of 173). This positively identifies a separate event-ID namespace; do not patch this literal to enable a cage. The precise event semantics remain unknown.

## 3. Arena assembly and the candidate visual probe

The arena task at 0x8001CFA0 references the diagnostic string identifying the arena task at 0x8001037C. It assembles separate objects rather than a single welded arena model. The stock ring selectors at RAM 0x80089B88/0x80089B90 are IDs 177/176; the four turnbuckles at 0x80089B80–86 are IDs 171–174.

At 0x8001D90C–0x8001D9D4, the task creates one additional object, sets RGB arguments to 64, and reads the fence selector depending on the byte at 0x8009C478:
- If that byte is below 3: 0x8001D974 reads ID 139 from 0x80089B98 (fencehi.p3o).
- Otherwise: 0x8001D968 reads ID 140 from 0x80089B78 (fence.p3o).
- Both paths join at 0x8001D980, call the actual model loader and attach the result at 0x8001D98C. The loop runs once. Independent ring and four-turnbuckle loads are left alone.

The meaning of the selector byte itself is not yet proven; high/low interpretation is based on the filenames and branching. The previous values are independently confirmed in the stock EXE and both Mayhem and Nitro RAM captures.

This makes the fence slot a useful first **visual** test of the original cage geometry (replacing the ringside barrier, not adding an object in a new slot). Cage scale, position, UVs, transparency and fit around the ring are unverified. The cage may replace the crowd barrier, appear at the wrong scale or position, fail to draw or crash due to assumptions in the loader. This is deliberately smaller than inserting a new arena-object allocation or altering match rules.

## 4. Match rules and collision

Retail FLUFF strings include SINGLES, HANDICAP, TRIANGLE, FOUR WAY DANCE, BATTLE ROYAL and TAG-TEAM; special rules include PIN ANYWHERE, WEAPONS MATCH, NO DQ and RAVEN'S RULES. MATCH TYPE and MATCH RULES are separate. Count-outs, submissions, rope breaks, run-ins and secret areas are separate options. No printable case-insensitive cage, fence, climb or escape string was found in any of the three stock executables. String absence does not exclude an unnamed, disabled or table-driven mode.

No cage-specific collision mesh, climb transition, escape trigger, cage-dependent AI or win-condition code has been verified. The fence selector substitution changes only the model lookup. It does not change wrestler collision, ring-out handling, rope breaks, pinfall/submission logic or victory conditions. In particular, 0x8004D54C is not treated as a cage physics entry merely because it handles model-associated data. Match collision requires a separate runtime trace of player movement into the visually identified boundary, the object/collision code that accepts or rejects movement and the outcome transition. A visible cage alone would not establish those mechanics.

## 5. Experimental PPF pair (USA retail only)

- [Mayhem-USA-Cage-Fence-Visual-Probe.ppf](../patches/Mayhem-USA-Cage-Fence-Visual-Probe.ppf)
- [Mayhem-USA-Cage-Fence-Visual-Probe-Undo.ppf](../patches/Mayhem-USA-Cage-Fence-Visual-Probe-Undo.ppf)

Each is 68 bytes, PPF1 data-only for MODE2/2352. The retail ISO index places SLUS_009.63 at LBA 112332; its PS-X EXE loading address is 0x80010000, with a 0x800-byte header. File offset = RAM address - 0x8000F800. Raw offset = (112332 + file_offset // 2048) x 2352 + 24 + file_offset % 2048.

| RAM | EXE offset | Raw BIN offset | Original → probe |
|---|---|---|---|
| 0x80089B78 | 0x7A378 | 0x0FC83790 | 8C → AF |
| 0x80089B98 | 0x7A398 | 0x0FC837B0 | 8B → AF |

Both changes are in LBA 112576. The patches contain only those two one-byte records, no original game models or code. The undo restores the exact original selector bytes. The clean retail EXE, not the unavailable full BIN, was independently hash-verified. Forward and undo were applied to the EXE in software and to a sparse synthetic raw-disc image containing the real EXE: exactly two bytes differ, undo restores the complete original EXE, and repeating the forward patch is idempotent. Actual retail BIN sector integrity, emulator/gameplay viability and cage placement are untested. The pair does not recalculate sector EDC/ECC; use an emulator and a backed-up copy, not physical media.

SHA-256:
- Forward: 47d6c75bae72d9ae0dc2e76b68e72c3ffc69f78ae2cc01fd43b7b4bb894ca959
- Undo: 8b8b7d8996e67c80503e2717837796867bd7195f00a1376e8215308bc2d35c63

Before applying with PPF-O-Matic to a clean USA BIN, use the [builder](../tools/build_cage_visual_probe.py) to verify the executable and actual sector layout:

    python tools/build_cage_visual_probe.py --bin "WCW Mayhem (USA).bin" --out cage-test

The builder also accepts --exe SLUS_009.63 to reproduce the distributed pair from verified extracted bytes. It rejects mismatching EXE hashes. It does not modify the input.

Suggested first test: cold boot, singles match at Monday Nitro, inspect ring, ringside barrier and camera angles; verify two-player movement and count-outs, and note whether the original fence is missing. Do not use an old save state. A reversible RAM-only equivalent before arena initialization is the pair of 16-bit writes 80089B78 00AF / 80089B98 00AF. Disable those codes and cold reboot to undo RAM-only testing. If using the PPF, apply its undo on the same image and cold reboot. No completed runtime test is claimed.

For the prototype, extract the original FILESYS.BIG/linkinfo.pln, MOTEX.BIG, PSX.EXE, FLUFF.OVR and GAME.OVR from that revision, compare the cage hashes and link records, locate the model loader by its 12-byte stride and archive strings, then identify the corresponding fence selector table and independently verify its original bytes. Do not apply the USA retail PPF or assume the same offsets.

## Follow-up — user reports the first GameShark probe does not work

The user reported that the two retail selector writes did not work. The observed failure is recorded; whether there was no graphical change, a missing fence, or a crash is not yet known. Do not describe the original PPF or RAM probe as a successful restoration.

A fresh analysis of the existing **unmodified** RAM captures confirms actual fence scene objects. The object allocator at 0x800440F8 appends to a pointer array rooted at 0x800A2584; in the three gameplay captures it points to 0x80116E50. The object model pointer at +0x10, type byte at +0x1E, RGB at +0x31..33, and ordering-table pointer at +0x14 give the following baseline. Model headers match the distinctive stock indexed prefixes; raw-file hashes need not match after relocation/texture processing.

| Capture | Object | Model pointer | P3O header | Type | RGB |
|---|---|---|---|---:|---|
| Nitro | 0x801A62F0 | 0x801A63B0 | 6301010001005601 | 1 | 64,64,64 |
| Mayhem | 0x8015C7D8 | 0x8015C898 | 630101000100BA00 | 1 | 64,64,64 |
| Slow | 0x801C6AA0 | 0x801C6B60 | 630101000100BA00 | 1 | 64,64,64 |

The first matches fencehi.p3o; the other two match fence.p3o. All three share ordering-table pointer 0x800A1A38 with the ring (corrected in the positioning follow-up; this is not a transform). Stock table values 0x8C and 0x8B were present in all three; the byte at 0x8009C478 was 2, 2, 4 respectively. In particular, Mayhem has the low-detail fence despite selector 2: the selector alone cannot identify all arena paths.

A second arena task at 0x8001E358 (registered by 0x80013CB4–0x80013CC4) unconditionally reads 0x80089B78 at 0x8001E6D4 and calls the model loader at 0x8001E6E4. The main 0x8001CFA0 task is registered at 0x80014340–0x80014360. Both paths were covered by the original table writes, so the new finding does not by itself explain the failure.

For a **diagnostic only**, replace each of the three fence model-ID loads with a direct immediate load of 175 (MIPS instruction 0x240500AF), bypassing the selector tables. Stock instructions were verified against the original executable and all three existing RAM captures:

| Instruction address | Stock word | Diagnostic word |
|---|---|---|
| 0x8001D968 | 0x86450000 | 0x240500AF |
| 0x8001D974 | 0x86650000 | 0x240500AF |
| 0x8001E6D4 | 0x86250000 | 0x240500AF |

GameShark 16-bit writes (USA retail only; disable earlier probe, enable before entering a fresh match):

```
8001D968 00AF
8001D96A 2405
8001D974 00AF
8001D976 2405
8001E6D4 00AF
8001E6D6 2405
```

This is logically equivalent at the call boundary if the original table writes took effect. It is NOT a verified fix. Emulator code cache/cheat activation timing can matter. Cold reboot with cheats disabled to restore stock RAM. No new PPF release until runtime evidence is available.

Next diagnostic: acquire a fresh RAM dump from the failed experiment (with cheats still enabled). Read the selector words and the three instruction words; enumerate the model objects as above and compare the fence header or the cage's 6301010001007800 candidate header. The latter is not unique to cage, so corroborate it with the loader call's a1=0xAF or internal names. If using an emulator debugger, break at the actual call 0x8001D980 or 0x8001E6E4 and check a1, then inspect the return v0 and object+0x10 after attachment. If the original fence is still loaded, determine whether the cheat was applied before the load. If a cage model was loaded but unseen, investigate material/visibility and geometry placement separately rather than changing unrelated match rules. No cage-specific mechanic has been established.

## DuckStation-specific follow-up

The user reports the split-word GameShark instruction probe does not work properly in DuckStation. The cause is not yet verified. Current [DuckStation cheat format](https://github.com/duckstation/chtdb/blob/master/cheat-format.md) supports a full 32-bit constant write (90) and guarded full-word replacement with restore (AA). To eliminate split writes, the same three instructions can be expressed as:

```
9001D968 240500AF
9001D974 240500AF
9001E6D4 240500AF
```

Use a clean retail USA SLUS-00963 boot, disable earlier cage probes, enable before selecting a fresh match; do not load an already running match/save state. Try CPU Interpreter instead of Recompiler as a diagnostic (not a proven remedy). For recent versions supporting AA, [guarded DuckStation cheat file](../patches/Mayhem-USA-Cage-Direct-Loader-Probe.cht) changes whole words only when the original word matches; AA restores on disable when the replacement still matches. Its records were verified against the extracted stock executable, not executed in DuckStation. Earlier versions may not support the extended code types.

To eliminate runtime cheat timing or code-cache issues as a variable, there is now a **standalone alternative direct-loader PPF pair**, not an update to be stacked on the earlier fence-table probe:

- [Mayhem-USA-Cage-Direct-Loader-Probe.ppf](../patches/Mayhem-USA-Cage-Direct-Loader-Probe.ppf)
- [Mayhem-USA-Cage-Direct-Loader-Probe-Undo.ppf](../patches/Mayhem-USA-Cage-Direct-Loader-Probe-Undo.ppf)

These are 83-byte data-only PPF1 files for the original MODE2/2352 USA BIN. They replace the three original instruction words with 0x240500AF at raw offsets 0x0FC07500, 0x0FC0750C and 0x0FC0839C. The original retail EXE hash/words, exact forward result, idempotency and full-EXE undo were verified. Neither the full original BIN nor emulator execution was available; EDC/ECC is not recalculated, cage visibility was unconfirmed at this stage; see the subsequent user-confirmed rendering screenshot below. The [builder](../tools/build_cage_direct_probe.py) accepts --bin or --exe and --out, verifies the clean revision and generates both files.

Forward SHA-256: 01e111e966fc8e32534899c927150b9f9c9095751de04743220e6db186deff60. Undo: b7278396f2aa811c6811bf972df56a6f943371de8765d6c3d2eb6f852655eedb.

If the visual result is unchanged with the direct-loader PPF, the next evidence needed is a fresh RAM dump with the probe in effect, plus whether the stock fence disappears, remains present, or the game crashes. Do not infer a missing cage mechanic solely from cheat incompatibility.

## Follow-up — original cage successfully rendered; height test

The user supplied a Nitro screenshot showing the steel cage around the ring, but reported the cage is not lowered properly. See the [vertical positioning trace, screenshot, two reversible height add-ons and limitations](2026-12-21-cage-position-trace.md). The original direct-loader patch and its undo are preserved unchanged. Rendering is confirmed by the screenshot; cage match rules and the appropriate final height remain unverified.
