# Ring Size Modifier V6 — world alignment (WIP)
2027-01-01 · USA retail SLUS-00963 · GameShark only

V4 ring re-entry was user-confirmed. The supplied V5 Souled Out screenshots compare 125% and stock 100%. The project owner identified the enlarged case by the guardrails overlapping the entrance ramp. The crowd/fence overlap is visible too: Goldberg can reach a point where the stock spectator mesh intersects the displaced guardrail. This was evidence of the V5 world-alignment problem, before V6.

**Subsequent user confirmation (2027-01-01):** after the recommended 125% V6 visual test, the owner reported: "Works. The only thing I can possibly see wrong now is weapon placement." This confirms the reported setup, not every optional group or all arena/match combinations. [V7 weapon placement research](../ring-boundary-v7/README.md) addresses the remaining issue.

## Installation and restoration
Keep the working same-scale V1–V5 codes active. Begin with **Arena World Visual 125% only**, in a fresh normal singles match, with CPU interpreter if possible. Enable before arena construction. Never change sizes mid-match or load a previously constructed arena from a running-match save state. This code relies on the original V1 visual wrapper and its scale-specific epilogue; use matching percentages. V5 Fence Visual and the optional V1 Cage Visual share hooks and cannot coexist.

| Size | Arena World Visual (first test) | Stage FX (optional, experimental) | Entrance Route (optional, experimental) |
|---|---|---|---|
| 125% | [Code](GS_125_Arena_World_Visual.txt) | [Code](GS_125_Stage_FX_Experimental.txt) | [Code](GS_125_Entrance_Route_Experimental.txt) |
| 150% | [Code](GS_150_Arena_World_Visual.txt) | [Code](GS_150_Stage_FX_Experimental.txt) | [Code](GS_150_Entrance_Route_Experimental.txt) |
| 200% | [Code](GS_200_Arena_World_Visual.txt) | [Code](GS_200_Stage_FX_Experimental.txt) | [Code](GS_200_Entrance_Route_Experimental.txt) |
| 100% restore | [Restore](GS_100_Arena_World_Visual.txt) | [Restore](GS_100_Stage_FX_Experimental.txt) | [Restore](GS_100_Entrance_Route_Experimental.txt) |

150% and 200% remain diagnostic alternatives; 125% is the first in-game target. The visual core has 72 halfword writes, optional Stage FX 2 and Entrance Route 19. Restore optional FX first, then the visual core (disable modified codes before restoring), and restore the route separately if used. Full stock restoration requires V1–V5 restores also, then cold boot/reload; RAM code restoration cannot shrink already constructed meshes. No PPF. No original executable or model distributed.

## Screenshots: before V6
The unmodified and modified comparison uses the same Souled Out arena. The scale identification is based on the owner's description of the rail/ramp overlap, not camera angle or inferred character scale.

![Guardrails displaced past the edges of the ramp](evidence/souled-out-023850.webp)
*Enlarged-case symptom: ramp and entrance rail alignment mismatch.*

![Goldberg at the crowd/rail intersection](evidence/souled-out-023538.webp)
*Crowd/fence overlap and Goldberg intersecting the spectator geometry.*

![Ringside comparison](evidence/souled-out-023821.webp)
*Comparison view with space between the fence and crowd.*

![Entrance comparison](evidence/souled-out-023449.webp)
*Comparison view with rails flanking the walkway.*

## Native loader and geometry trace
V5 scales the fence but not arena.p3o, the crowd mesh. At floor level its front row is approximately ±1914 world units; the stock fence spans X -1742..1747, and V5 at 125% moves the fence to -2178..2183. Therefore the stock seating intersects that widened boundary. V6 applies exactly the same horizontal vertex arithmetic as V1/V5 to the main arena and entrance/floor models. It preserves Y and all non-coordinate bytes. These examples are original vertex extrema and calculated 125% extrema; they are not a live capture.

| Model/extent | Retail | 125% |
|---|---:|---:|
| Main crowd front row | ±1914 | -2393..2392 |
| Fence X | -1742..1747 | -2178..2183 |
| Fence Z | -1758..2909 | -2198..3636 |
| Souled Out high stage X | -2463..2463 | -3079..3078 |
| Souled Out high stage Z | 2036..4642 | 2545..5802 |
| Souled Out floor Z | -1914..4945 | -2393..6181 |

Two scene paths call the original loader 8004BDC0. The wrapper redirects only the following calls (original instruction jal 8004BDC0, word 0C012F70).

| Calls | Relevant model source |
|---|---|
| 8001D2C4, 8001E410 | Main crowd model ID 170 |
| 8001D59C, 8001D650, 8001E598 | High/low entrance selector 80089B14; alternate ID 134 |
| 8001D6EC, 8001E5F8 | Floor selector 80089AE4; alternate ID 89 |
| 8001D81C (optional only) | Stage FX table 8008D4B0, main constructor |

Wrapper at 800501C4..80050237 replaces part of a timing diagnostic (format string at 80012700). Static scan of retail EXE, GAME and FLUFF found no external direct jumps, branches, aligned pointer literals or nearby LUI+ADDIU/ORI references into the diagnostic at 800501C4..8005023F. Computed/indirect references are not ruled out. This reclaimed region is experimental; it is not the DBGMNU cave. The wrapper forwards the loader's fifth argument, preserves return/stack state, checks model ID 88..155 or 170, P3O magic 0163, vertex count 1..1024, vertex offset 52..4096, and enters the existing V1 vertex bounds/scale loop at 80048EB0. The earlier shared loop checks layout boundaries, but cannot establish allocation size for arbitrary malformed pointers. The actual live loader has not been run here. The 200% variant uses epilogue 80048EF4 rather than 80048EFC. An optional FX hook shares this wrapper; effect translations and animation are not verified.

## Entrance route: second-stage experiment
The following are distinct from local offsets, direction vectors and animation speeds. All are GAME.OVR guarded by D00B08E0 0006. The original and proposed 125% values in world units are:

| Address(es) | Stock | 125% |
|---|---:|---:|
| 800B939C, 800CE1E4 | 3901 | 4901 |
| 800C3FB4 | 3900 | 4900 |
| 800B5DEC, 800C3ED8, 800C3EEC, 800C3F7C, 800CAD6C, 800D323C, 800D324C | 4800 | 6000 |
| 800D2B1C, 800D2B2C, 800D2BFC, 800D2C0C | 7000 | 8750 |
| 800D2B44 | 4002 | 5002 |
| 800D31E4 | 2600 | 3250 |
| 800D3234, 800D3254 | 4400 | 5600 |
| 800D3278 | 3200 | 4000 |

The 400-unit separation between 4400 and 4800 is retained; near-4000 strict/inclusive offsets are retained. The 4001 comparisons at 800B9D44/800B9D7C are relative deltas; they are not patched. Vector magnitudes at 800D0450/60 and direction logic are unchanged. This is an isolated immediate-instruction test, *not* a verified entrance or backstage transition. Test the visual group alone first; only then try the route group separately.

## Boundaries and remaining work
The stock fence inner X is about ±1709..1717, versus the V5 logical clamp ±1704. At 125% those inner edges become about ±2136..2143 and the clamp ±2130; the existing margin is small. Do not arbitrarily change wrestler clearance until testing V6. V5 rectangle and hard-clamp code is unchanged. Separately loaded ring steps have not been identified; far crowd arena1..4 and stadium meshes are not proven to pass through these hooks. Camera routines 800189E4, 8001848C (clamp) and 8001B86C -> 80018D94 (projection path) remain unpatched: screenshots alone do not establish a clipping fix. Cage, rope rebound, Irish whip, diving landings, entrance height collision and stage transitions remain gameplay tests, not confirmed by these checks. No wrestler size, ring height, movement velocity or animation speed writes were added.

## Verification
[Exact retail/modified halfwords and instructions](Address_Audit.csv) · [Original model bounds](Geometry_Audit.csv) · [Offline verification log](Verification.txt)

The private Drive retail files match V5 provenance: SHA-256
- SLUS_009.63: 967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a
- GAME.OVR: 9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7
- FLUFF.OVR: d62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426
- DATA.BIG: 9bc84905477c232adce31721d3e8e173b54048aae73b32861976d847bc693816
- MOTEX.BIG: 64d7896c54cb6b1ef127b4620d503965644a65ec164986d43a9671c80af4c047

222 native-wrapper executions with stub loader over 74 candidate original assets, 48 rejected/null/header checks and 228 isolated entrance-immediate instruction checks passed. All 93 V6 halfword addresses are distinct from V1–V5; restoration is byte-exact. This proves the tested instruction and asset transformations, not rendered or playable results.

### V5 200% guard correction
The existing V5 200% fence wrapper's three early returns targeted the V1 125/150% epilogue. At 200% this skipped stack/return restoration. Corrected only the 200% halfwords at 80048F30 FFF2→FFF0, 80048F4C FFEB→FFE9, 80048F5C FFE7→FFE5. Nine offline wrapper tests passed. The already working 125% and 150% entries and the original restoration remain unchanged.

## First gameplay test
1. Souled Out, 125%, normal match with V1–V5 + V6 Arena World Visual; test rail/ramp alignment and all four crowd sides.
2. Photograph the same camera angles, then walk/run against the barricades and check whether feet intersect crowd.
3. Check ring exits/re-entry, rebounds, Irish whips, corner climb/dives, camera and arena reload.
4. Only if needed, separately test Stage FX and Entrance Route, reporting which entry was enabled. Repeat at another arena before testing 150/200 or cage.
