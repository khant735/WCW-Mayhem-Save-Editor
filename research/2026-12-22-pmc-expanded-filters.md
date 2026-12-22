# Expanded PMC move types and participant filter (2026-12-22)

Based on the USA retail DATA.BIG, extracted PMC/PCH, GAME.OVR, FLUFF.OVR and SLUS_009.63. Supplements the [submission trace](2026-12-22-pmc-submission-types.md) and [corner/rope inventory](2026-12-22-pmc-corner-rope-inventory.md).

The skeletal previewer has independent **Animation role**, **Move type** and **Participants** selectors. All three intersect; changing a selector stops playback and restores static bind pose, and switching banks resets all three. The participant selector occupies the unused space next to the move type selector. The non-skeletal preview layout is unchanged.

## Participants

These are evidence categories, not a proven number of simultaneous gameplay actors:
- No recorded partner: no valid recorded opponent ID in any of the five native fields (or verified FEIDLE1/2).
- Default opponent: a valid default ID, even if alternatives exist.
- Conditional opponent: no valid default, but at least one valid alternative (none in the retail metadata; supported for other tables).
- Opponent response: native response-role flag set.
- Unknown: invalid or unnumbered entry, missing metadata, or unverified front-end ID.

Native GAME.OVR routine 0x800C2D24 reads response flag +25 at 0x800C2D8C. It selects alternative response IDs from +16 at 0x800C2E00, +18 at 0x800C2E30, +20 at 0x800C2E88, +26 at 0x800C2EB4; the fallback at 0x800C2EC8 reads signed +14. A valid alternative is not proof of synchronous contact; this routine also substitutes particular repeated reactions at 0x800C2EF8–0x800C2F38. The strict equal-duration pair comparator remains unchanged.

Retail PCH: 570 rows, 222 default opponent, 151 response flags, 197 no recorded partner, zero conditional-only. All 51 class-18 rows have no default/alternative opponent and no response flag. This is supporting evidence for taunts, not a rule that all solo animations are taunts. Retail bank occurrence counts: 2460 default, 1404 response, 1592 no recorded partner (includes FEIDLE1/2), 100 unknown.

## Overlapping move tags

The original verified submission/sleeper classification and native roster/CAW title lookup are unchanged. Added semantic tags use 450 exact retail numbered ID / label / PCH class tuples. Some IDs have different labels in different banks; exact labels and matching class corroborate the candidate, not gameplay semantics. Class 18 is excluded from new attack candidates. Weapon class 15 is scoped to the weapon bank. The candidate table incorporates both attacker and response labels; the independent role and participants filters can distinguish them. Example: CLTHRUN 381 (class 2) and 395 (class 5) match running and strike; CLMBUCK 32/33 match climb, corner and environment; BAKDROP does not match rope; RUNSPOT class 18 does not match running attack. Ground/aerial/corner interpretations remain WIP, not proof of context or controls.

| Move type | Retail bank occurrences |
|---|---:|
| Grapple | 1475 |
| Strike (includes punches and kicks) | 1069 |
| Punch | 168 |
| Kick | 135 |
| Running | 25 |
| Ground attack | 278 |
| Ground grapple | 180 |
| Aerial | 198 |
| Corner / turnbuckle | 485 |
| Corner strike | 174 |
| Corner grapple | 132 |
| Top-rope attack | 108 |
| Top-rope grapple | 78 |
| Climbing | 4 |
| Rope | 119 |
| Apron | 144 |
| Ring entry / exit | 4 |
| Irish whip | 3 |
| Reversal / counter | 89 |
| Weapon | 36 |
| Environment / ring | 748 |
| Submission (includes sleepers) | 142 |
| Sleeper | 18 |
| Other previously known | 28 |
| Unclassified | 2149 |

Counts overlap. 3407 of 5556 rows have at least one tag; 5548 decoded, eight known unsupported records unchanged. Environment currently covers ring structures; backstage-specific contact, actual availability of each animation, corner taunts, precise running/rope motion subtypes, signature assignments and native contact alignment remain unverified. Labels do not establish whether a move is accessible or unused. No game data or gameplay executable is modified.

Reproduce candidate table with `python tools/generate_pmc_move_families.py /path/to/extracted/banks native-cpp/pmc_move_families.inc`. The generator uses an explicitly selected list of names and class constraints; it does not discover move semantics. Reproduce audit with `MayhemPmcAudit --list --stats stats.psx --fluff FLUFF.OVR --exe SLUS_009.63 DATA.BIG`. Regression fixtures cover three-way filtering, conditional-only selection, missing metadata, front-end isolation, overlapping tags, conflicting class/label, and false rope/taunt matches. Decoder, static geometry, roster titles and synchronization policy are unchanged.
