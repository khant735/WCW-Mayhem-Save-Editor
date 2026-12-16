# USA password and unlock research — 2026-12-16

Source: original WCW Mayhem USA disc, SLUS_009.63, FLUFF.OVR at LBA 112808. Extracted Mode 2 Form 1 user data (2048 bytes at sector offset 24). Overlay base 0x800B08E0, corroborated by internal absolute pointers.

## Password tables

Two parallel arrays of ten little-endian 32-bit pointers begin at overlay offsets 0x37664 and 0x3768C (RAM 0x800E7F44 and 0x800E7F6C). The matching indices establish the following static password/message associations, in table order. Runtime effects are not yet tested.

| Index | Password | String offset | Associated message |
|---|---|---|---|
| 0 | CBCKRMS | 0x2DE4 | SPECIAL AREA SELECT ENABLED |
| 1 | PLYHDNGYS | 0x2DD8 | HIDDEN WRESTLERS UNLOCKED |
| 2 | CHT4DBST | 0x2DCC | QUEST CHEAT ENABLED |
| 3 | DPLGNGRS | 0x2DC0 | DOPPLEGANGER SELECT ENABLED |
| 4 | PLYNTRCLSC | 0x2DB4 | CLASSIC NITRO SETTING |
| 5 | PRNTMMNTM | 0x2DA8 | MOMENTUM PRINT ENABLED |
| 6 | PRNTSTMN | 0x2D9C | STAMINA PRINT ENABLED |
| 7 | MKSPRCWS | 0x2D90 | BIONIC CREATED WRESTLERS |
| 8 | NGGDYNLN | 0x2D84 | TESTCASE1 UNLOCKED |
| 9 | MSKDLTLRY | 0x2D78 | MASKED LITTLE REY ENABLED |

The word immediately preceding the password array at 0x37660 is 10; its role is not yet verified. The character data following the message array begins at 0x376B4.

## Menu and progression evidence

- 0x105C: PAY-PER-VIEW PASSWORD; pointer at 0x34E14.
- 0x1E44: password entry controls, including case toggle, insert, delete and repeat last character.
- 0x31E0: ppvpass.tim; 0x31F4: INVALID PASSWORD ENTRY.
- 0x3230: GET THE LATEST PASSWORDS AT; EA and WCW website strings follow.
- 0x2F58–0x2FD9: congratulations for playing in all backstage areas, unlock Chris "Lionheart" Jericho, and prompt to save to memory card.
- 0x5570–0x560C: Easy, Medium, Hard and Quest for the Best hidden-wrestler unlock hints.

## Next trace

Locate generated C/MIPS references to 0x800E7F44 and 0x800E7F6C, identify comparison and dispatch routines, trace each state write, distinguish persistent unlocks from session-only cheats, and separately investigate encoded PPV event passwords. The ten plaintext codes do not establish the full PPV password algorithm. No generated C archive was inspected in this pass; evidence is direct binary extraction. No save offsets or runtime effects are claimed yet.
