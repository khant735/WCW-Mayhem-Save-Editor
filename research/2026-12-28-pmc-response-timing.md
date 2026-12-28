# 2026-12-28 — Contextual response selection and independent preview timing

This pass uses the two original user-supplied executable/overlay/archive
sets and the verified [fingerprint census](2026-12-28-pmc-census.md).
No original binary is edited, no native game or animation asset is
distributed, and this is a desktop diagnostic/preview correction only.

## Native static trace

GAME.OVR is not byte identical: July is 301,532 bytes (SHA-256
997d30dbe5aa2184a1d9f625ced31339073111d5a1c29917206827f8f0c534c4),
retail 314,244 bytes (SHA-256
9be8928a8d7dbcd1eaf3dc8c068792fd9c410fba6be49c831fbb5ae804c803a7).
Do not use the retail overlay load base for July. July load base
0x800B4260 is corroborated by internal absolute jump targets, direct
callers and executable address construction (0x80016A3C/48,
0x8005A370/74). Retail base 0x800B08E0 is corroborated by its
0x80015488/94 and 0x80057510/14 address construction.

| Evidence | July | Retail |
|---|---|---|
| Response selector entry | 0x800C56E8 | 0x800C2D24 |
| Direct call sites | 0x800BC0AC, 0x800BDC48 | 0x800B8D94, 0x800BAACC |
| Main-executable metadata lookup | 0x80022564 | 0x800212A4 |
| Response role +25, default +14 | 0x800C5750/54 | 0x800C2D8C/90 |
| Alternative +16 | 0x800C57C4 | 0x800C2E00 |
| Alternative +18 | 0x800C57F0 | 0x800C2E30 |
| Alternative +20 | 0x800C5848 | 0x800C2E88 |
| Alternative +26 | 0x800C5874 | 0x800C2EB4 |
| Signed default fallback +14 | 0x800C5888 | 0x800C2EC8 |
| Range check | 564 (0x234) | 570 (0x23A) |

The selector reads an actor's current action class and context flags.
In retail its decision branches include actor fields +0xBE (bit 1),
+0x68, +0x60/+0x64 (value 0x32), other actor +0x109 flags,
action classes 7/12/15, and calls to condition helpers. It selects
metadata response halfwords or context-specific constants, range-checks,
and can substitute another ID when a previous animation repeats.
It does not read the two clips' durations or compare them for equality.
July has corresponding paths, with revision-specific constants;
e.g. the special class-15 path returns IDs 265/287 in July vs
72/70 in retail. The repeat substitution at the end is July
269 -> 41 and 285 -> 286, retail 275 -> 41 and 291 -> 69,
conditional on actor +0xD0. These are control-flow facts, not move
names or a complete runtime trigger model. Caller paths obtain the
returned ID and look up metadata; the first direct caller also stores
it at +0xCC of its referenced actor (July 0x800BC0C0, retail
0x800B8DA8). Full timing and contact transitions are still untraced.

### Equipped finisher, Hogan and chaining

Both overlays load the equipped PCH halfword +0x1EC. Retail
0x800BC77C passes it to metadata lookup 0x800212A4, after comparing
PCH byte +0x1EE against another actor/context field +0x5C.
July 0x800BF710 has the analogous sequence with an extra call
0x800C85C4 before lookup 0x80022564. That helper updates actor bytes
+0xAF/+0xB0 and halfword +0xC4 depending on current action class
15 and repeated ID equality. Its precise gameplay purpose remains
unresolved; do not interpret it as proof of a chained suplex.
Another path compares current actor ID (+0xD0) to PCH +0x1EC
(retail 0x800BB8F4, July 0x800BE9B4); equality can write 0xB4
to actor +0xC0. The main executable also reads +0x1EC at
retail 0x8001BD58 / July 0x8001CECC. This demonstrates contextual
handling, not the meaning of every actor state.

| Hogan record | July | Retail | Ticks |
|---|---|---|---:|
| Equipped attack, row 84 PWRSLAM | 231 | 237 | 105 |
| Default response, row 85 PWRSLAM | 232 | 238 | 83 |
| Separate LEGDROP, row 57 | 328 | 334 | 59 |

The equipped record has action class 1, role flag 0, only +14
response set (other four -1); the response has class 1, flag 1
and no further response IDs. The separate LEGDROP has action class
9 with response IDs 264/267/262 (July) or 270/273/268 (retail).
It is a ground-attack candidate under the existing catalogue, not
the equipped finisher. The roster/CAW name mismatch cannot justify
changing the PCH-equipped ID. In-game sequence timing/input evidence
is required to determine whether the leg drop is used in a separate
context or chain. Chained suplex, submission, reversal, weapon,
running and aerial contact states remain unresolved.

### Root movement and states

Retail root accessor 0x80054CB0 reads three stored halfwords after
indexing the record and root stream (+0x14C), with ID-specific
branches for 124 and 45 at 0x80054D10/1C. The desktop root toggle
is still relative to the first decoded key; no actual actor
translation, pair orientation, collision, contact offset or reversal
is claimed. The preview does not change these original tracks.

The gap inventory deliberately counts **numbered animation IDs**,
not gameplay states. The actual PCH has 564/570 slots. July has 516
distinct IDs present in nonlegacy gameplay banks, leaving 48 absent;
18 of these have same-numbered legacy footer records, 30 do not.
Retail has 518 present, leaving 52 absent; 12 have same-numbered
legacy records, 40 do not. Legacy IDs belong to a separate
association context and same-numbered evidence does not resolve
a native ID. [Numbered slot gap inventory](pmc-census-2026-12-28/numbered-slot-gaps.tsv)
includes raw class, response role and five response fields for each
gap. These are 100 namespace-gap observations, not 100 newly found
gameplay states or proof that a slot is unused. The previous
[legacy crosswalk](pmc-census-2026-12-28/legacy-crosswalk.tsv)
remains the evidence-backed mapping by waveform/metadata similarity.
The five original legacy banks are not forcibly assigned to
wrestlers. No new legacy ownership is inferred.

## Editor change

The configured multi-actor scene already supported unequal durations,
but the older same-model **Compare pair** checkbox rejected a valid
strict same-bank response when durations differed. Remove the
duration rejection while preserving unique source/target ID,
response-role and namespace checks. The side-by-side comparison now
uses the longer of the two tracks as its scene span, retains both
original 30 Hz clocks, and explicitly holds the shorter track's
terminal sample, including root travel. It does not stretch, loop
the shorter track, or invent a reaction delay. Disconnecting that
comparison restores the single clip span. To use the older check
box, disable Auto first opponent and hide/clear explicit opponents
in the scene editor; the normal automatic scene continues to work
independently. F8 reports both clip lengths, inspection span,
current clamped sample tick for each, and number of end-hold ticks.
This is deliberately **simultaneous inspection**, not recovered
native gameplay synchronization. The renderer and original assets
are not modified.

## Verification

All six portable PMC regression suites passed. New checks cover
longer primary and longer response, one-tick track, zero-duration
rejection and diagnostic output for unequal lengths. The actual
`MayhemPmcAudit --list` now evaluates both selected pair tracks
at every integer scene tick, including held root/rotation samples,
and records errors rather than silently ignoring them. It retains
all structural decodes.

| Audit outcome | July | Retail |
|---|---:|---:|
| Decoded / rejected rows | 5,550 / 0 | 5,556 / 0 |
| Strict same-bank pair candidates | 1,330 | 1,326 |
| Equal duration | 327 | 315 |
| Unequal duration | 1,003 | 1,011 |
| Equipped pairs included | 56 | 56 |
| Pair scene ticks evaluated | 139,140 | 138,617 |

Counts are occurrences, not unique move IDs. Both original
archives/executables passed native anchor validation; source SHA-256
values were unchanged after audit. No original model archive or
emulator runtime trace was used for this pass, so visual opponent
contact, trigger delay and native chaining are not verified.
Windows native build/test status is tracked in GitHub Actions.
