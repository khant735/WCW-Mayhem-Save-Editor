# 2026-12-30 — Singles, faction and team music selector verification

Follow-up to the original ASF selector audit, prompted by the user's observation
that Hogan and Scott Hall both used nWo Black and White music and other
wrestlers shared themes. The supplied original executable hashes match the
previous audit. Retain native directory indices (zero based); no music payload,
filename, audio title or actual in-game playback has been verified in this pass.

## Native control flow

The singles selector at retail 0x800302DC / July 0x80033F5C resolves the
signed PCH key at +0x1F2 against the direct assignment table; if absent it
uses faction byte +0x1F. The team selector at retail 0x80030474 / July
0x800340F4 instead compares the two faction bytes. If equal, it calls the
faction theme switch directly, regardless of the individual assignments.
This branch also bypasses the arena override. If different, it measures
the absolute difference of PCH byte +0x1C from 8, selects the more distant
member (first slot wins ties), then calls the singles selector. Do not
assign a broader gameplay meaning to byte +0x1C without further tracing.
The replay uses standard roster slots 1 and 2; no CAW runtime fixture.

| Faction byte | Name | Common-faction team index | Singles fallback |
|---:|---|---:|---:|
| 0 | WCW | 24 | 24, or 25 in arena selector 1 |
| 1 | nWo Black and White | 23 | 23 |
| 2 | nWo Wolfpac | 21 | 21 |
| 3 | Horsemen | 20 | 20 |
| 4 | Cruiserweight | 19 | 19 |
| 5 | Hardcore | 19 | 19 |

The earlier report incorrectly included arena selector 16 as an alternate
#25 route. Actual original branch-delay-slot replay across all 256 possible
arena bytes proves only 1 produces #25 from singles index 24. Equal-faction
teams return #24 directly, including arena 1.

## All 56 default roster records

29 have faction-dependent singles music: Mean Gene Okerlund, Alex Wright,
Arn Anderson, Barry Windham, Bobby Blaze, Bobby Duncum Jr., Bobby Eaton,
Chris Benoit, Chris Jericho, Curt Hennig, Dean Malenko, Doug Dellinger,
Eric Bischoff, Horace, Jimmy Hart, Kenny Kaos, Kevin Nash, Lash LeRoux,
Lex Luger, Lizmark Jr., Norman Smiley, Ric Flair, Scott Hall, Scott Norton,
Sgt. Buddy Lee Parker, Sonny Onoo, Steve McMichael, Stevie Ray, Wolfpac Sting.

27 have direct singles music keys (26 playable theme assignments and
one no-music assignment):

| Index | Wrestler(s) |
|---:|---|
| -1 | Bam Bam Bigelow |
| 4 | Kidman |
| 5 | Disco Inferno |
| 6 | Diamond Dallas Page |
| 7 | Goldberg |
| 8 | Kanyon |
| 9 | Konnan |
| 10 | Buff Bagwell |
| 11 | Randy Savage |
| 12 | Raven |
| 13 | Rey Mysterio Jr. |
| 14 | Rick Steiner |
| 15 | Saturn |
| 16 | Sting |
| 17 | Wrath |
| 18 | Ernest Miller |
| 19 | Booker-T, Bret Hart |
| 21 | Hollywood Hogan, Scott Steiner |
| 22 | Eddy Guerrero, Juventud Guerrera, La Parka, Psychosis |
| 24/25 | Chavo Guerrero Jr., Kaz Hayashi, Prince Iaukea (arena-dependent, not faction-dependent) |

Scott Hall therefore follows the current faction in singles; Hogan is
fixed to 21 in singles even after changing faction. Hogan and Hall together
both set to faction 1 yield 23 in the common-faction team selector.
Default Hall with Horace or Stevie Ray also yields 23. Default Hogan and
Hall or Hall and Nash yield 21. Defaults for Booker-T and Stevie Ray = 19;
Rick and Scott Steiner = 21; DDP and Kanyon = 6; Kidman and Rey = 19;
Raven and Saturn = 19; Benoit and Malenko = 20; Windham and Hennig = 24.
These are computed selector results, not claims of historical entrance
footage or normal game accessibility of every pair.

## Evidence and viewer

Run `python tools/verify_music_factions.py /path/retail /path/prototype`.
Each revision passed 256 arena-byte samples, 1,008 individual tests
(56 x 6 x 3), 1,008 equal-faction pair tests, and 9,408 ordered default-team
tests (56 x 56 x 3, including hypothetical self-pairs). The three arena
selectors are 0, 1, 16; all pair matrices and roster key/faction/priority
values are identical in both builds. See [machine-readable matrices](asf-faction-team-music.json).
Each entry at matrix[row A][row B] is the returned index. A return of -1
means no selected ASF. The per-row team index summary unions both player
orders. These are verified selector outcomes on synthetic runtime
fixtures; match availability, controller behavior, tag-team-specific
gameplay orchestration and actual audio content remain unverified.

Default search keeps its original default associations. Prefixes:
- `switch: NAME` — solo selector under all six factions and tested arenas.
- `team: NAME` — team selector with all 56 default PCH partners, either order.
- `common: NAME` — conditional shared-faction team theme, after both players
  use the same faction; no claim that these conditions are reachable for
  every real wrestler without CAW or modification.

Conditional searches are explicitly marked as such and do not relabel an
alternative as the wrestler's own official music. No-music (-1) cannot
match an ASF. Actual archive access and in-game playback are outstanding.

## Follow-up: archive verification

Both supplied original ZZMUSIC.BIG archives subsequently became available and all 52 entries decoded using pinned vgmstream r2168. See [per-entry audit](asf-vgmstream-audit.json) and [corrected audio research](2026-12-30-asf-real-life-history.md#original-archive-and-vgmstream-pcm-verification-2026-12-30). The user confirmed ASF playback in Asset Viewer; no additional in-game match-by-match playback or historical recording matches are claimed. The selector outcomes above are unchanged.
