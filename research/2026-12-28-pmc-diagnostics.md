# 2026-12-28 — PMC selection diagnostics (read-only)
 
## Scope and status
 
F8, the top-level Animation Diagnostics command, or the Graphics menu opens a
modeless, read-only, scrollable snapshot. Refresh explicitly while the preview
is stopped or running; select/copy text using the normal edit control. The
panel does not change animation selection, the renderer, game assets, or the
playback clock. The main editor remains usable. It reports the selected bank
and model-associated bank separately, valid matching ID rows, row ordinal,
offsets, roster-assigned ID and title key, roster and CAW titles, metadata
class/response flag and five response candidates. It also reports decoded
ID, timing, key counts, root-track presence, root-preview setting, executable
profile provenance, and loaded comparison response status. An absent or
duplicate record is not silently relabelled as a different move.

## What the previous native research establishes
 
See [native roles](2026-12-22-pmc-native-roles.md),
[metadata catalogue](2026-12-22-pmc-catalogue.md), and
[prototype verification](2026-12-23-prototype-pmc-native-verification.md).
The roster PCH record's equipped finisher field is distinct from its title
key and from a bank directory label. Previous retail research reports all 56
equipped finisher IDs present; the prototype and retail gameplay namespaces
have 564 and 570 slots respectively, with six retail insertions at 68–73.
The historic GAME.OVR response selection trace distinguishes +14, +16, +18,
+20 and +26 candidates. A unique matching row and equal duration do not
establish native state transitions, root alignment or physical contact.

The source already supports a 30-tick/s preview clock; the diagnostic exposes
its clip duration separately from scene duration. No interactive playback
correction is claimed. Existing profile extraction and decoding remain WIP.
The December 23 audit recorded 5,550 prototype and 5,556 retail structural
decodes; these are prior results, not a new rerun of the discs.

## Priority investigation
 
Start with Hogan: select his model and the model-associated gameplay bank,
choose Finishers, and inspect the equipped ID, matching rows, advertised title,
record label and current decoded ID. Repeat for July prototype, using its
own PCH and executable profile. If the selected and assigned ID disagree,
record the mismatch. If they agree, compare the actual move in native gameplay
with the preview before deciding whether the title, selection, sequence,
timing or orientation is responsible. The reported powerslam/leg-drop
discrepancy remains open; no guessed assignment was installed.

Repeat this procedure for Hall, Nash, Goldberg, Bigelow, British Bulldog,
Wrath, Benoit, Guerrero, Rey Mysterio, Psychosis, La Parka, DDP, Sting, Flair
and Meng. Check attacker/victim IDs and actual response choice separately;
running, chain, aerial and submission transitions are not inferred from labels.
The previously documented Goldberg 222/221 example had unequal durations;
the strict same-bank comparison refused it, which is not proof of a missing
or broken native move.

The prior executable audit excludes BA/LM/SR from both native selector tables,
and does not establish original usage of anim01/animfe. Report those namespaces
separately; do not merge them with gameplay PCH IDs. No new legacy ownership
or previously unidentified gameplay state is verified here.

## Tests and limitations
 
Portable synthetic diagnostics tests exercise retail/prototype namespace
selection, unique/duplicate IDs, record/roster disagreement, external/front-end
and five legacy/alternate namespace guards, and the 30-tick clock. The Windows
GUI smoke test exercises the modeless panel, refresh and close with no disc
mounted. The current session could not locate the original DATA.BIG,
wrestler.pch, GAME.OVR or executables in the available local inputs/Drive search;
a fresh native disc trace and visual comparison remain blocked pending those
inputs. No original binary is included or modified. Windows CI results must
be checked separately from the portable tests.
