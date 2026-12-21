# Cage restoration — vertical positioning, USA PS1 retail
21 December 2026 — follow-up to [model and loader trace](2026-12-21-cage-model-trace.md).

## Runtime evidence

![User's Nitro screenshot: original steel cage rendered around the ring, with its lower rail at the canvas and Sting standing outside.](images/cage-rendering-nitro-2026-12-21.webp)

User-supplied screenshot (03:24:22): Nitro, Sting vs Goldberg. The original mesh and its chain-link material are visibly rendered around the ring. The bottom rail lies approximately at apron-top/canvas level rather than at the surrounding floor; the user reports that the cage is not lowered properly. The screenshot does not establish which loading method was active. It proves rendering, not cage collision, escape mechanics, or the intended final height. A canvas-level rail may in fact have been an intentional design; moving it to floor level is an experiment, not a confirmed restoration of a shipped setting.

The raw cage P3O/PTL payloads are still unavailable in the current extracted files. Exact cage bounds, pivot and texture mapping cannot be measured from the screenshot alone. No original mesh bytes were changed or included in this patch.

## Verified independent object transform

Stock EXE SHA-256: 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a. The original model is loaded in a type-1 object. The Nitro, Mayhem and slow gameplay RAM dumps contain the stock fence objects at 0x801A62F0, 0x8015C7D8 and 0x801C6AA0 with X/Y/Z all zero.

| Object offset | Verified meaning |
|---|---|
| +0x00 / +0x02 / +0x04 | 16-bit X/Y/Z position |
| +0x08 | Rotation data returned by 0x800447DC |
| +0x10 | Attached model pointer (setter 0x80044758) |
| +0x14 | Rendering ordering-table pointer (setter 0x80044750), NOT a transform |
| +0x1E | Object type (1 for this fence slot) |

0x800446B8 copies three halfwords from its input vector to object+0/+2/+4. 0x800447D4 returns the object address. Type 1 dispatch is entry 1 of the jump table at 0x800122B0, resolving to 0x80044040; 0x80044068 calls 0x80044C50 and 0x80044070 calls 0x80045BEC. 0x80044D24 reads object+2, subtracts camera+0x26 at 0x80044D30, and stores the difference in the temporary vector. That vector is transformed by the GTE (0x80044DA0–0x80044DC4). 0x80044E9C–0x80044EA4 composes the matrix used by the type-1 renderer; 0x80045CAC–0x80045D18 loads that matrix and projects the model group's vertices. This makes the object's +2 halfword a directly supported candidate for independent vertical placement.

Correction to the earlier research: the shared pointer 0x800A1A38 is not a shared position transform. The primary arena allocates the ordering structure via 0x80041CF8; 0x80041F78 resets its lists, and 0x80042014 / 0x80042100 link GPU packets. Do not modify that shared pointer or its contents to position a cage.

## Geometry and direction

In the unmodified Nitro RAM dump, the type-1 ring object is 0x80192218 (model pointer 0x801922D8, flags +0x1F=3); the fence object is 0x801A62F0. Four independently allocated turnbuckles are referenced by 0x80099FF8..0x8009A004. The ring and turnbuckle positions are zero. Their existing vertex records therefore give useful relative world-space evidence.

The loaded model's group count is the halfword at +2. Group descriptors begin at +36, each 12 bytes. For the first group, the first two words are vertex count and model-relative vertex offset; vertices are 8-byte records containing three signed 16-bit coordinates and a fourth halfword. This layout agrees with the type-1 render path.

| Nitro stock model | Vertices | X extent | Y extent | Z extent |
|---|---:|---|---|---|
| Ring | 153 | -950..949 | 0..394 | -949..948 |
| Fence | 342 | -1742..1747 | 1..290 | -1758..2909 |
| Turnbuckle (one of four) | 57 | 713..948 | 391..831 | -949..-712 |

All four turnbuckles have Y=391..831; their feet sit well above the ring's Y=0 lower bound, at the canvas height near 394. The stock fence starts at Y=1. Positive Y is therefore up in this world coordinate system. A Y of -394 is approximately one full apron height down, while -128 is a conservative intermediate step. Neither is a measurement of the cage itself.

## Add-on positioning test

Keep the existing cage-loading patch/cheat that rendered the cage. The new add-on changes four other instruction words, does not change any existing patch, does not change other model IDs, and has no code cave. It sets only the fence-slot object's Y during creation. Do not use it by itself on a stock game unless deliberately testing the stock fence position.

| Site | Stock | Replacement |
|---|---|---|
| 0x8001D994 | 26730002 (advance unused high fence selector) | 2408xxxx (addiu t0,zero,Y) |
| 0x8001D998 | 26520002 (advance unused low fence selector) | A4880002 (sh t0,2(a0)) |
| 0x8001E718 | 26310002 (advance unused fence selector in call delay slot) | 2408xxxx |
| 0x8001E71C | 8E040000 (reload already-live a0) | A4880002 |

For Y=-128, xxxx=FF80; for Y=-394, xxxx=FE76. In the main arena branch s1 is zero at entry and incremented at 0x8001D9AC; the branch at 0x8001D9D0 is not taken after that single iteration. s2 is reinitialized at 0x8001D9EC; s3 is not used before being reinitialized at 0x8001DE78. The leaf at 0x80044758 stores the attached model pointer and leaves a0 unchanged. In the alternate branch s2 starts at zero (0x8001E62C), increments at 0x8001E738 and exits at 0x8001E73C; s1 is reinitialized at 0x8001E750. The leaf at 0x80044750 stores a1 to object+0x14 and preserves a0 and t0, so the store after return is safe. The original delay-slot and loop control behavior otherwise remains unchanged.

- [Y=-128 add-on PPF](../patches/Mayhem-USA-Cage-Position-Y-128.ppf)
- [Y=-394 add-on PPF](../patches/Mayhem-USA-Cage-Position-Y-394.ppf)
- [Undo either height test](../patches/Mayhem-USA-Cage-Position-Undo.ppf)
- [Reproducible builder](../tools/build_cage_position_probe.py)

Use PPF-O-Matic on a backed-up USA retail MODE2/2352 BIN that already has the working direct-loader patch (or use the proven RAM loader code separately). Try Y=-128 first, cold boot the game and select a fresh Nitro singles match. If it needs a larger adjustment, apply the undo followed by Y=-394 and cold boot again. No old save states. The height undo restores only these four original words, leaving the direct-loader probe intact. Its original forward and undo PPFs remain available unchanged. Do not apply the height test to prototype or other regional images.

The builder validates the original executable SHA and all four original instruction words; it generates PPF1 records from the retail disc mapping. For both offsets, forward bytes were compared against a directly constructed expected full EXE, exact undo/idempotency verified against both the stock EXE and the separately patched direct-loader EXE. The test PPFs are 92 bytes each. Full BIN EDC/ECC are not recalculated; the actual retail disc and gameplay were not independently tested. Custom signed offsets can be generated with --y after verifying a clean EXE or disc:

    python tools/build_cage_position_probe.py --bin "WCW Mayhem (USA).bin" --out cage-height --y -200

## Original lowering routine and match behavior

No cage-specific lowering task has been established. The transform setter is generic, and the shipped arena fence object remains at zero in all three unmodified captures. The relevant construction path uses the model selector, initializes type/RGB/ordering, and then constructs four separate turnbuckle objects; it contains no explicit cage lowering call. The original loader table and call-site audit did not identify a cage-specific caller. This is not proof that a discarded or table-driven lowering routine never existed: the prototype and actual cage payload are not available, and indirect task dispatch remains unresolved. Do not relabel generic Y motion, event ID 175, or unrelated collision functions as cage movement.

The positioning test does not restore a cage match rule or script. Sting being outside the cage in the screenshot is consistent with normal match behavior; it does not independently test whether a cage blocks movement. Next: capture a fresh cage-enabled RAM dump, read its model pointer, group coordinates and object Y after initialization and during play, compare screenshots at zero, -128 and -394 from the same camera, and separately investigate collision and possible runtime position updates before implementing any animation.

## User-confirmed floor alignment — 03:41:09

The user tested Y=-394 and confirmed that the cage is flat to the arena floor. The top rail now appears too low for a conventional steel cage. See the [screenshot, scale research and reversible 150%/200% height tests](2026-12-21-cage-scale-trace.md). The successful loader/position PPFs are unchanged; the scale variants are untested in DuckStation.
