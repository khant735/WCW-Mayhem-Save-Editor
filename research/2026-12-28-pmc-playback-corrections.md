# 2026-12-28 — PMC playback correction and remaining native parity (WIP)

Baseline: 79f2ae84e193fe56625b05b646866223bfbc91ba (Build 136 workflow 52371360615 completed successfully). User reports animations still do not play properly; do not equate successful archive decoding with visual/native gameplay equivalence.

## Reproduced defects and corrections

- The signed Q12 interpolation implementation previously added 4096 to a negative endpoint whenever the difference exceeded 2048, including two negative endpoints. This contradicts the opposite-sign-only wrap and linear preview fallback described in [the earlier executable routine audit](2026-12-23-pmc-roster-idle-transforms.md). The synthetic -3500 to -500 midpoint regression failed before the change, and now returns -2000 in either direction. Positive same-sign values remain linear; -2040 to +2040 still wraps across the signed angle boundary. PMC and PMO now share this helper. These out-of-normal-range samples exercise the documented preview fallback, not newly measured native error-path output. Fingerprints of stored/decoded keys are unchanged.
- A blank automatic first opponent ignored visibility, manual/bind mode, the selected response variant and the main root-travel toggle. It now respects those settings; its root-travel flag is the main root toggle OR the slot flag, while explicitly assigned models retain their independent flag. The comparator is no longer disabled by an inactive implicit slot.
- Automatic responses now require the target PCH response-role flag. A contextual ID without that flag may be a transition rather than a victim; it can still be selected manually. This is a conservative preview policy, not an assertion that a native contextual action is never played by the linked wrestler.
- Manual scene tracks can now optionally hold the first and final pose with an inspection delay (0–255 30 Hz ticks); their default remains looping. This lets short manual companion clips remain on the common clock without repeatedly restarting. No automatic submission cycle or chain is inferred.
- F8 reports actual additional animated scene samples from the last completed draw: model, bank/row/ID, scene and local tick, hold/loop status, applied delay, root setting and manual position/yaw. It is separate from the older loaded compare-pair diagnostic.

## Native evidence reviewed, not newly executed

| Area | Committed evidence | Remaining verification |
|---|---|---|
| Joint decode, transforms | Retail local matrix 0x8005D1A0, July 0x80060000; root X/Z/Y helper order, non-root Rz Ry Rx and Q12 matrix composition previously tested against both originals | Complete per-actor pose, mirror selection, channel/anchor semantics and frame-by-frame runtime joint matrices |
| Root travel | Descriptor 20 signed root keys, relative-to-first viewer option | Native world-coordinate scaling, axes, facing, ground locking and interaction offsets |
| Response timing and placement | [Linked countdown and contact trace](2026-12-28-pmc-contact-countdown.md): contextual countdown, native conditional yaw/snap and position routines in both overlays | Actual visual reaction-start tick and contact target at runtime; no universal five-tick delay or fixed contact distance |
| Record identities | [Committed fingerprint census](2026-12-28-pmc-census.md) reports 67 banks each and 5,550 July / 5,556 retail rows, including the legacy banks | Repeat census with current code and originals; bank ownership, gameplay state transitions |
| Finishers / chains / loops | [Context and candidate records](2026-12-28-pmc-kidman-context.md) | Runtime dispatcher, phase transitions, loop exits and collision/contact behavior |

User-observed cases: Hogan's separate LEGDROP looks stationary; the equipped PWRSLAM is a distinct record. Kidman's TBKSHOT looks like the advertised finisher, but the native trigger is unresolved. Sting LEGLOKS looks like the Scorpion Death Lock; LEGLOKI shows an arched back, exact move identity unresolved. These observations are not new assignments. No per-wrestler overrides, synthetic game animations, assets, ID changes or native binary modifications.

## Tests in this pass

Portable C++20 suites for motion, scene, weapon, catalogue, diagnostics, and fingerprint identity all passed after the changes. Motion regression was first observed failing against the old code. Both synthetic executable profile fixture paths are exercised; they do not replace native binary testing. The original DATA.BIG/MOTEX.BIG, executables and overlays and live emulator were unavailable in the active workspace. No new real-asset native parity or Windows visual verification is claimed. Windows CI is requested by the source commit, with status to be checked separately.

The next decisive test is an emulator frame trace of a standalone move and a linked move: record ID, playback cursor, local angles/matrices, root XYZ, actor world transform, linked actor state and pending/current action IDs on the same native tick. Compare with F8 snapshots; then trace submission loop/chaining conditions from the original dispatchers. The editor remains a preview, not a game simulation.
