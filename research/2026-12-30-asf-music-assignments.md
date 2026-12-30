# 2026-12-30 — Native ASF music selector audit

## Scope and provenance

Build 180 audio playback was confirmed working by the user. This audit uses the
original July and USA executable, DATA.BIG, FLUFF.OVR and GAME.OVR files from the
private research archive (local copies rehashed against its SHA256SUMS manifest).
Both ZZMUSIC.BIG files are missing from that archive. The earlier retail audio
checkpoint reported 26 streams; the new executable analysis independently
verifies exactly 26 native directory indices, **not the actual ASF filenames,
payloads, lengths, duplicates or commercial soundtrack titles**. No audio
payload or executable data is distributed here.

## Native path

PS-X EXE file offset 0x800 corresponds to 0x80010000. The two 30-row tables
(including opening fallback and closing terminator) have identical signed
halfword keys/indices and strings after pointer relocation.

| Component | Retail | July |
|---|---|---|
| Table file offset | 0x7C234 | 0x80654 |
| Table RAM address | 0x8008BA34 | 0x8008FE54 |
| Active wrestler selector | 0x800302DC | 0x80033F5C |
| PCH key accessor | 0x8003B5D4 | 0x8003EEF4 |
| Faction switch | 0x80030414 | 0x80034094 |
| Arena override | 0x80030558 | 0x800341D8 |
| Music stream loader | 0x8004900C | 0x8004C14C |
| Index-to-directory table | 0x8008B8B0 | 0x8008FCD0 |
| Frontend pool selector | 0x8003060C | 0x8003428C |

Each table row is signed 16-bit music key, signed 16-bit stream index, 32-bit
label pointer. Importantly the pointer follows the two halfwords, not the
reverse. The active selector reads wrestler.pch +0x1F2 through the accessor;
the roster row is 508 bytes, the faction is byte +0x1F, and the model code
is +0x1F8. This is distinct from the physical roster row number. The high-ID
created-wrestler branch reads the separate configuration +0x3A. The fallback
uses the faction jump table (WCW, nWo black and white, nWo Wolfpac, Horsemen,
Cruiserweight, Hardcore -> 24,23,21,20,19,19). Retail FLUFF.OVR at file
0x34330 contains these six faction label pointers in order.

Index 24 is overridden to 25 for arena selector 1; other arena selector
values return 24. A subsequent exhaustive byte-selector replay corrected
the earlier mistaken inclusion of 16. The equal-faction team selector bypasses this override. Arena names are not yet traced. Index -1 is no playback,
not an ASF track (retail 0x80029DD4–0x80029DE4). Both native index maps
are exactly 0..25. At retail 0x80049050 the mapped index is loaded into a2,
a1 is null, and the archive handle from the zzmusic.big open path at
0x80029430–0x80029440 is loaded into a0. The 0x8007331C wrapper calls
0x80073160, where the BIGF directory starts at +16 and the zero-based loop
counter is compared directly against the requested index (0x80073270).
The July wrapper and loader have the corresponding relocated instructions.

Retail FLUFF.OVR directly calls the 0–3 frontend pool at 0x800BCC3C,
0x800C92E4 and 0x800E18D0; the July scan reports a corresponding caller
at 0x800BF324. The pool returns 0, 1, 2 or 3 from a four-entry rotating
selection. GAME.OVR has no direct JAL to either the entrance selector
or frontend pool in either revision. This is not proof of no indirect
use. The executable has multiple direct selection and playback call sites,
e.g. retail 0x80036378 -> 0x80029DA0. Retail CAW preview at 0x8003CDC8
and 0x8003CE08 selects music keys using 0x8002407C.

## Stream index catalogue

Text in uppercase below is the literal in-game table title, not a claim of
an official commercial title. Descriptive labels for blank title pointers
are based on the code and default roster assignments. Both revisions have
identical native keys, faction bytes and assignments for all 56 active records.

| Directory index (zero-based) | Native title / descriptive association | Default roster or context |
|---:|---|---|
| 0–3 | Frontend background selection | Shared four-track pool; individual titles unknown |
| 4 | KIDMAN THEME | Kidman |
| 5 | DISCO THEME | Disco Inferno |
| 6 | SELF HIGH FIVE | Diamond Dallas Page |
| 7 | INVASION | Goldberg |
| 8 | KANYON THEME | Kanyon |
| 9 | K-DOGG THEME | Konnan |
| 10 | BUFF DADDY | Buff Bagwell |
| 11 | WHAT A MACH! | Randy Savage |
| 12 | WHAT ABOUT ME? | Raven |
| 13 | PSYCHO | Rey Mysterio Jr. |
| 14 | DOG POUND | Rick Steiner |
| 15 | SATURN THEME | Saturn |
| 16 | STING | Sting (WS) |
| 17 | WRATH THEME | Wrath |
| 18 | CAT'S THE GREATEST | Ernest Miller |
| 19 | Shared, Cruiserweight/Hardcore fallback | Booker-T, Bret Hart (direct), Mean Gene, Alex Wright, Chris Jericho, Doug Dellinger, Jimmy Hart, Lash LeRoux, Lizmark Jr., Sonny Onoo |
| 20 | Horsemen fallback | Arn Anderson, Chris Benoit, Dean Malenko, Ric Flair, Steve McMichael |
| 21 | nWo Wolfpac fallback | Hollywood Hogan, Kevin Nash, Lex Luger, Scott Hall, Scott Steiner, Wolfpac Sting |
| 22 | Shared direct assignment | Eddy Guerrero, Juventud Guerrera, La Parka, Psychosis |
| 23 | nWo Black and White fallback | Eric Bischoff, Horace, Scott Norton, Stevie Ray |
| 24 | WCW / arena-dependent fallback | Barry Windham, Bobby Blaze, Bobby Duncum Jr., Bobby Eaton, Chavo Guerrero Jr., Curt Hennig, Kaz Hayashi, Kenny Kaos, Norman Smiley, Prince Iaukea, Sarge |
| 25 | Alternate arena fallback | Same assignments as 24 under arena selector 1 |
| -1 | NONE / no playback | Bam Bam Bigelow (key 43); separate dummy key 9999 |

All 26 indices have an executable selection path; that is not confirmation
that all are reachable during normal gameplay nor that they are distinct
audio. Shared IDs are not duplicate encoded payloads. No hidden wrestler
or alternate costume assignments are invented. Commercial title and
audio-level identification remain open.

## Reproducibility and completion boundary

Run `python tools/audit_asf_music.py /path/to/USA-retail /path/to/July-prototype`
against the original user-supplied files. If ZZMUSIC.BIG is present, the
script additionally enumerates every entry (original name, offset, size,
SCHl signature, SHA256), groups exact duplicate payloads and reports
cross-revision equal hashes. A missing archive is explicit; an empty
duplicate list in that case is not a duplicate audit result. Duration,
decoded equivalence and listening-based identification still require
access to the actual tracks and vgmstream. The checked-in JSON records
only the executable and PCH pass; no original audio bytes.

The browser matches native metadata by directory ordinal only if the
loaded executable SHA256 matches one of the two originals and the archive
has exactly 26 ASF entries with SCHl signatures. The payloads themselves
are not verified; a modified/reordered archive could mislabel them. Search
does not change native names or extraction paths. A different count,
unknown executable or invalid header withholds the ordinal associations.
The native label search regression was compiled and passed locally; GUI
behavior is subject to Windows build and user validation.

## Follow-up: original archive verification

Both supplied original archives subsequently became available. All 52 entries were decoded successfully using the same vgmstream r2168 CLI release and options as Asset Viewer, with 24 distinct PCM hashes per archive. See [corrected audio research](2026-12-30-asf-real-life-history.md#original-archive-and-vgmstream-pcm-verification-2026-12-30) and [per-entry hashes and durations](asf-vgmstream-audit.json). The original selector trace and viewer gating described above have not changed; the viewer still does not hash a loaded archive's payload before assigning metadata. Commercial CD audio matching and match-by-match runtime verification remain open.
