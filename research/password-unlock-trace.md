# USA password and unlock research — 2026-12-16

Source: original WCW Mayhem USA disc, SLUS_009.63, FLUFF.OVR at LBA 112808. Extracted Mode 2 Form 1 user data (2048 bytes at sector offset 24). Overlay base 0x800B08E0, corroborated by internal absolute pointers.

## Password tables

Two parallel arrays of ten little-endian 32-bit pointers begin at overlay offsets 0x37664 and 0x3768C (RAM 0x800E7F44 and 0x800E7F6C). The matching indices establish the following static password/message associations, in table order. Runtime effects are not yet tested.

| Index | Password | String offset | Associated message |
|---|---|---|---|
| 0 | CBCKRMS | 0x2DE4 | SPECIAL AREA SELECT ENABLED |
| 1 | PLYHDNGYS | 0x2DD8 | HIDDEN WRESTLERS UNLOCKED |
| 2 | CHT4DBST | 0x2DCC | QUEST CHEAT ENABLED |
| 3 | DPLGNGRS | 0x2DC0 | DOPPLEGANGER SELECT ENABLED |
| 4 | PLYNTRCLSC | 0x2DB4 | CLASSIC NITRO SETTING |
| 5 | PRNTMMNTM | 0x2DA8 | MOMENTUM PRINT ENABLED |
| 6 | PRNTSTMN | 0x2D9C | STAMINA PRINT ENABLED |
| 7 | MKSPRCWS | 0x2D90 | BIONIC CREATED WRESTLERS |
| 8 | NGGDYNLN | 0x2D84 | TESTCASE1 UNLOCKED |
| 9 | MSKDLTLRY | 0x2D78 | MASKED LITTLE REY ENABLED |

The word immediately preceding the password array at 0x37660 is 10; its role is not yet verified. The character data following the message array begins at 0x376B4.

## Menu and progression evidence

- 0x105C: PAY-PER-VIEW PASSWORD; pointer at 0x34E14.
- 0x1E44: password entry controls, including case toggle, insert, delete and repeat last character.
- 0x31E0: ppvpass.tim; 0x31F4: INVALID PASSWORD ENTRY.
- 0x3230: GET THE LATEST PASSWORDS AT; EA and WCW website strings follow.
- 0x2F58–0x2FD9: congratulations for playing in all backstage areas, unlock Chris "Lionheart" Jericho, and prompt to save to memory card.
- 0x5570–0x560C: Easy, Medium, Hard and Quest for the Best hidden-wrestler unlock hints.

## Next trace

Locate generated C/MIPS references to 0x800E7F44 and 0x800E7F6C, identify comparison and dispatch routines, trace each state write, distinguish persistent unlocks from session-only cheats, and separately investigate encoded PPV event passwords. The ten plaintext codes do not establish the full PPV password algorithm. No generated C archive was inspected in this pass; evidence is direct binary extraction. No save offsets or runtime effects are claimed yet.

## Gameplay observations and password meanings (2026-12-16)

The mapping in the first table is taken from the original binary string/pointer tables. The *behaviours below* are user-reported observations of the game and should not be confused with independently verified execution traces. The companion [static MIPS password dispatch trace](password-dispatch-mips.md) records the candidate handlers and memory writes.

| Password | User-facing description / observation | Original on-screen message | Evidence status |
|---|---|---|---|
| `CBCKRMS` | Enables backstage-area selection (often described as unlocking all backstage rooms); `Match Setup → Match Options` is the expected place to inspect it. | `SPECIAL AREA SELECT ENABLED` | Original string + user gameplay discussion; full room availability and persistence not verified |
| `PLYHDNGYS` | Unlock hidden wrestlers. | `HIDDEN WRESTLERS UNLOCKED` | Original string; exact roster list and saved flags pending |
| `CHT4DBST` | **Quest for the Best cheat** (not a general button-sequence cheat). | `QUEST CHEAT ENABLED` | Original string + user clarification; effect on progression remains to be traced |
| `DPLGNGRS` | Enable doppelganger wrestler selection. | `DOPPLEGANGER SELECT ENABLED` | Original string; exact limits pending |
| `PLYNTRCLSC` | With cheat active, **MONDAY NITRO** apparently automatically changes to **CLASSIC NITRO** in the Event selection. | `CLASSIC NITRO SETTING` | Original string + user observation; whether event ID or assets change pending |
| `PRNTMMNTM` | Enable momentum debug output. | `MOMENTUM PRINT ENABLED` | Original string |
| `PRNTSTMN` | Enable stamina debug output. | `STAMINA PRINT ENABLED` | Original string |
| `MKSPRCWS` | Enable bionic created wrestlers (CAWs). | `BIONIC CREATED WRESTLERS` | Original string; gameplay modifiers pending |
| `NGGDYNLN` | **Unlock Jobbers & Developer Characters**; menu screenshots show unusual replacement bodies in existing wrestler slots. | `TESTCASE1 UNLOCKED` | Original string + user screenshots/clarification; internal character/model IDs pending |
| `MSKDLTLRY` | Automatically changes **Rey Mysterio Jr.** from his default unmasked appearance to a masked appearance. | `MASKED LITTLE REY ENABLED` | Original string + user observation; model/texture selector pending |

### Developer-character screenshot observations

Screenshots shared in the research conversation showed unusual character appearances under existing biographies. The visible selection-screen statistics continued to belong to the regular roster slots, which suggests (but does not establish) a model/appearance override rather than independent biography records:

- **Wrath** slot: child in a grey jumper and jeans; selection-screen biography still displayed Wrath's name/finisher.
- **Alex Wright** slot: man wearing glasses and a cap with a collared shirt.
- **Kidman** slot: man wearing glasses and a skull-print shirt.
- **Stevie Ray** slot: child wearing a red shirt and denim overalls.

The screenshots were not uploaded to the repository as part of this documentation update. Verify the replacement model IDs, mesh/texture resources, whether the slots share movesets, and whether there are further hidden developer/test models. Avoid labeling these images as confirmed developer identities.

### Main Event, Event selections, and backstage areas

The user observed that **Main Event → Arena → Event** offers event branding and that individual Mayhem arenas appear to lead to a backstage area through the main-ring entrance, **not through an interconnected series of backstage-room doors**. A working hypothesis is that the selected Event or arena preset determines a default backstage map and `CBCKRMS` enables a manual override. The event-to-room relationship has **not been proven** from event/room tables.

The current **15 reported Event names** (preserving on-screen spelling, not claiming these are internal IDs or their actual order) are:

```text
STARRCADE
THURSDAY THUNDER
SOULED OUT
SUPERBRAWL
UNCENSORED
SPRING STAMPEDE
SLAMBOREE
GRT AMERICAN BASH
BASH AT THE BEACH
ROAD WILD
FALL BRAWL
HALLOWEEN HAVOC
WORLD WAR III
MONDAY NITRO
SATURDAY NIGHT
```

`CLASSIC NITRO` is an observed **cheat-driven replacement/variant of MONDAY NITRO**, not established as an additional independent event slot. The reported 13 backstage environments and 15 event selections do **not** establish a one-to-one mapping. Determine exact default backstage assignments, arena/event IDs, and which flags record visits towards the Chris Jericho backstage-area unlock.

### Cross-game CAW attire leads: Mayhem ↔ Backstage Assault

User observations regarding potentially shared or recreated attire in **WCW Backstage Assault**'s Create-A-Wrestler clothing resources:

- **Stevie Ray:** CAW parts resembling a possible alternative **black-and-white nWo costume**, with **`SLAP JACK` on the pants** and **`nWo` lettering down a trouser leg**. Compare directly with Stevie Ray's WCW Mayhem appearance and period attire. This is a visual/asset-identification lead, **not confirmation** of a complete unused Stevie Ray costume, nor evidence that Mayhem and Backstage Assault share identical model files.
- **Juventud Guerrera:** user identifies **`THE JUICE` pants** among the Backstage Assault CAW options. Check corresponding pants texture/mesh, wording, and palette against Mayhem's Juventud attire. Do not assume that a standalone finished wrestler slot or full costume exists.

Next cross-game work: locate the relevant CAW part entries in Backstage Assault's `CAW_DATA.BIG`, `CAW_PSX.BIG`, and `COSTUMES.BIG`; extract the actual texture pages/palettes and part IDs; compare UV/atlas layouts and model geometry with Mayhem's resources; and record screenshot/asset evidence before declaring shared provenance. A code search for `SLAP JACK`, `JUICE`, and `Stevie Ray` in the Backstage Assault Save Editor repository returned no matches at the time of this update; that does not rule out strings embedded in binary textures.

### Follow-up reverse-engineering targets

1. Trace the readers of shared cheat word `0x8009CFB4` and the special `CBCKRMS` state field offset `0xF8` from the compiled MIPS/decompiled C.
2. Check whether `MSKDLTLRY`'s byte write at `0x8009ED02` is used as a head/costume/model selection.
3. Trace `NGGDYNLN`'s jobber/developer wrestler appearance overrides, identity slots, textures, and move data.
4. Trace `PLYNTRCLSC`'s impact on event label, arena ID, geometry, and texture loading.
5. Recover event-to-backstage mapping and the memory-card serialization of backstage visits and wrestler unlocks.

_Keep binary-backed findings, static hypotheses, and gameplay observations distinguished until cross-checked._

## 2026-12-20 — Secret Areas retail gameplay verification

The user tested `CBCKRMS` in the USA PS1 retail game. The supplied screenshot shows Match Rules → SECRET AREAS → BATHROOM, with PIN ANYWHERE selected. After playing a match and returning to the menu, the user reported that the option disappeared. This confirms the menu effect and observed lack of persistence across that match; the exact reset point and cause remain unknown. The screenshot is retained in the research conversation, not uploaded to this repository.

The existing [MIPS dispatch trace](password-dispatch-mips.md) identifies handler overlay offset `0x12420` (RAM `0x800C2D00`), performing `*(u32*)(*(u32*)(s6+0x94)+0xF8) |= 5`. This is separate from the shared cheat word. Trace the pointer and field readers/writers, especially match teardown and menu initialization, before designing a permanent patch. No permanent patch has been tested.

### Corrected shared modifier mapping

The ten plaintext passwords are already binary-backed. Eight set bits in the shared word at `0x8009CFB4`: `PLYHDNGYS` 0x100, `CHT4DBST` 0x200, `DPLGNGRS` 0x400, `PLYNTRCLSC` 0x800, `PRNTMMNTM` 0x1000, `PRNTSTMN` 0x2000, `MKSPRCWS` 0x4000, `NGGDYNLN` 0x20000 (also additional writes). Thus the combined two-byte known mask is `0x027F`, with 256 possible subsets of those eight bits. `CBCKRMS` and `MSKDLTLRY` use separate fields. The remaining two-byte mask `0xFD80` is not assigned to these plaintext password handlers; this does not establish that those bits are unused or hidden cheats. Full runtime compatibility is unverified.


## 2026-12-20 correction: persistent GameShark write unsafe across overlays

The earlier 300E5990 0025 code is **withdrawn as an always-on cheat**. User reports Bret Hart entrance returns to normal with it off. In the disabled menu RAM capture, the word at 0x800E5990 is 0x00040020, with the FLUFF settings pointer at 0x800E7CDC equal to 0x800E5898. The matching original FLUFF.OVR bytes are at 0x350B0 and pointer offset 0x373FC. In the slow gameplay dump, GAME.OVR is loaded, the pointer at 0x800E7CDC is zero, and the word at the old menu location is 0x090E5425. In older clean Nitro gameplay the same address contains 0x34767468, again with pointer zero. The snapshots use different match phases, so the exact expected byte for slow.bin is not established; however the constant 0x25 at a gameplay-reused address strongly supports an unintended continuous write. Do not claim that its exact gameplay data structure or all AI regression causes are established.

Replacement test: change ONLY the original FLUFF.OVR static menu default at 0x350B0 from 0x20 to 0x25, equivalent to setting bits 0 and 2 of the existing word. FLUFF overlay LBA 112808, raw 2352 offset 265573928. The verified original and revised overlays differ at exactly one byte, and undo restores the whole original overlay. GAME.OVR is unmodified. PPF files are data-only emulator-test variants (62 bytes each); full BIN builder supports parity repair and matching undo. No guarantee of permanent unlock until tested in-game after a match. Disable fixed-address GameShark, use a clean image and restart. No camera patch needed to test this default.

Forward SHA-256 8164519dc3b312fd908baaf448b13db541bcba8d872f2ef6b12c32484e946ec0; undo SHA-256 91f225f1b64013502780bb7e6e7e78be4cb16d821b2ae81817bfd300da68f228.
