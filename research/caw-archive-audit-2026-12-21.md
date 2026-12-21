# Retail and July 23 prototype CAW archive audit — 2026-12-21

Read-only comparison of the project owner's original disc images and prior Drive research. The retail disc contains only CAW_PSX.BIG; the prototype contains both CAW.BIG and CAW_PSX.BIG. The earlier prototype extraction ZIP's 26 archive members (including palettes) match the newly extracted members byte for byte. The retail sheet index independently contains all 890 retail CAW images. No original game data is published here.

## Inventory

| Package | Retail CAW_PSX.BIG | Prototype CAW_PSX.BIG | Prototype CAW.BIG |
|---|---:|---:|---:|
| heads.psh | 161 | 161 | 163 |
| chests.psh | 105 | 105 | 102 |
| backs.psh | 97 | 97 | 96 |
| arms.psh | 177 | 177 | 163 |
| legs.psh | 232 | 232 | 232 |
| boots.psh | 32 | 32 | 32 |
| skin1.psh–skin11.psh | 86 | 0 | 0 |
| Total nested records | 890 | 804 | 788 |
| Palette storage | all.pal (3584 bytes) | pal0.tim–pal6.tim (560 bytes each) | pal0.tim–pal6.tim (2592 bytes each) |
| Archive CRC32 | DBC10D70 | 4F4D5F28 | B22B51EA |

All 2,482 nested records have an 8-bit RefPack SHPP image plane and an embedded 256-colour CLUT. Original four-byte keys (including trailing spaces), directory index, package offset, record offset, dimensions, CRC32, MD5, decoded indexed-pixel MD5, embedded palette CRC32, body package and supported menu labels are preserved in [the complete CSV inventory](caw-archive-inventory.csv). The [package and palette-member inventory](caw-package-inventory.csv) records all 44 BIG members, including physical offsets and hashes. Prototype CAW.BIG has duplicate directory keys hda5 and hdmr in heads.psh; both occurrences remain visible.

## Base skins and templates

The existing retail static selector trace identifies skin1–7 as BARE 1–7, skin8 as WASP, skin9 as BIONIC, skin10 as INVISIBLE and skin11 as GRID (Wireframe), consistent with the owner's inspection. skin1–7 contain eight records each, skin8 ten, skin9 just one (hdmS), skin10 nine and skin11 ten. Other costume presets MAYHEM, SAMURAI, DEATH, DIABLO, HILLBILLY, NUKE, CICLOPE and REF use skin1 plus preset layer overrides; NONE retains the current base. Do not assign these additional templates to new numbered skins. See [static preset trace](caw-static-preset-trace.md) for the exact dispatcher, layer and selector evidence.

Neither prototype CAW archive contains any skin*.psh; the named body-part packages still contain base head, chest, back, limb and boot textures. The prototype executable contains caw_psx.big and %spal%d.tim (RAM 0x80013B50, referenced at 0x8005A130); the retail executable instead contains %sskin%d.psh (RAM 0x80011FA4, reference 0x8003D218) and all.pal (RAM 0x80012978, reference 0x80057298). This corroborates a real storage change, not a browser omission. Prototype WASP, BIONIC, INVISIBLE and GRID strings are present, but the original prototype preset dispatch and exact layer combinations are not yet independently traced. The absence of standalone skin packages does not establish absence of these appearances.

## Palette comparison

All seven prototype CAW_PSX.BIG TIM CLUT blocks (512 bytes beginning at TIM offset 20) exactly match blocks 0–6 of retail all.pal, in order. The TIM image payload is separate: 2 words x 4 rows (16 bytes) in CAW_PSX.BIG; 16 words x 64 rows (2048 bytes) in CAW.BIG. Prototype CAW.BIG CLUTs 1–6 exactly match retail, with two bytes different in palette 0. No embedded SHPP CLUT is exactly equal to a complete external CLUT in its own archive. This does not rule out runtime recolouring or partial palette substitution. External CLUT previews are optional candidate colourings, not verified final in-game palettes. Embedded is the default and raw exports remain unchanged.

## Raw and decoded comparison

Records are compared by case-folded, right-space-trimmed package/key, never ordinal. A record is identical only when the full stored record bytes match a matching key; modified storage means raw bytes differ but dimensions, decompressed index plane and embedded CLUT match byte for byte; modified content means neither match. A scoped-exclusive key is absent in the corresponding package, not necessarily unique artwork across all archives. Retail comparison defaults to prototype CAW_PSX.BIG; the alternate comparison uses prototype CAW.BIG. No labels are inherited for modified prototype content without further evidence.

| Viewed archive | Compared with | Identical | Modified storage only | Modified content | Scoped-exclusive |
|---|---|---:|---:|---:|---:|
| Retail CAW_PSX.BIG | Prototype CAW_PSX.BIG | 769 | 16 | 19 | 86 |
| Prototype CAW_PSX.BIG | Retail CAW_PSX.BIG | 769 | 16 | 19 | 0 |
| Prototype CAW.BIG | Retail CAW_PSX.BIG | 493 | 60 | 235 | 0 |
| Retail CAW_PSX.BIG | Prototype CAW.BIG | 493 | 60 | 233 | 104 |

825 retail nested records have a scoped selector label or confirmed skin package identity, leaving 65 without a menu identity. 720 prototype CAW_PSX.BIG and 496 prototype CAW.BIG records have supported retail-equivalent associations (not independently verified prototype UI captions). 84 and 292 respectively remain unidentified at menu-identity level. Every record has an archive, original key/index, dimensions and body package; not every texture has a proven exclusive wrestler, specific garment or runtime palette. For example STINGER is a retail clothing menu label rather than proof of a particular roster costume. The existing retail crossmatch research identifies the GRID back texture as an exact RGB match to WF_psx.ptl/WF_back1; no additional exclusive wrestler ownership is asserted. All unknown records remain accessible.

The original retail selector replay was rerun against the exact SLUS_009.63 and FLUFF.OVR files, yielding all 7,352 reference rows and zero trace errors. The generated category crosswalk distinguishes such things as facial hair, masks, hair colour, tattoos, upper/lower clothing, knee pads, wristwear, gloves and footwear. It supplies categories for 739 retail records, 720 prototype PSX records and 496 prototype CAW records (the latter two only via verified equivalent content). Retail preset resolver-key references are recorded for 156 retail, 118 prototype PSX and 80 prototype CAW records. A preset key reference means the retail resolver emitted that scoped key; it does not prove which duplicate resource was ultimately loaded. NONE is excluded from preset membership because it retains the current base. Multiple categories and preset references are preserved.

## Browser and verification

- Both CAW archives now share CAW-aware tree labelling; original names stay intact. Retail labels are permitted for the exact archived revision, or the existing verified executable/overlay gate; prototype equivalents require actual audited matching content.
- Comparison filter: all, identical, modified (including storage-only), build-exclusive scoped keys, unidentified menu identity, not compared. Retail can switch between the two prototype archive counterparts. The filters affect the tree only, never the original data or tree extraction. Unknown revisions are not assigned an audited comparison status.
- Preview: embedded CLUT by default, external candidate CLUTs 0–6, direct retail all.pal swatch. Single PNG export follows the preview; raw extraction retains original bytes; animation export requires embedded CLUT.
- Reproduce metadata with the original extracted archives: python tools/audit_caw_archives.py RETAIL_CAW_PSX.BIG PROTOTYPE_CAW_PSX.BIG PROTOTYPE_CAW.BIG --header native-cpp/caw_archive_audit.hpp --csv research/caw-archive-inventory.csv --packages-csv research/caw-package-inventory.csv --trace caw-trace.json. First generate the trace using python tools/trace_caw_labels.py SLUS_009.63 FLUFF.OVR > caw-trace.json, then python tools/generate_caw_selector_context.py caw-trace.json native-cpp/caw_selector_context.hpp.
- The native C++ test additionally accepts the three archive paths and decodes every record through the browser parser. No runtime gameplay or prototype selector replay is claimed.
