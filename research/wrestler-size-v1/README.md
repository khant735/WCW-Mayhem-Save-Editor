# Wrestler Size Modifier V1 — horizontal X/Z (experimental)
2027-01-01 · WCW Mayhem PlayStation USA retail SLUS-00963 · GameShark RAM writes only

**Status:** offline-verified MIPS scaling wrapper, not gameplay-tested. Intended to make the posed wrestler wider and deeper without changing vertical height, actor-root coordinates, animation timing or movement-speed constants. Not a completed hitbox/grapple overhaul. No PPF or original retail binaries distributed.

| Preset | Complete independent entry | Q12 multiplier |
|---|---|---|
| 125% | [GS_125_Wrestler_XZ.txt](GS_125_Wrestler_XZ.txt) | 0x1400 |
| 150% | [GS_150_Wrestler_XZ.txt](GS_150_Wrestler_XZ.txt) | 0x1800 |
| 200% | [GS_200_Wrestler_XZ.txt](GS_200_Wrestler_XZ.txt) | 0x2000 |
| 100% original | [GS_Restore_100_Wrestler_XZ.txt](GS_Restore_100_Wrestler_XZ.txt) | Restore original instructions |

One size entry at a time; each has 38 halfword writes. Enable before loading a fresh singles match; try 125% first with an otherwise clean retail boot, then with the confirmed consolidated 125% single-ring entry. Prefer CPU interpreter for code modifications; do not hot-switch in a running match. To undo, disable every wrestler-size entry, enable restoration or cold boot without it, and reload the match. Restoration does not change the independent ring preset. Cheat engine code-cache behaviour and live restoration are untested.

## Native trace

Resident EXE payload starts at 0x80010000 (file offset 0x800); GAME.OVR loads at 0x800B08E0. GAME at 0x800B1B18 calls 0x800436A8, which calls 0x80044A2C; alternate call at 0x800B1B28 calls 0x80044A2C directly. Common pose sequence 0x80044A38 (joint matrix initialization), 0x80044A40 (animation update), 0x80044A48 (pose hierarchy), 0x80044A50 (root/camera), 0x80044A58 (joint positions). Actor index is actor+0x60. Actor root XYZ at actor+0/2/4 is read by 0x800447D4; rotation pointer actor+8 is returned by 0x800447DC. No controller-specific condition in the hook, thus intended for all actors using this skeletal route, CPU or human.

At 0x80045170–0x80045178 the native root camera-relative translation is stored in scratchpad 0x1F8000B4 + actorIndex*32. 0x80045190 calls 0x8005D1A0 to form a Q12 3×3 matrix at 0x1F8000A0 + actorIndex*32. 0x800451A8 copies 32 bytes to 0x1F800020 + actorIndex*32; 0x800451B4 then composes camera rotation with the source matrix using 0x8005C560 (column transforms through GTE, translation unchanged). The hook replaces only the copy call with a wrapper, preserving its delay slot and tail-jumping to original 0x80057440. The wrapper modifies source matrix signed halfwords 0,2,4 and 12,14,16 (rows X/Z). Row Y (6,8,10), padding and translation (20,24,28) are unchanged. This left-multiplies the root orientation by diag(s,1,s), rather than scaling each part independently: for local vertex v, pose offset j and rotation R, the intended result is root + diag(s,1,s)R(j + boneRotation*v). This preserves vertical coordinates in world space subject to native fixed-point rounding. Root-local animation offsets also scale in X/Z, so visual foot travel may differ from the unchanged actor-root movement.

0x8004523C loads world root matrix, transforms model root offset and writes actor+0x74/76/78, then transforms local joint offsets from 0x800A2880 + actorIndex*160 and writes world positions through actor+0x84 (0x80045414–0x800454B4). The same routine derives X/Z extrema and writes extents at 0x800A2868/2870 + actorIndex*2 (0x80045538/5560); then transforms joints through camera-root matrix into per-joint render translations at 0x800A2B10 + actorIndex*640 + joint*32 +20 (0x800456AC–0x800456C8). Render path at 0x800465EC–0x80046704 forms the product of the shared camera-root rotation and individual joint rotation column-by-column. This scales joint translations and their meshes as one root-relative pose, rather than enlarging meshes around disconnected joints. It is a static trace, not rendered gameplay evidence.

## Behaviour investigation / limitations

- **CPU / CAW:** the common skeletal route has no player-input selection. Both human and CPU are expected to scale when using it. CAWs likely share this route, but their exact construction/render dispatch is not independently traced end-to-end. No CAW or roster-wide runtime tests. Other model paths (e.g. 0x80044Cxx and 0x800460F0) are intentionally untouched; not every object is assumed to be a wrestler.
- **Collision:** native joint extent output is affected where the joint buffer exists. GAME.OVR 0x800B1B58/0x800B1B88 reads those X/Z spans and constructs half-width/depth corners (0x800B1B64–0x800B1C0C). This is evidence the scaled joint envelope reaches a downstream spatial consumer, not proof of full collision or hit detection. Fixed reach checks, body separation, rope contact, ring entry, turnbuckle alignment and all CPU spacing may still be stock-sized.
- **Grapples:** no paired actor root separation, rear grapple, strike reach or animation-specific contact coordinates are patched. Synchronized poses may still overlap or miss; test front/rear grapples, lifts, holds and finishers on both participants. Animation time fields are not changed by the wrapper, but visual limb displacement increases.
- **Weapons:** GAME 0x800B2314 and 0x800B2348 read actor+0x84 joint positions and average XYZ at 0x800B2354–0x800B2394. The modified joint placement should feed that consumer, but weapon model orientation, independent collision, pickup/drop/throw and grip alignment remain untested. Local joint accessor 0x80045708 reads separate 0x800A2590 storage; consumers at 0x80017798, 0x80017BF0, 0x8001EB6C are not patched. Do not assume all weapon or gameplay anchors are corrected.
- **Height/speed:** wrapper doesn't write actor state, position, Y coefficients, timer values, camera parameters, ring dimensions or movement speeds. At extreme scales GTE fixed-point rounding, clipping, pose offsets and collision side effects remain possibilities. No actual framerate/speed or height measurement in emulator.
- **Ring:** exact address comparison with the consolidated V1–V7 default audit (686 halfword writes) finds no overlap. This proves write-set independence, not behavioral compatibility. The project owner separately confirmed the consolidated 125% ring preset after delivery; this is not a test of wrestler scaling.

## Hook and storage

Original 0x800451A8 = 0x0C015D10 (jal 0x80057440), replacement 0x0C011FAF (jal 0x80047EBC); unchanged delay 0x24060020. Wrapper uses caller-saved t0–t4 and HI/LO, preserves a0–a2, ra and stack; native memcpy consumes the same arguments. 18 words at 0x80047EBC–0x80047F03 are borrowed from an apparently unused camera-relative XYZ helper, not a proven free RAM region. A scan of the retail resident executable plus GAME and FLUFF found no incoming direct J/JAL, relative branch or literal address into the full helper 0x80047EBC–0x80047F5B, and a nearby LUI+immediate scan found no formed pointer into it. Preceding routine returns at 0x80047EB4. Indirect entry or other overlays cannot be ruled out; this is an experimental code cave. Full original halfwords are provided, including the overwritten helper. No native data or geometry asset is redistributed.

[Exact address audit](Address_Audit.csv) · [Offline verification](Verification.txt) · [Reproduction script](verify.py)

## Recommended gameplay test

1. Flat normal singles at stock ring scale: Goldberg vs Sting, 125% X/Z. Check both widths, unchanged height against ropes, limb connections in idle, walk, run, turn and grounded poses.
2. Compare normal and rear grapples, finisher alignment, rope rebounds, turnbuckles, ring exits/entries, weapon pickup and drops. Try a CAW and CPU vs CPU.
3. Repeat with the consolidated 125% ring code; test 150% then 200% only after 125% looks correct. Record active codes, event, match type and screenshots. Do not infer higher presets, cage or World War III match collision from one successful singles test.
