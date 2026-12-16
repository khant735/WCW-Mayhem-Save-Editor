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
