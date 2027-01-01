# World War III Gameplay V14 — multiplayer allocation diagnostics (100%, USA retail)

2027-01-01. **Diagnostic, not a confirmed multiplayer fix.** The owner confirms V13 Complete No CAM HUD works in singles and ring 3 rope exits work. Practice difficulty intentionally disables native attacks; Easy, Medium and Hard re-enable them, and no AI difficulty override is needed. Handicap, Triangle, Four Way Dance, Battle Royal and Tag Team with different wrestlers crash before entrances. Four Bam Bam Bigelows and four Goldbergs using Doppelganger load. Four distinct wrestlers (Eddy Guerrero, Juventud Guerrera, La Parka, Psychosis), sharing identical direct music selector #22 (hex 16), crash. This makes unique asset residency a stronger suspect than entrance track selection; it does not prove out-of-memory.

## Test one preset at a time
Use clean USA retail SLUS-00963, 100%, WW3 event 0D, no other WW3 cheats, DBGMNU or save states. Cold boot each time. Test the same four distinct wrestlers. Capture a RAM dump immediately after any crash; if possible capture CPU PC, EPC and exception cause from DuckStation debugger. No in-game HUD or AI diagnostic is included. 
1. [V14 allocator diagnostic Complete](GS_100_Complete_WW3_V14_Allocator_Diagnostic.txt) — exact V13 No CAM HUD plus 62 writes logging the first failed native WW3 allocation. Does not attempt to fix allocation failure.
2. [V14 no extra ropes diagnostic Complete](GS_100_Complete_WW3_V14_No_Extra_Ropes_Diagnostic.txt) — same diagnostic but omits all 144 visual static-rope clone writes. The extra ring mats/posts, layout, arena and gameplay code remain; ring 1 ropes remain visible. Rings 2/3 will have no static ropes rendered, but their previous gameplay collision code remains. Intended for isolating memory pressure, not normal gameplay.
3. If possible compare the same four-person lineup in an unmodified single-ring WW3 match, and compare the failed RAM dump with a successful four-Goldberg run using test 1.

[Additional diagnostic only](GS_100_WW3_V14_Allocator_Diagnostic_Additional.txt) for V13 No CAM HUD (not alongside either Complete), [diagnostic rollback](GS_Rollback_WW3_V14_Allocator_Diagnostic.txt), [stock restoration](GS_Restore_Stock_WW3_V14.txt). For rollback from test 2, disable it and cold boot with the normal V13 No CAM HUD preset; the diagnostic rollback alone does not re-enable the extra ropes.

## Native trace and measured headroom

Native allocator 80071ED8 chooses heap descriptor via table 800AE1A0 (flags & 15), aligns the request, and calls 80071780 or 800717E4 to find a free block. At 80071FCC, the original **12000044** (beq s0,zero,800720E0) selects the failed path returning zero. Original delay slot 02602021 sets a0 to the heap descriptor. Native object allocation 800440F8 calls this allocator and explicitly BREAKs at 8004412C if it returns zero. Other callers may recover or dereference null instead; no crash PC captured yet.

The previously supplied successful *two-wrestler* RAM dump (not a four-wrestler/crash dump) contains main heap descriptor 800FDB18 (indices 0 and 1 alias). Its free list, sentinel descriptor+0x10 and next links at free block+0x10, has seven valid free blocks (signature 4246), 65,800 bytes free by sum of their stored size fields, largest 42,112 bytes. Scene object list capacity 800, occupied 144. These are snapshot values, not match-load peak or failure figures. The allocator adds alignment/metadata, so payload headroom may be lower. The original arena plus all clone rings is a plausible memory-pressure issue. Extra static ropes alone request 24 x (500 + 1072) = 37,728 payload bytes, plus allocator overhead. Omitting them does not guarantee sufficient contiguous space. Existing mat models and packet ownership remain separate; sharing mutable GPU packets or model pointers is unsafe without deeper ownership changes.

## RAM failure log (little endian u32)

Hook 80071FCC redirects only its taken failure branch to 80059BC0 (new word 12009EFC); delay slot, success fallthrough, native failure return and allocator behavior are unchanged. Diagnostic checks event 0D and records only the first such failure; this could be a recoverable failure before the actual crash. No log initialization writes in the cheat, so marker persists from the running match until a cold boot. It reuses part of the previously scanned, now removed V8 HUD helper; no overlap with V13 No CAM HUD, no direct references from the remaining patched code or the three retail files detected. Indirect references cannot be ruled out.

| Address | Meaning |
|---|---|
| 80059C60 | 00005741 = captured failure marker; any other value = no captured failure |
| 80059C64 | native requested payload bytes (s6) |
| 80059C68 | allocator aligned search size (s1) |
| 80059C6C | allocator flags (s2); low nibble selects heap |
| 80059C70 | heap descriptor (s3) |
| 80059C74 | allocation name pointer (s7) |
| 80059C78 | original allocator caller return address (saved stack+40) |
| 80059C7C | allocator stack pointer |
| 80059C80 | first free-block pointer (descriptor+20) |
| 80059C84 | last free-block pointer (descriptor+24) |

For successful/failed tests the entire PS1 RAM dump is more useful than the ten words alone. If marker is absent, do not infer no memory issue: allocator corruption, GPU/VRAM, other memory pools, or unrelated errors remain possible. If marker exists, trace caller at saved return address minus 8 and compare request against free-list sizes.

## Offline verification
Reacquired original retail SLUS, GAME and FLUFF; SHA-256 matches existing V13 documentation. 1,024 delayed-load/branch replay cases cover native success and failure, all 256 event bytes, blank/latched log, and native delay-slot preservation. Full and reduced variants retain 317 overlay guards; exactly 144 static-rope clone writes removed in reduced only. All 3,315 original V13 No CAM HUD writes validated against previously published stock restoration and original native binaries. 62 new halfword writes; full stock restore includes captured-data region and all V13 addresses (3,931 writes). All original values verified. No emulator gameplay performed here. No copyrighted game binaries or private RAM dump distributed. 
Reproduce with [v14.py](v14.py), v7 d.py, original retail binary files, V13 No CAM HUD as v13.txt, V13 Stock as v13stock.txt and visual V3 100% Static Ropes as ropes.txt. Run python v14.py. This version is an isolation/measurement step toward memory optimisation; multiplayer camera, AI, match rules and collision still need runtime testing with 3–4 unique wrestlers.
