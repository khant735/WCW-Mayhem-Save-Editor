# Complete 100% World War III V7 camera diagnostic
     
USA retail SLUS-00963 · GameShark only · 2027-01-01

[Complete diagnostic](GS_100_Complete_WW3_V7_Diagnostic.txt) · [Restore stock](GS_Restore_Stock_From_100_Complete_WW3_V7_Diagnostic.txt) · [Combined address audit](Complete_100_Diagnostic_Address_Audit.csv)

Use one cheat entry on a cold boot of the **unmodified** USA retail image. Disable every other WW3 code, single-ring/resizer code, wrestler scaler and DBGMNU PPF. This is the complete 100% stack; do not enable its individual components separately.

| Included | Halfword writes | Conditional guards |
|---|---:|---:|
| Final visual placement V3 | 404 | 0 |
| Gameplay Travel V1 | 45 | 45 |
| Gameplay V2 apron collision | 158 | 2 |
| Gameplay V3 ring entry | 522 | 56 |
| Gameplay V4 Complete (exit/corners, camera and optional ropes) | 422 | 32 |
| V7 live camera HUD | 232 | 62 |
| **Total** | **1783** | **197** |

V4 Complete explicitly includes its optional 42-write rebound/rope module, as requested. V5, V6, V5 optional landing and V7 preset lock are excluded. The HUD will report native preset IDs and camera/actor coordinates; this is not a fix for the unstable ring 3 camera.

## Consolidation and verification

The published V1 complete travel entry already includes all 404 visual V3 writes, with identical values and guards. Its stock restoration also matches the visual V3 restoration exactly at those addresses. Therefore use the V1 complete entry once, followed by Gameplay V2, V3, V4 Complete and HUD. No other duplicate destinations or conflicting writes exist. Every included source block is preserved verbatim except for normalizing the final newline; the restoration is composed of the matching published undo blocks in reverse module order, preserving their internal line order. Every write in both files was independently matched with the earlier published address audit for the corresponding module (retail and modified value). All conditional D00B08E0 0006 guards and their following writes remain paired in both files, and no write targets the guard address. Simulated execution with GAME overlay signature 0006 applied and restored 1783 halfwords; with a nonmatching signature BEEF it applied and restored only 1586 unguarded halfwords. These are static/byte-map tests, not emulator gameplay or a fresh original-binary disassembly. The source audits were previously verified offline against the retail files.

Each file is 1980 lines (1783 write lines and 197 guard lines), 27720 bytes. The source files were fetched at commit `fb07c74982e5ccc6cba49023a65c89d7163fdcff`:

| Module | Published code | Published restore |
|---|---|---|
| visual | [GS_100_Complete_V3.txt](../world-war-iii-v3/GS_100_Complete_V3.txt) (`f4e244b1db00f4010f8474e19c74fb4afde53394`) | [GS_Restore_Complete_WW3.txt](../world-war-iii-v3/GS_Restore_Complete_WW3.txt) (`deda1c21d405dca4c8d5477c827684a2a668e08d`) |
| travel | [GS_100_Complete_WW3_V3_Travel.txt](../world-war-iii-gameplay-v1/GS_100_Complete_WW3_V3_Travel.txt) (`0b4545fa307e48fc9d9b8e15b1b3eeb1bfd62076`) | [GS_Restore_Stock_From_100_Complete.txt](../world-war-iii-gameplay-v1/GS_Restore_Stock_From_100_Complete.txt) (`b85b093e36fdfc6e768a8b73342d928b67ed4e67`) |
| v2 | [GS_100_WW3_Apron_Collision.txt](../world-war-iii-gameplay-v2/GS_100_WW3_Apron_Collision.txt) (`63d0584656e843d3891e7f4be44d0d85fa1e0a71`) | [GS_Restore_WW3_Apron_Collision.txt](../world-war-iii-gameplay-v2/GS_Restore_WW3_Apron_Collision.txt) (`f8d970239c65e0a50407b519f4e4170f7a53da88`) |
| v3 | [GS_100_WW3_Ring_Entry.txt](../world-war-iii-gameplay-v3/GS_100_WW3_Ring_Entry.txt) (`6b0372e460dfdb2894fe7910c723825142a3158b`) | [GS_Restore_WW3_Ring_Entry.txt](../world-war-iii-gameplay-v3/GS_Restore_WW3_Ring_Entry.txt) (`2dcb3dff560702b0ace65458ceac464d69acbf68`) |
| v4 | [GS_100_WW3_V4_Complete.txt](../world-war-iii-gameplay-v4/GS_100_WW3_V4_Complete.txt) (`932c8e20c53c3c2b609d7dd57714a106a04313c2`) | [GS_Restore_WW3_V4_Complete.txt](../world-war-iii-gameplay-v4/GS_Restore_WW3_V4_Complete.txt) (`246d19e0e8e5c8f0381994833dbe3231cfb31cd9`) |
| v7 | [GS_WW3_V7_HUD.txt](../world-war-iii-gameplay-v7/GS_WW3_V7_HUD.txt) (`64c9bb43c96f4efed6f998c626b5fd77c8b71516`) | [GS_Restore_WW3_V7_HUD.txt](../world-war-iii-gameplay-v7/GS_Restore_WW3_V7_HUD.txt) (`ab810454d0eab382aa7e630300f9f3b131df5a1f`) |

To undo, disable the complete forward cheat before enabling the complete restore; disable restoration afterward and cold boot. Cold booting with all cheats disabled also reloads stock code. No PPF patch is included. See [HUD-only experimental research](README.md) for the fields and recommended gameplay comparisons.
