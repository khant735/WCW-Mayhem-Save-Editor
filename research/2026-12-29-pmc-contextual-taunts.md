# Native contextual and opponent-taunt selection (WIP, 2026-12-29)

Baseline: 01b9af76b7d45e71db4b2e7730f3c1bfdf3ba374 (Build 151).
The ten cached original inputs (GAME.OVR, FLUFF.OVR, DATA.BIG, MOTEX.BIG and the main executable for each revision) match the SHA-256 metadata returned by the owner's private Drive and the existing manifest. No originals modified or distributed. Static traces below refer to the respective GAME.OVR bases July 0x800B4260 and retail 0x800B08E0.

## Opponent taunt is a real native path

| Operation | July | USA retail |
|---|---|---|
| Read normalized input object +0x40 | dispatcher preceding 0x800C231C | 0x800BF3CC–D4 |
| Test 0x0800 and clear actor +0xB6 | 0x800C231C–24 | 0x800BF540–48 |
| Test 0x1000; when both set reduce mask to 0x0800 | 0x800C2328–30 | 0x800BF54C–54 |
| Read linked actor +0x17C and signed +0xD8, compare <200, set +0xB6 | 0x800C2334–50 | 0x800BF558–7C |
| Contextual taunt selector entry | 0x800C5F94 | 0x800C362C |
| Actor +0xC0 == 2 selects PCH +0x1EA; otherwise +0x1E8 (when actor +0x60 == 0 and not special 11) | 0x800C5FC0–6064 | 0x800C3658–36FC |
| +0xB6 selects linked actor PCH instead of own PCH | 0x800C612C–6158 | 0x800C37C4–37F0 |
| Read indexed halfword +0x3C + 22*i; wrap index at 14 | 0x800C6158–6194 | 0x800C37F0–382C |
| Non-null loaded-ID check | 0x80046D24 | 0x80043964 |

This is proof of a conditional opponent-taunt table lookup, not proof that the physical modifier is Select or Start. The mask here is internal, already normalized and subject to state filters. The field +0xD8 is a signed threshold parameter whose gameplay meaning is not yet established. The selector may first return an equipped taunt, fall through, or clear +0xB6 on a separate global-state branch. It chooses a starting context via a helper or a random path, then searches cyclically for a loaded ID. The desktop directory is not the game's loaded-ID pointer table.

Retail adds a null-link test before the +0xD8 read and a signed -1 skip before the loaded-ID lookup; July does not have these two guards in these paths. No claim is made about what a July invalid-pointer or -1 lookup does in a live game; the desktop safely ignores negative IDs. No physical button assignment is inferred.

## PCH + PMC census

Each revision has 56 roster rows. Both have 286 assigned contextual slots out of 784 (14 per roster row) and 74 assigned equipped slots out of 112 (2 per row). Every assigned value is action class 18 and appears in its own wrestler's PMC bank. The three named reversal banks contain 32, 22, 22 records in both revisions; their runtime selector, reversal input and role-switching are not yet verified. All 67 banks decode: July 5,550 rows; retail 5,556 rows; zero rejected. Existing fingerprint/finisher findings are unchanged.

The editor adds the two equipped IDs and 14 contextual slots to F8, including selected-bank row matches and a safe cyclic lookup from slot zero (inspection proxy). An explicitly configured, visible opponent 1 also reports its own separate PCH taunt IDs. No automatic cross-bank loading, gameplay trigger, or playback override is inferred. The user may manually select any matching record using the existing bank/record browser.

## Mirror flag and finisher gate

Static transfer +0x8F -> +0x8E is at July 0x800C517C/5198 and retail 0x800C27A0/27BC. The same pending-action transfer copies +0xD2 -> +0xD0. July 0x800C5214–5234 / retail 0x800C2838–2858 pass the current byte as the first stack argument to the executable animation start wrapper (July 0x80046E9C / retail 0x80043ADC). The setter reads that argument through the wrapper and sets or clears actor +0x51 bit zero at July 0x80047190–71B4 / retail 0x80043DD0–DDF4. Thus the pending gameplay flag determines the mirrored descriptor/rotation path; its upstream orientation/geometry conditions still need a complete trace. Manual rotation mirroring remains the safe viewer option.

Retail finisher gate 0x800BC73C–7C requires +0xE8 == 4, signed +0xDA >= 91, and +0x5C equal to PCH byte +0x1EE before reading the equipped ID +0x1EC, then checks response metadata. July corresponding equipped-ID lookup 0x800BF710 also has contextual gates. These are not yet a physical button or a complete ring-position rule. Existing contact and countdown research remains applicable; no automatic position/sync correction, universal five-tick delay, submission chain or advertised-finisher substitution is introduced. In-ring, ringside, backstage availability, physical controller mapping, directional taunt meaning, reversal dispatch, contact/world motion, Hogan's chain and runtime user-visible behavior remain unresolved.

## Verification

- tools/verify_pmc_gameplay_context.py executes bounded integer instruction ranges from the original overlay and executable: 36 non-null input/threshold cases, 448 cyclic source/availability cases, 256 pending flag transfers, 1,024 mirror setter cases per revision; both pass. The retail null-link guard and revision-specific -1 lookup call are explicitly checked. The lookup response is mocked from a loaded-ID fixture, not a full emulator.
- Six portable C++ suites pass. Full original DATA.BIG audits pass both revisions. Retail FLUFF CAW title table still reads 52 title keys; existing July/retail FE sequence remains unchanged.
- Original ten SHA-256 values rechecked; no game bytes in the commit. No runtime emulator trace or visual verification is available.
