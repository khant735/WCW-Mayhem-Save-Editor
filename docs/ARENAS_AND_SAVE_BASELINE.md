# Arena research and first memory-card sample — 16 December 2026

## Arena scope

Unlike Backstage Assault's backstage-focused gameplay, Mayhem supports conventional wrestling rings and backstage fighting areas. The [PlayStation product listing](https://gamefaqs.gamespot.com/ps/199282-wcw-mayhem) advertises TV and PPV venues and 12 backstage areas. This is a published feature count, not a decoded PS1 asset or ID count.

Research categories to maintain separately:
- Ring geometry, ropes, posts, mat, aprons, event branding, crowds and entrance stages.
- Backstage geometry, environmental textures, collision, weapons, room/exit links and spawn positions.
- Event/venue IDs, backstage area IDs, unlock or selection conditions and associated resource paths.
- Comparison against Backstage Assault: exact matches, compatible representations, required conversions and exclusive content. Do not equate numeric IDs or infer an asset's location from its archive name.

No disc image has yet been inspected. Ring and backstage resource paths, IDs, models, textures and collision layouts are unverified.

## Read-only inspection of Mayhem.mcd

The user supplied a 131072-byte raw memory-card image. SHA-256: `03e01a89c8e9a2d3db632d96a404a1598d79f076534908fe0a1274f113f0b084`.

Following the [PS1 memory-card format](https://psx-spx.consoledev.net/dev/ps1/sio/controllersandmemorycards/memory-card-data-format/), the card has an MC header, 16 blocks of 8192 bytes, and one allocated directory entry:
- Directory frame 1 at card offset 0x0080: allocation state 0x51, declared size 0x2000, next block 0xFFFF.
- Filename: BASLUS-00963WCWOPT.
- Active block: 1, card offsets 0x2000–0x3FFF inclusive.
- Title (decoded Shift-JIS, normalized): WCW MAYHEM OPTIONS.
- Save header: SC, icon flag 0x13 (three frames), block count 1.
- Header and all 15 directory frame XOR checks pass. Other 14 directory entries have state 0xA0 (free); do not mistake residual bytes in those blocks for active files.

| Save-relative offset | Card-relative offset | Observation |
| --- | --- | --- |
| 0x0000 | 0x2000 | SC save header and title |
| 0x0060 | 0x2060 | Standard PS1 16-colour icon palette |
| 0x0080–0x01FF | 0x2080–0x21FF | Three 128-byte icon frames |
| 0x0200 | 0x2200 | Candidate game-specific options record |
| 0x0204–0x0207 | 0x2204–0x2207 | Four consecutive values of 6; possible volume values, unverified |
| 0x0280 | 0x2280 | Second nonzero record; meaning unverified |
| 0x0300–0x17FF | 0x2300–0x37FF | All zero in sample |
| 0x1800–0x1FFF | 0x3800–0x3FFF | Nonzero trailing area; preserve, meaning unknown |

Blocks 2–7 match blocks 10–15 byte-for-byte, and free block 8 starts with MC. This unusual residual pattern is not evidence of additional active saves. No repair or cleanup was attempted.

The directory checksums are not game payload checksums. Neither candidate option fields nor Quest, CAW, arena unlock flags or game integrity algorithms are verified. Preserve every byte of the original card, including unused blocks and trailing areas.

Next save research: retain this baseline and compare snapshots with one changed setting at a time (music, speech, sound effects, crowd), then obtain a Quest save and a CAW save. Map separate file IDs, exact offsets, valid value ranges and checksums, confirm persistence after game reload before enabling editor writes.

No raw card, game assets or icon pixels are published.
