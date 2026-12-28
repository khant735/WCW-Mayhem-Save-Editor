# 2026-12-28 — PMC playback correction and remaining native parity (WIP)

Baseline: 79f2ae84e193fe56625b05b646866223bfbc91ba (Build 136 workflow 52371360615 completed successfully). User reports animations still do not play properly; do not equate successful archive decoding with visual/native gameplay equivalence.

## Reproduced defects and corrections

- The signed Q12 interpolation implementation previously added 4096 to a negative endpoint whenever the difference exceeded 2048, including two negative endpoints. This contradicts the opposite-sign-only wrap and linear preview fallback described in [the earlier executable routine audit](2026-12-23-pmc-roster-idle-transforms.md). The synthetic -3500 to -500 midpoint regression failed before the change, and now returns -2000 in either direction. Positive same-sign values remain linear; -2040 to +2040 still wraps across the signed angle boundary. PMC and PMO now share this helper. These out-of-normal-range samples exercise the documented preview fallback, not newly measured native error-path output. Fingerprints of stored/decoded keys are unchanged.
- A blank automatic first opponent ignored visibility, manual/bind mode, the selected response variant and the main root-travel toggle. It now respects those settings; its root-travel flag is the main root toggle OR the slot flag, while explicitly assigned models retain their independent flag. The comparator is no longer disabled by an inactive implicit slot.
- Automatic responses now require the target PCH response-role flag. A contextual ID without that flag may be a transition rather than a victim; it can still be selected manually. This is a conservative preview policy, not an assertion that a native contextual action is never played by the linked wrestler.
- Manual scene tracks can now optionally hold the first and final pose with an inspection delay (0–255 30 Hz ticks); their default remains looping. This lets short manual companion clips remain on the common clock without repeatedly restarting. No automatic submission cycle or chain is inferred.
- F8 reports actual additional animated scene samples from the last completed draw: model, bank/row/ID, scene and local tick, hold/loop status, applied delay, root setting and manual position/yaw. It is separate from the older loaded compare-pair diagnostic.

## Native evidence and remaining verification

| Area | Committed evidence | Remaining verification |
|---|---|---|
| Joint decode, transforms | Retail local matrix 0x8005D1A0, July 0x80060000; root X/Z/Y helper order, non-root Rz Ry Rx and Q12 matrix composition previously tested against both originals | Complete per-actor pose, mirror selection, channel/anchor semantics and frame-by-frame runtime joint matrices |
| Root travel | Descriptor 20 signed root keys, relative-to-first viewer option | Native world-coordinate scaling, axes, facing, ground locking and interaction offsets |
| Response timing and placement | [Linked countdown and contact trace](2026-12-28-pmc-contact-countdown.md): contextual countdown, native conditional yaw/snap and position routines in both overlays | Actual visual reaction-start tick and contact target at runtime; no universal five-tick delay or fixed contact distance |
| Record identities | [Committed fingerprint census](2026-12-28-pmc-census.md) reports 67 banks each and 5,550 July / 5,556 retail rows, including the legacy banks | Bank ownership, gameplay state transitions (census repeated below) |
| Finishers / chains / loops | [Context and candidate records](2026-12-28-pmc-kidman-context.md) | Runtime dispatcher, phase transitions, loop exits and collision/contact behavior |

User-observed cases: Hogan's separate LEGDROP looks stationary; the equipped PWRSLAM is a distinct record. Kidman's TBKSHOT looks like the advertised finisher, but the native trigger is unresolved. Sting LEGLOKS looks like the Scorpion Death Lock; LEGLOKI shows an arched back, exact move identity unresolved. These observations are not new assignments. No per-wrestler overrides, synthetic game animations, assets, ID changes or native binary modifications.

## Tests in this pass

Portable C++20 suites for motion, scene, weapon, catalogue, diagnostics, and fingerprint identity all passed after the changes. Motion regression was first observed failing against the old code. Both synthetic executable profile fixture paths are exercised; they do not replace native binary testing. The original files were initially unavailable; the user subsequently provided both complete archive/executable/overlay sets. The follow-up verification below supersedes that initial limitation. The first correction commit passed Windows CI (run 52389360609). No Windows visual or live emulator verification is claimed.

## Follow-up using all eight original files

All eight hashes matched the earlier archives/executables/overlays where recorded and were unchanged before and after the new checks. Both GAME.OVR hashes match the distinct July and retail overlay identities in the response trace.

A new direct main-executable trace establishes the local root sample path:

| Root operation | Retail | July |
|---|---|---|
| Read descriptor 20 (+0x14C), index by six bytes per key | 0x80054CCC–0x80054CE4 | 0x80057CCC–0x80057CE4 |
| Ordinary stable-state X/Z scale 0xE66 (3686) and Y global | 0x80054D8C–0x80054E28 | 0x80057D8C–0x80057E28 |
| Y scale initialized to 3800 | 0x8008F4CC | 0x800938CC |
| Root key bound Q12 division | 0x80044B64–0x80044B80 | 0x80047F24–0x80047F40 |
| Blend scaled signed halfword endpoints; low halfword of shifted sum | 0x80044BA8–0x80044C2C | 0x80047F68–0x80047FEC |

The scale is applied to each signed key *before* interpolation. The helper also has a hard-coded ID 45 branch with mutable scale/countdown, and branches on 124; the countdown global is initialized to 10 in both original files and decremented on applicable calls. The stable-state test explicitly supplies a zero countdown and ordinary action ID; it is not an emulation of those stateful branches. The viewer now uses that default Q12 key scale/blend for optional relative Root travel, retaining the first-key-relative origin and independent scene placement. F8 distinguishes raw and default-scaled root XYZ. Raw key streams and identity hashes are unchanged. Native facing, root mirroring, absolute world origin, stateful scaling and collision remain unresolved; this preview must not be described as native world motion.

The extended bounded MIPS harness executes 2,000 signed root key vectors and 1,000 scaled root interpolation vectors per executable with exact agreement, in addition to the original 4,096 trig entries and 1,000 each local/root matrix and interpolation vectors. The existing descriptor bit-decoder harness executed 13,800 scalar comparisons per executable across ten selected records, with zero mismatches. Both executable maps and scale 336 were verified; neither test exercises the entire gameplay renderer.

| Read-only audit | July | Retail |
|---|---:|---:|
| Banks | 67 | 67 |
| Decoded archive records | 5,550 | 5,556 |
| Rejected decodes | 0 | 0 |
| Adjacent scalar angle intervals | 8,506,680 | 8,496,300 |
| Same-sign negative wrap candidates | 0 | 0 |
| Wrestler models / clips posed | 56 / 4,945 | 56 / 4,945 |
| Wrestler poses (default-scaled root on/off, start/middle/end) | 29,670 | 29,670 |
| Pose failures | 0 | 0 |
| Strict pair previews (all 56 equipped each, arbitrary delays 1/30/255) | 1,330 | 1,326 |

Both Goldberg FE idles additionally passed 1,360 sampled poses per revision at integer and half ticks. The revision-specific default is moving/non-bind in each. All six portable tests passed again. The archive audit --angle-audit flag makes the interval check reproducible. The synthetic angle-wrap defect **cannot explain original archive playback**, because neither revision has that case in decoded keys. These checks establish valid decoder output/topology, not visual equivalence. The user-reported finishers and synchronized moves remain open.

The next decisive test is an emulator frame trace of a standalone move and a linked move: record ID, playback cursor, local angles/matrices, root XYZ, actor world transform, linked actor state and pending/current action IDs on the same native tick. Compare with F8 snapshots; then trace submission loop/chaining conditions from the original dispatchers. The editor remains a preview, not a game simulation.
