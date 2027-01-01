# DBGMNU R4 standalone patch (USA retail)

The project owner confirmed that the staged R4 installation can lock and edit
all 76 presets. This release combines those exact stage bytes; it introduces
no additional gameplay modifications. Fresh standalone gameplay testing is
still recommended.

## Installation and full undo

1. Back up the unmodified USA SLUS-00963 MODE2/2352 BIN.
2. Apply [Mayhem-USA-DBGMNU-R4-Standalone.ppf](../patches/Mayhem-USA-DBGMNU-R4-Standalone.ppf) using PPF-O-Matic.
3. Cold boot the patched copy, not an old save state. Disable the fixed-address
   Secret Areas GameShark code before starting a match. SELECT opens/closes DBGMNU.
4. To revert, apply [Mayhem-USA-DBGMNU-R4-Standalone-Undo.ppf](../patches/Mayhem-USA-DBGMNU-R4-Standalone-Undo.ppf)
   to the same copy and restart. This restores stock bytes, not R3.
   It cannot undo unrelated patches or changes made by other tools.

The distributed files are PPF1 data-only patches for emulator use. No raw
sector integrity bytes are changed. The full original BIN was unavailable;
the extracted retail executable and overlays were validated using SHA-256.

| File | Bytes | SHA-256 |
|---|---:|---|
| Standalone | 2678 | `21bf96071e318a01f1c3ea91a7b5d8d7280f3c6c0cf491c4e8974d0ccd62292a` |
| Full undo | 2678 | `56fbe6bda24f28cbf559b2c93744600585d5a4e1026f8be2456a762dc9854196` |

## Verification

- Verified all five stage/undo hashes (V8E, R1, R2, R3, R4). R2 includes R1;
  R2's own undo deliberately retains R1, so the builder also verifies R1
  separately to establish a genuine stock rollback.
- Compared the standalone result with V8E + R2 + R3 + R4: exact equality.
- Consolidated overlapping stage records into sorted, non-overlapping ranges.
  Only 1702 differing bytes in the two verified retail files are changed.
- Undo restores both original files byte-for-byte; FLUFF.OVR is unchanged.
- Reapplying the forward patch is idempotent.
- 32 previous camera regression tests and 3 standalone tests passed;
  optional EDC/ECC generation was tested with synthetic raw-sector headers
  and the actual original file data. This is not a full emulator test.

## Reproduction

The original V8E patch and undo are included for historical reproducibility,
not as prerequisites for standalone installation. The builder verifies the
original files and all legacy stage hashes before generating anything.

For a user-supplied clean raw BIN, generate a separate sector-repaired pair:

```sh
python tools/build_dbgmnu_standalone_ppf.py --stages patches \
  --v8e patches/Mayhem-USA-Camera-Debug-Menu-V8E.ppf \
  --v8e-undo patches/Mayhem-USA-Camera-Debug-Menu-V8E-Undo.ppf \
  --bin "WCW Mayhem (USA).bin" --out output
```

Instead of `--bin`, provide `--exe SLUS_009.63 --game GAME.OVR --fluff FLUFF.OVR`
to reproduce the distributed data-only pair. The optional full-BIN mode
verifies the original sector integrity, and recomputes the affected sectors'
EDC/ECC after composing the final changes. Its separate undo includes the
original integrity bytes. Never use the data-only undo on the ECC patch.

See [R4 controls and technical research](camera-resident-r4.md) for details.

## World War III compatibility (2027-01-01)

The owner confirmed the standalone DBGMNU camera patch is incompatible with the World War III three-ring GameShark stack: the additional rings disappear. An extracted-file comparison of the 1702 changed bytes against the existing WW3 and single-ring address audits found no direct overlap; the cause is unverified (heap reservation or cheat application interaction are hypotheses only). Do not combine these for the initial test. Use the separate [V7 GameShark-only diagnostic](world-war-iii-gameplay-v7/README.md) on clean retail instead.
