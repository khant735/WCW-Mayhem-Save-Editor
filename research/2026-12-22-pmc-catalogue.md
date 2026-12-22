# Retail PMC animation catalogue and opponent response trace (2026-12-22, WIP)

**Superseded where noted:** the [native retail role and title follow-up](2026-12-22-pmc-native-roles.md) replaces speculative PCH text matching, verifies both idle clips and implements a bounded paired comparison. The remainder preserves the initial research history.

The catalogue is a separate read-only layer; the corrected packed rotation decoder, V6 bind geometry, timer, root travel and static export remain untouched. All directory records are preserved, including duplicate numeric IDs and unnumbered layout-1 entries. The user specifically distinguishes finishing moves, signature moves, ordinary attacks, taunts and non-combat animation.

## Bank associations

The USA executable supplied earlier contains a 56-pointer array at 0x8008ED14 (followed by three null words). Routine 0x80054554 indexes the array with its wrestler selector and formats the pointed-to two-letter code using the format at 0x800127CC, then calls the loader at 0x800540A0. At 0x80013FE8–0x80014020 the match setup iterates the wrestler selectors and calls that routine; created-wrestler selectors take the conversion path through 0x80024298.

* BA_pw.pmc and LM_pw.pmc are not selected by this retail table. The retail archive index records 113 and 89 directory entries respectively, with sizes 142,588 and 135,768 bytes. No corresponding BA_psx or LM_psx model/texture entry occurs in the indexed MOTEX.BIG. This establishes an unassociated bank in this loader, not an unused asset globally or an identity such as Brian Adams or Lenny Lane. No direct association has been recovered.
* SR_pw.pmc is likewise absent from this table; SY is present, and SR model/texture assets exist. Model filenames, roster codes and bank selectors are not interchangeable.
* base_pw.pmc and wpn_pw.pmc are explicitly loaded separately by match setup. Reversal bank names indicate their intended family but their exact dispatch remains WIP.
* fluff.pmc is explicitly loaded at 0x80013C04–0x80013C10 with mode parameter 0, before gameplay setup. The indexed size is 1,516 bytes and the header begins with a count of 2 and layout 0. The user's observation identifies these as the two roster-selection idles. In the earlier supplied FLUFF.OVR disassembly, 0x800CD43C initializes actor+0x48 to zero and 0x800CD474 passes it into 0x80043D58. At 0x800CD9F0–0x800CDA6C the front end advances the actor, compares actor+0x40 >> 12 against the animation duration, and resets the clock/reselects the animation. The shown increment/reset branch at 0x800CDA2C–0x800CDA48 actually resets the selector to zero; it does not prove alternating playback. Stored labels, IDs, second-idle activation and poses remain unverified until the bank is supplied.

## Native metadata and context

The numbered PMC loader uses the footer ID to address 570 slots; at 0x800541B4–0x800541E8 it copies the seven-byte directory label into a separate eight-byte-per-ID name array. The native directory labels and actual bank record identifiers are retained verbatim in the local viewer. Loading duplicate IDs does not mean that every directory row is independently selected by gameplay: the routine tests for an already-loaded ID at 0x800541FC.

The existing December 17 research located the 570-entry secondary table in retail wrestler.pch at 0x823C. The current executable supplies an independent structural trace:

* 0x80014D44 computes 12 + character count × stride, skips a length-prefixed block, reads the secondary count, and returns the record pointer.
* 0x80013F50–0x80013F70 computes the string pool base as 4 + table pointer + count × 28. 0x80021140 relocates the two 32-bit offsets in each 28-byte record relative to that base.
* 0x80021274 indexes the 28-byte record; 0x80054274–0x800542EC copies that record into the loaded animation metadata structure. The viewer attempts a bounded read of both text fields directly from the mounted disc; it never copies the game text into the repository. Their presentation is deliberately labelled PCH text 1/2 until meanings have been checked on actual bytes.
* Previous research identifies FE_MAIN.BIG/stats.psx as 112 offsets for 56 hometown/signature text pairs. The experimental catalogue compares normalized exact text against the PCH strings; a match means roster signature name candidate, not necessarily a verified selected finisher or ownership. No approximate string matching is used.

Finisher is a contextual gameplay designation rather than a property of a label or a motion bank. The filter includes distinct Finishers and Signature moves, but only explicit role text or exact roster text matches are considered candidates. No claim is made that the PCH actually contains explicit finisher role text, or that the 148 halfwords in the PCH move block have all been mapped to input actions. Until the actual retail PCH and front-end stats are tested, these categories can be empty. A general strike/grapple candidate is not proof the same clip cannot be used as a signature or finisher for another wrestler.

## Synchronized opponent animations

From the supplied GAME.OVR disassembly, 0x800BAACC and 0x800B8D94 call 0x800C2D24 with the other wrestler state. 0x800C2D48 obtains the loaded animation metadata by ID (0x800212A4). The gameplay routine chooses a response ID using five halfword offsets:

* +14 at 0x800C2D90 (default);
* +16 at 0x800C2E00;
* +18 at 0x800C2E30;
* +20 at 0x800C2E88;
* +26 at 0x800C2EB4.

These branches depend on wrestler state, flags and other conditions; 0x800C2EC0 checks the range and may fall back to +14 or zero. A negative default is handled separately. Root sample access at 0x80054CB0 also has special cases for IDs 45 and 124. Consequently matching labels or equal durations alone is not proof of a pair, the exact response may change with context, and a shared wall-clock is not sufficient for native contact alignment. The viewer reports in-range response candidates for numbered IDs; zero can be a special/fallback ID. It does not automatically play a second wrestler or alter root transforms. Need actual PCH records and paired poses, then trace actor alignment and timing before enabling two-wrestler playback.

## Viewer and verification

Open a compatible wrestler model, choose a PMC bank and select a category (All animations is the default). Bind pose is always available; changing category or bank returns to bind pose, stops playback and resets the clock. Categories are evidence-tagged; a question mark denotes a candidate based on native abbreviations or text matching. Reserved unknown/unavailable rows remain accessible. The report shows category evidence, original ID, PCH text and response IDs where available. A filtered index maps back to its original directory row, not its numeric ID.

For the three earlier supplied banks, without a fresh PCH/stats sample, the initial category pass yielded:

| Bank | Moves (role WIP) | Taunts (candidate) | Idle | Movement | Reactions | General | Unclassified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| BB_pw | 60 | 1 | 0 | 0 | 21 | 2 | 0 |
| base_pw | 1 | 0 | 6 | 27 | 13 | 69 | 1 |
| anim01 | 0 | 0 | 0 | 0 | 0 | 0 | 96 |

DBLXHND 379 is a move candidate (likely Double Axe Handle, consistent with the previous pose correction). GETSUM 524 is a possible taunt by label, not confirmed. The general category includes pinning, grappling transitions, tag mechanics and celebratory poses; reactions are not treated as attacks. Repeated labels on possible attacker/victim clips remain provisional pending the metadata table and paired pose checks. All 297 records still decode (5,512 keys). The category pass does not modify the decoded angle data.

Local portable tests exercise metadata bounds and offsets, optional signature-name matching, unavailable and unnumbered records, distinct directory rows for duplicate IDs, empty filters, and non-mutating catalogue access. Existing motion tests continue to check bind pose, packed decoding, interpolation and FK. A new CTest target runs on the Windows and Linux workflows. To run a local inventory (source names must retain their original basename):

```
MayhemPmcAudit --list --exe SLUS_009.63 --pch wrestler.pch --stats stats.psx BB_pw.pmc base_pw.pmc
MayhemPmcAudit --list Mayhem.cue
```

The raw BA/LM/fluff PMC banks, wrestler.pch and stats.psx were requested for further checking. The overlay assembly from the earlier user-provided research archive was used for this trace; it is not a replacement for testing the actual bytes. Do not ship the original game resources with the editor.
