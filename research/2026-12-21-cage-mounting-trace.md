# Cage restoration — original mounting, ring dimensions and animation inventory
21 December 2026 — USA retail SLUS-00963.

Follow-up to [model registration](2026-12-21-cage-model-trace.md), [position](2026-12-21-cage-position-trace.md) and [scale](2026-12-21-cage-scale-trace.md).

## Runtime confirmation and interpretation

The user confirms the 150% vertical scaling probe with Y=-394 looks about right **if the cage is intended to stand on the arena floor**. This is a user-reported successful rendering test; no new 150% screenshot or cage-enabled RAM dump accompanied the report. The existing [Y=-394 screenshot](images/cage-floor-aligned-nitro-2026-12-21.webp) depicts the earlier 100% height test, not 150%.

The [original Y=0 screenshot](images/cage-rendering-nitro-2026-12-21.webp) shows a rail near apron/canvas level. An apron-mounted, open-top escape cage and a floor-mounted enclosure are competing interpretations. The cage was loaded into a stock fence object, whose original X/Y/Z are zero. Consequently Y=0 is a verified stock **fence-slot** transform, not a recovered cage-specific placement command. The original mesh may nevertheless have been authored with an apron-height lower rail.

The 150% patch is a visual experiment. Its success does not imply that the developers intended 150% scale or that a cage match/climbing system has been restored. Existing PPFs and undo files are unchanged.

## Measured stock ring and turnbuckles

Source: unmodified Nitro gameplay RAM; ring object 0x80192218, model 0x801922D8. Group descriptor +36, eight-byte vertex records (signed XYZ). Ring local translation is zero; turnbuckle translation is also zero. Independent turnbuckle object pointers reside at 0x80099FF8..0x8009A004.

| Model | Vertices | X min..max | Y min..max | Z min..max |
|---|---:|---|---|---|
| ringhigh | 153 | -950..949 | 0..394 | -949..948 |
| Turnbuckle corner 1 | 57 | 713..948 | 391..831 | -949..-712 |
| Turnbuckle corner 2 | 57 | -949..-712 | 391..831 | -948..-713 |
| Turnbuckle corner 3 | 57 | -948..-713 | 391..831 | 712..949 |
| Turnbuckle corner 4 | 57 | 712..949 | 391..831 | 713..948 |

The stock high ring has exactly four distinct Y levels: 0 (24 vertices), 197 (24), 391 (81), 394 (24). All four span the ring's full X/Z bounding rectangle. This is consistent with an apron extending 394 units from the base to its top and a canvas/top surface near Y=391..394; the exact polygon-material assignment has not been recovered. The posts begin at 391, not at ground level, and reach 831 (437 above apron top). The ring width/depth is 1,899/1,897 coordinate units.

### Rope construction (new verified evidence)

The routine 0x8001F244 creates type-6 objects (0x8001F2E4), invokes rope setup 0x8004F9E0 at 0x8001F2FC, and loops exactly 12 times (0x8001F570..578). Lookup table at 0x80089D28 contains signed words 768,736,768,736,-768,-736,-768,-736,520,648,776,12. The 12 rows of five indices at 0x80089C08 are read with a 20-byte stride. Actual start-point X/Y/Z are set at object+0xB4/B6/B8 and the remaining points are initialized from the two endpoints; the generic object origin Y=648 written at 0x8001F39C should not be mistaken for all three rope heights.

| Side | X endpoints | Z endpoints | Individual rope heights |
|---|---|---|---|
| +X | 768,768 | 736,-736 | 520,648,776 |
| +Z | 736,-736 | 768,768 | 520,648,776 |
| -X | -768,-768 | 736,-736 | 520,648,776 |
| -Z | 736,-736 | -768,-768 | 520,648,776 |

Relative to apron top Y=394, these heights are +126, +254, +382, with 128-unit separation. The straight rope centerlines are about 180–182 units inward of the apron outer edges; the turnbuckle bounding boxes extend close to the apron corners. These numbers describe the normal ring, **not** a measured gap between ring and cage.

## Cage evidence and what remains unmeasured

The stock linkinfo table contains IDs 171–174 = tbuckle4/3/2/1.p3o, 175 = cage.p3o/cage.ptl, 176 = ringhigh.p3o, 177 = ring.p3o. The original cage is therefore grouped with ring hardware rather than arena-specific scenery. The index records cage.p3o length 12,253 and prefix 63 01 01 00 01 00 78 00, consistent with a single vertex group/primitive group and 120 vertices. Cage.ptl length 9,348 begins 02 00 29 50 66 65 6e 63, consistent with two entries and first tag starting "fenc"; this does not establish the material layout or second tag.

The original model bytes are unavailable in this workspace. A clean disc is required to measure X/Z extents, the absolute Y levels, rail/post/foot geometry, polygon connectivity, and the existence or absence of a roof. The first-eight-byte signature is not unique (numbered fence assets share it). Prior stock RAM searches did not recover the exact original cage SHA-256. The screenshots show a cage close to the ring, not a measured walkable gap. The upper part is not fully established from these views.

**Leading hypothesis:** If the lowest original cage vertices are near +394 and the original cage footprint fits the apron, the unmodified Y=0 placement is more consistent with an apron-mounted cage than a floor-mounted enclosure. Its apparent low height only arises after shifting its whole original envelope downward by 394 units. A 150% Y extension after that shift can make the rendering look appropriate, but it changes the authored mesh. An apron-mounted design, a cage intended for a scripted downward move, or simply unfinished geometry are still possible. No original lowering motion or final transform was recovered. There is no basis for declaring a specific historical match type, roof, door, climb route or collision volume confirmed.

For a measured original local Y minimum m and maximum M:
- 100%, Y=0: world [m, M].
- 100%, Y=-394: world [m-394, M-394].
- 150%, Y=-394: world [m-394, M + floor((M-m)/2) - 394].
- 200%, Y=-394: world [m-394, 2M-m-394].

This explains why lowering does not itself shorten the model; it reduces the portion extending above the ring. The exact relationship to the top rope and posts will be calculated once the original m/M are recovered.

## Match rules: actual menu descriptors

FLUFF.OVR load base 0x800B08E0. The 32-bit count at 0x800E94C4 is 6 and pointer at 0x800E94C8 is 0x800E9448. This is the six-entry match-type array: SINGLES, HANDICAP, TRIANGLE, FOUR WAY DANCE, BATTLE ROYAL, TAG-TEAM. The next array at 0x800E9460 is the arena/event list, not more match types.

The count at 0x800E9548 is 5, pointer at 0x800E954C is 0x800E94EC: NONE, RAVEN'S RULES, NO DQ, WEAPONS MATCH, PIN ANYWHERE. A further descriptor references that same array at 0x800E9574. The next pointer array starts at 0x800E9500 (count-outs, not a cage rule). These are explicit menu data boundaries, stronger evidence than a string search alone. There is no shipped cage option in either of these arrays; hidden state values or an indirect/unimplemented rule remain possible. The visual loader/position/scale patches do not modify these tables or any collision, win or escape logic.

## Unused animations: what the loader actually exposes

The retail DATA.BIG index contains 67 PMC files: base, general animation, frontend/fluff, wrestler-specific, weapon and REV banks. No cage-named PMC appears. The existence of general banks means a discarded climb animation cannot be excluded by filenames.

The loader 0x800540A0 reads the 16-bit record count from +0 and layout byte +2. Zero selects a 12-byte directory entry stride (0x80054340); nonzero selects four bytes (0x80054374). Both read a model-independent record offset at +4+stride*i (0x80054168 or 0x8005437C), then halfword at record+2 pointing to its footer; the footer's first halfword is the animation ID, checked against 570 at 0x800541A0/0x800543B4. Loaded record pointers are indexed by ID at 0x800A6260; the zero-layout branch also uses an eight-byte-per-ID metadata table pointed to by 0x8008F4B8. The original loading buffer is freed at the common exit 0x80054518 onward; failure to find intact PMC files in RAM is not evidence they were unused.

| Snapshot | Non-null valid pointers in 570-slot table |
|---|---:|
| 02-Nitro.bin | 300 |
| 01-slow.bin | 315 |
| 01-Mayhem.bin | 2 |
| Union across supplied snapshots | 381 |

There are 189 slots not populated in these three snapshots, **not 189 verified unused animations**. Residency depends on wrestlers, context and load stage. No ID is yet semantically identified as a cage climb/lower/escape animation. The loader establishes a route for a complete inventory of disc IDs, followed by access/dispatch tracing and animation previews. An arena cage movement could also be a generic object transform rather than a skeletal PMC.

## Reproducible read-only next step

[Inspector](../tools/inspect_cage_geometry.py) uses the existing MODE2/2352 ISO/BIGF reader and verifies all selected model/PMC member hashes against the retail index. It prints JSON only, with cage/ring/turnbuckle bounds, horizontal bounds at each vertex Y level, original and experimental world Y ranges, animation IDs per bank and optional loaded IDs from raw RAM dumps. It does not make any patch, publish extracted game assets or identify animation semantics automatically.

    python tools/inspect_cage_geometry.py "WCW Mayhem (USA).bin" > cage-analysis.json

Optional: add one or more --ram "dump.bin" arguments before redirecting output. Return just the JSON, not the whole game image. The model bounds and PMC directory parser guards were tested with synthetic fixtures, and the same model parser reproduced all five sets of real Nitro ring/turnbuckle bounds and the three RAM table counts above. The full-disc path was not exercised against an actual retail disc in this session.

Once this report is available, compare the lowest rail and corner footprints directly with the apron and ropes; inspect primitive connectivity to distinguish mounting feet from a roof; then trace which animation IDs are queried by match simulation and what moves are present. A clean cage-enabled RAM capture at Y=0 would independently validate object position and actual geometry. The prototype assets and executable are not available here, so this note makes no prototype-specific conclusion.

## Subsequent apron-fit experiment

The user observed excessive cage overhang and proposed seating the original-height cage flush with the apron. See [the separate apron-fit probe](2026-12-21-cage-apron-fit.md), which preserves height while normalizing the X/Z envelope and seating its base at Y=394 with the stock object transform. The existing floor-mounted probes are unchanged.


**22 December follow-up:** The actual retail anim01.pmc compact directory uses a different, unnumbered footer (duration/key count/timeline). Applying the native numbered-footer ID assumption to that bank would fabricate IDs. The inspector now distinguishes numbered and unnumbered footers using extent and timeline checks, and counts the latter separately. See [PMC motion research](2026-12-22-pmc-motion-preview.md).
