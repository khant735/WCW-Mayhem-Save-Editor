# Cage apron restoration — consolidated standalone retest
21 December 2026 — USA PS1 retail SLUS-00963.

## User-reported runtime regression

Five screenshots supplied after the positioning-undo/post-recess trials (06:16:54, 06:18:17, 06:18:49, 06:19:03, 06:19:11) show the cage around the Nitro ring. A lower rail is visible near apron level, but the user reports the cage is too tall, too wide and the turnbuckle posts have not recessed sufficiently or at all. These are user-observed visual results, not measured model bounds. The screenshots also show wrestlers outside/through the cage, consistent with the experiment remaining visual-only; no restored cage collision is claimed. The exact active patch set and runtime mesh values for these screenshots have not been captured.

Earlier add-ons share executable locations (especially Y150/Y200 and Apron-Fit); applying an old scale or scale undo over Apron-Fit can leave incorrect or mixed code. Leaving the Y=-394 offset can lower the fitted cage again. This is one possible cause of the report, not a diagnosed root cause. The 32-unit post recess can also be too subtle or insufficient given unknown original rail thickness.

## Consolidated patch

Use a fresh, original USA retail MODE2/2352 BIN backup and apply only [Apron-Standalone](../patches/Mayhem-USA-Cage-Apron-Standalone.ppf). Disable any cage/position/scale/GameShark cheats, and cold boot a fresh match instead of loading a save state. Do not layer the earlier add-ons onto this version. It includes:

- The direct cage loader (ID 175).
- The full 420-byte Apron-Fit routine, replacing the entire region used by the old 150%/200% scale variants.
- Stock original position instructions and original selector-only probe bytes (explicit reset).
- Independent 32-unit inward translation of all four post assemblies and corresponding rope endpoints.

Expected in Nitro, provided the real cage header and guarded vertex descriptor match:
- World X=-950..949, Z=-949..948 (exact apron bounds).
- World minimum Y=394, **original height unchanged**, no vertical scaling.
- Post translations (-32,+32), (+32,+32), (+32,-32), (-32,-32) on X/Z respectively. Rope side anchors +/-736, endpoints +/-704; Y unchanged.

The original absolute cage height cannot be independently reported because the raw model is still unavailable. The wrapper preserves the height of the original model loaded from a clean disc, so it cannot be guaranteed to correct a model already scaled in a patched asset or old save state. If the wrapper guards reject the model, only its loader executes and the original geometry is retained. A visual mismatch after the consolidated test therefore requires RAM measurements, not arbitrary extra scaling.

[Apron-Standalone-Undo](../patches/Mayhem-USA-Cage-Apron-Standalone-Undo.ppf) restores stock bytes in all cage-related ranges, **not the user's previously layered cage state**. Both patches are 685-byte PPF1 data-only files. They do not repair raw sector EDC/ECC. No existing patch has been replaced.

## Runtime measurement

Capture a raw DuckStation RAM dump (not a save state), while the cage is visible in-game. To inspect locally, use:

    python tools/inspect_cage_runtime.py "cage-ram.bin" > cage-runtime.json

[Inspector](../tools/inspect_cage_runtime.py) reports the resident fit/recess code identities and exact hook words, the old Y position instructions, rope lookup, candidate cage vertex bounds with attached type-1 object transforms and world bounds, and each post's actual object translation and world shaft bounds. The cage signature is not unique, so attached candidates must be identified from context. No assets are written/exported. The actual original cage height can be measured independently by providing a cage-enabled RAM capture with only the direct loader, or a clean-disc geometry report from the previous inspector. With both dumps, compare original vs fitted height, X/Z envelope, and individual corner clearance.

## Verification

- Builder verified exact USA retail executable identity and component original instructions.
- 96 combinations of earlier loader/selector, Y position, scale/apron, and post add-ons all converge to the same full expected standalone EXE; standalone undo restores the stock EXE. The patch covers every byte of the earlier 150% and 200% scale routines. This does not establish runtime compatibility with arbitrary other patches or modified disc assets.
- Seven existing instruction-level fit/scale/recess tests and new synthetic RAM diagnostic test passed.
- Stock Nitro RAM diagnostic returned stock loader/position, stock rope table and zero post translations; no candidate cage. Synthetic diagnostic returned the expected fitted cage/position and identified an old 150% code body when substituted.
- No actual patched DuckStation run or real cage payload in this session. The consolidated patch is a controlled retest, not a verified fix for the reported visual problem. Post clearance still experimental; collision, animations and match rules unmodified.

SHA-256:
- Forward: 6b7ae70a8a0f68479bda0a0cedcfb26e1bb0cba5b74c33c1e4624f04296827a0
- Undo: b0f2118b7e1395b67070c9422a3d19cc83e9633792bef93a94dcc80cf9a1aa78

[Builder](../tools/build_cage_apron_standalone.py) · [Runtime diagnostic test](../tools/test_inspect_cage_runtime.py)
