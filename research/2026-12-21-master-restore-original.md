# USA retail master restore PPF
21 December 2026 — user reported the modified disc image was corrupted after repeated patch experiments.

## Use

Back up the damaged USA retail raw MODE2/2352 BIN first. Apply [Mayhem-USA-Master-Restore-Original.ppf](../patches/Mayhem-USA-Master-Restore-Original.ppf) once in PPF-O-Matic to the **backup**, not to an ISO2048, prototype or other regional image. No individual undo patch is required afterwards. Disable cheats and cold boot DuckStation instead of loading an old state.

This is a master restore for every known PPF published in this repository as of commit 2d0cdedaf383feb5d044827219a1927ba1a50a3e, including cage variants, camera debug/HUD/preset variants, DBGMNU, Secret Areas, Mayhem Arena V6, Meng, Tokyo Magnum and combined roster replacement. It restores the original data at every byte written by these patches (including the published undo variants), irrespective of their order. It is **not** a whole-image recovery from arbitrary unknown/manual edits, external patches, truncated images or unrelated corruption. It does not overwrite the user's save card or save states.

## Verified restoration

Fetched all 48 PPF files in patches/ and the two root-level arena/roster ZIPs from the pinned repository tree; extracted eight additional PPFs. Verified all 50 downloaded Git blob hashes against the tree. The resulting 56 PPFs comprise 29 forward patches and 27 undo patches. All forward and undo byte offsets are covered.

Crucially, three older camera undo patches restore some intermediate patch bytes rather than original bytes:
- Resident R2: 167 undo bytes disagree with stock.
- Resident R3: 487 disagree.
- Resident R4: 307 disagree.

Across the undo files, 945 distinct raw addresses have conflicting proposed original values. Do not simply concatenate the undo PPFs. The master resolves every executable/overlay byte from the SHA-256-verified original extracted stock files, using the retail ISO LBA table. Original data in BIGF directory records is independently reconstructed from the indexed member order, offsets, sizes and names.

| Region | Restored distinct bytes | Source |
|---|---:|---|
| SLUS_009.63 | 969 | Verified original file |
| GAME.OVR | 1,552 | Verified original file |
| FLUFF.OVR | 1 | Verified original file |
| DATA.BIG | 9 | Original BIGF directory index, agrees with published undo |
| MOTEX.BIG | 48 | Original BIGF directory index, agrees with published undo |
| Raw sector EDC/ECC | 720 | Consistent arena/roster published undo bytes |
| Total | 3,299 | All known written offsets |

The 720 EDC/ECC bytes are included wherever the older patches explicitly wrote them; all published overlapping values agree. They are not independently verified against an original raw disc because that disc is unavailable. If another patching tool recalculated additional raw-sector integrity bytes not recorded in a PPF, this master cannot guarantee those additional bytes are stock.

Parsed the resulting PPF back to the exact target map. Verified each source patch independently and mixed sequences of all forward/undo patches in both orders; applying the master returns the full union to the same original values. Coverage of the complete union also implies the order of known component writes cannot affect final restored bytes. No actual full-disc application or gameplay verification was performed.

PPF1 size: 4,535 bytes. SHA-256: 3ef3eea1ea5b719e50032b56fcef584dfbe01b8b18f61a10d6b92a23a26476a6.

[Reproducible builder](../tools/build_mayhem_master_restore.py) accepts the three original extracted executables and repository index/patch files. Prior patch files remain unmodified.

## Exact whole-image recovery / validation

If the master patch is insufficient, a byte-for-byte original reference image is necessary. [Exact disc restore generator](../tools/build_mayhem_exact_disc_restore.py) accepts the original clean USA retail BIN and damaged same-length raw BIN, compares every byte including raw sector metadata, generates only differences, then independently reads the resulting PPF and verifies that the simulated restored image's SHA-256 equals the clean image's SHA-256. It never modifies either input. Example:

    python tools/build_mayhem_exact_disc_restore.py --clean-bin "Mayhem-clean.bin" --damaged-bin "Mayhem-damaged.bin" --out Exact-Restore.ppf

This is the only way, given arbitrary unknown differences, to establish 100% equality with the supplied original image rather than only known patch ranges. If sizes differ, restore the complete original image rather than using PPF. The generator verifies the reference's original retail EXE hash, and the reference itself must be a trusted clean disc. Synthetic raw-disc tests passed (multiple differences, sector metadata changes, contiguous runs and size mismatch); the user's actual disc has not been provided.
