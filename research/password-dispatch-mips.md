# Password dispatch — USA SLUS_009.63
Verified by extracting FLUFF.OVR from original BIN at LBA 112808, sector payload offset 24, 2048 bytes per sector. Base 0x800B08E0. Static MIPS trace, not runtime tested.

Password loop at overlay 0x123AC–0x1255C. Loads password table 0x800E7F44, calls 0x8005D580 (length candidate), 0x8005D560 (bounded copy candidate), terminates local buffer, calls 0x8005D500 (comparison candidate), branches on nonzero result. This suggests prefix matching, not yet runtime verified. Jump table overlay 0x3508 / RAM 0x800B3DE8. Confirmation table loaded at 0x124F4. Loop bound ten.

| Index | Password | Handler overlay offset | Effect |
|---|---|---|---|
|0|CBCKRMS|0x12420| *(u32*)(*(u32*)(s6+0x94)+0xF8) OR= 5 |
|1|PLYHDNGYS|0x1243C|0x8009CFB4 OR= 0x100|
|2|CHT4DBST|0x12448|0x8009CFB4 OR= 0x200|
|3|DPLGNGRS|0x12454|0x8009CFB4 OR= 0x400|
|4|PLYNTRCLSC|0x12460|0x8009CFB4 OR= 0x800|
|5|PRNTMMNTM|0x1246C|0x8009CFB4 OR= 0x1000|
|6|PRNTSTMN|0x12478|0x8009CFB4 OR= 0x2000|
|7|MKSPRCWS|0x12484|0x8009CFB4 OR= 0x4000|
|8|NGGDYNLN|0x12498|Multiple writes, see below|
|9|MSKDLTLRY|0x12490|u8[0x8009ED02]=0|

Shared flag address derived from LUI 0x800A, ADDIU -0x3BA0, displacement 0xB54. Common store at overlay 0x124DC. NGGDYNLN writes u8[0x8009ECF7]=4, u8[0x8009ECD9]=3, u8[0x8009ED0C]=2, u8[0x8009ED0F]=1, u16[0x8008B31C]=100, u16[0x8008B322]=105, and ORs 0x20000 into shared flag. Values' gameplay meanings remain unknown.

Character table address 0x800E7F94 is referenced at overlay offsets 0xE248, 0xE344, 0xE440, 0xE6B0, 0xEAC8, 0xF150.

## Limitations
No runtime test, no save persistence established, no generated C archive available in current local workspace. The separate PPV algorithm remains untraced. Next: cross-reference flag readers in SLUS_009.63, GAME.OVR and FLUFF.OVR, trace save serialization and compare equivalent Backstage Assault routines.


## 2026-12-20 correction: persistent GameShark write unsafe across overlays

The earlier 300E5990 0025 code is **withdrawn as an always-on cheat**. User reports Bret Hart entrance returns to normal with it off. In the disabled menu RAM capture, the word at 0x800E5990 is 0x00040020, with the FLUFF settings pointer at 0x800E7CDC equal to 0x800E5898. The matching original FLUFF.OVR bytes are at 0x350B0 and pointer offset 0x373FC. In the slow gameplay dump, GAME.OVR is loaded, the pointer at 0x800E7CDC is zero, and the word at the old menu location is 0x090E5425. In older clean Nitro gameplay the same address contains 0x34767468, again with pointer zero. The snapshots use different match phases, so the exact expected byte for slow.bin is not established; however the constant 0x25 at a gameplay-reused address strongly supports an unintended continuous write. Do not claim that its exact gameplay data structure or all AI regression causes are established.

Replacement test: change ONLY the original FLUFF.OVR static menu default at 0x350B0 from 0x20 to 0x25, equivalent to setting bits 0 and 2 of the existing word. FLUFF overlay LBA 112808, raw 2352 offset 265573928. The verified original and revised overlays differ at exactly one byte, and undo restores the whole original overlay. GAME.OVR is unmodified. PPF files are data-only emulator-test variants (62 bytes each); full BIN builder supports parity repair and matching undo. No guarantee of permanent unlock until tested in-game after a match. Disable fixed-address GameShark, use a clean image and restart. No camera patch needed to test this default.

Forward SHA-256 8164519dc3b312fd908baaf448b13db541bcba8d872f2ef6b12c32484e946ec0; undo SHA-256 91f225f1b64013502780bb7e6e7e78be4cb16d821b2ae81817bfd300da68f228.
