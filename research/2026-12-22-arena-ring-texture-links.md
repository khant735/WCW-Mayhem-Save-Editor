# USA retail arena ring textures and B models — 22 December 2026

## Confirmed archive inventory

Source: [retail nested BIGF member index](../resources/disc-index/bigf_members.csv). All entries listed here are in `MOTEX.BIG`. Sizes are byte lengths, not polygon counts.

| Model | Bytes | Same-name PTL | PTL bytes | PTL entry count |
|---|---:|---|---:|---:|
| `ring.p3o` | 3,669 | `ring.ptl` | 30,980 | 4 |
| `ringhigh.p3o` | 13,893 | `ringhigh.ptl` | 30,980 | 4 |
| `ringpsx.p3o` | 15,481 | `ringpsx.ptl` | 4,676 | 1 |

Only these three ring-named P3O members occur in this retail index. The preview observations identify the first two as Mayhem-branded and the third as an older WCW-branded design incorporating turnbuckles; use of the third design in actual gameplay remains unidentified. Four standalone `tbuckle1` through `tbuckle4` P3Os and PTLs also exist (5,169 and 2,628 bytes each).

All 18 `mat0.ptl` through `mat17.ptl` packages are exactly 30,980 bytes, and have first eight bytes `040029506d617431`, identical to `ring.ptl` and `ringhigh.ptl`. The packages each have distinct SHA-256 values, including the two ring PTLs. These are not byte duplicates despite identical sizes and header prefixes. The first embedded name begins `mat1`. `ringpsx.ptl` instead begins `0100295073696465` (one entry beginning `side`). It should not automatically receive the four-entry ring override.

## Native loader: the ring texture override is real

The [previous cage investigation](2026-12-21-cage-model-trace.md) recovered the retail `FILESYS.BIG/linkinfo.pln` registry (192 12-byte records) from RAM and established these default links:

- model 176 (`ringhigh.p3o`) -> `ring.ptl`;
- model 177 (`ring.p3o`) -> `ring.ptl`;
- IDs 171–174 (four turnbuckles) -> `tbuckle1.ptl`.

This means the archive's matching basename is not necessarily the correct native texture link: `ringhigh.ptl` exists, but the registered default for `ringhigh.p3o` is `ring.ptl`.

Rechecked the private USA PSXRecomp annotated main executable (source ZIP SHA-256 `4eb46e2ab37f016c5720154dbab6dfd27b8cf07d735f5c7cc47e0f318cd5beb8`) against those previously verified addresses. This is static instruction evidence, not a new gameplay trace:

1. The arena task `0x8001CFA0` reads the arena selector byte at `0x8009C47B` (`0x8001D128`). At `0x8001D158–0x8001D180`, it dereferences global `0x80089B10` and selects a 32-bit entry by arena index, storing that pointer in `0x8008B338`; a null table sets it to zero.
2. It selects the ring ID from the two existing ring-selector tables and calls the native model loader `0x8004BDC0` at `0x8001D200`. At `0x8001D268` it clears `0x8008B338` before subsequent objects load. A second arena path at `0x8001E4B4–0x8001E510` uses the same override mechanism, selecting table offset `0x3C` (slot 15), and clears it at `0x8001E574`.
3. In `0x8004BDC0`, the record's texture count is checked at `0x8004C01C–0x8004C028`. At `0x8004C034–0x8004C048` a nonzero `0x8008B338` becomes the texture package name pointer (stored at `sp+144`), bypassing the default `linkinfo.pln` string at `0x8004C04C–0x8004C0AC`. The texture loading path consumes that pointer at `0x8004C1A8` / `0x8004C1EC`.

This directly demonstrates an arena-selected package-name override, isolated to the ring loading operation. Combined with the 18 equally sized MAT packages, it explains how the same ring geometry can receive different arena materials. The exact pointer-table strings and raw internal arena-slot ordering have not yet been recovered in this pass; do not equate existing visual MAT labels with the executable slot IDs until the table is read. The instructions also remap original slot 15 to 1 at `0x8001D114–0x8001D124`, and optionally slot 0 to 16 at `0x8001D0E0–0x8001D108` depending on a flag. Preserve these distinctions.

## Arena B components

The index has 17 arena B models. Every one has an H and L model and matching H/L PTLs, but **none** has a same-name B PTL:

| B model | Bytes |
|---|---:|
| `starcadb.p3o` | 5,137 |
| `ambashb.p3o` | 5,473 |
| `bshbeacb.p3o` | 4,265 |
| `fallbrab.p3o` | 5,217 |
| `haloweeb.p3o` | 5,329 |
| `mayhemb.p3o` | 2,009 |
| `nitrob.p3o` | 5,329 |
| `nnitrob.p3o` | 5,969 |
| `roadwilb.p3o` | 5,777 |
| `saturdab.p3o` | 5,593 |
| `slamborb.p3o` | 5,177 |
| `souledob.p3o` | 5,201 |
| `stampedb.p3o` | 5,665 |
| `suprbrwb.p3o` | 5,105 |
| `thunderb.p3o` | 4,769 |
| `uncensrb.p3o` | 4,865 |
| `ww3b.p3o` | 4,945 |

At `0x8001D57C–0x8001D660`, the arena task uses a halfword model-ID table at `0x80089B14` indexed by arena slot, either its value or value minus one depending on the detail condition. At `0x8001D698–0x8001D754`, an additional separately allocated model uses a second halfword table at `0x80089AE4` indexed by the same slot, and is skipped when the detail selector (`0x8009C478`) equals 4. It gets a separate ordering-table allocation. The two tables are promising candidates for the H/L geometry and B component respectively; the B identification remains provisional until the IDs are resolved against `linkinfo.pln`. The B suffix expansion, geometry role and texture package or texture-free status are not proved by the inventory or code alone. Do not blindly attach the H/L PTL or invent a missing B package.

## Read-only follow-up utility

[inspect_arena_links.py](../tools/inspect_arena_links.py) reports the registry B records and both selector tables plus the ring texture pointer strings, with exact USA EXE and linkinfo SHA-256 checks. Use a previously captured raw 2 MiB RAM dump (no new playthrough needed), or the extracted original retail executable and `linkinfo.pln`:

```sh
python tools/inspect_arena_links.py --ram existing_ram_dump.bin
python tools/inspect_arena_links.py --exe SLUS_009.63 --linkinfo linkinfo.pln
```

If the static executable has a null override table pointer, the RAM path may be needed. The actual previously captured raw RAM and original extracted executable are not available in this workspace; the private research ZIP contains translated code and assembly, not the originals. The script has three passing synthetic tests (record decoding, selection, bounds); a real dump is still required to verify the reported slot names and B material links. No renderer or disc changes were made in this pass.
