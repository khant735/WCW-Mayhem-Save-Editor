# 2026-12-28 — PMC animation identification and comparison (WIP)

## Usage

Mount either supported PS1 revision, select a model and a PMC record, and
open Animation Diagnostics (F8). Refresh snapshot calculates CRC32 and
SHA-256 of the entire selected bank and its selected record (the exact
byte extent, including footer and padding but excluding the directory).
The selected record is decoded again independently of active playback,
so a prop or paired preview cannot accidentally supply the fingerprint.
Exact key timestamps, rotation, root, and combined decoded SHA-256
fingerprints are included. The original 30-tick clock and pose renderer
are unchanged.

**Find matching PMC records** scans the existing mounted `DATA.BIG` index
and explicitly imported PMC banks, not the filesystem or the internet.
It excludes only the selected directory row, preserves aliases and
duplicates, and reports counts for all five match tiers (100 displayed
rows per tier, with a count of any omitted rows). Checks run on demand
on the UI thread, not every frame; pause motion if needed. Invalid
entries, rejected banks and candidate decode errors are counted. The
cheap prefilter checks duration and key counts before decoding. Each
candidate lists its mode and whether it matches, exact timestamp equality,
and max absolute component deltas.

### Evidence tiers

1. Exact stored bytes and exact decoded signed keys/timestamps.
2. Exact stored bytes only (different decoded keys under a profile).
3. Exact decoded signed keys/timestamps but different stored bytes.
4. Near decoded keys: equal timestamps, absolute per-component rotation
   differences no greater than 16 PSX angle units (4096 per revolution),
   and root differences no greater than 2 stored native units. These
   thresholds are heuristics, not a learned or verified motion equivalence.
5. Duration and decoded key-count match only. Mode equality is separately
   displayed, never made a requirement: layout 1 mode 2 and layout 0 mode
   0 can be candidates despite distinct encodings.

The search compares bytes and key arrays directly, not merely hashes.
The version-1 canonical encoding contains domain tags PMCT/PMCR/PMCP
and version byte 1, with one-byte duration/key counts and timestamps;
rotation samples are in decoded joint/axis order and root samples in
stored XYZ order, signed 16-bit little-endian. The combined PMCD v1
digest hashes the three domain-tagged streams concatenated in that
order. IDs, labels, offsets, modes, entity names and compiler-native
floating-point representations are deliberately excluded. Angles are
not normalized modulo 4096: equality means equality of signed decoder
outputs (including interpolation-sign semantics), not just endpoint
orientation. Root travel preview, contact offsets and scene transforms
are not part of the digest. Identical decoded fingerprints under a
fallback or empirical alternate decoder remain provisional.

### Full inventory / cross-revision comparison

In Windows Command Prompt (or a POSIX shell), use the audit executable
directly on each disc image:

```
MayhemPmcAudit --fingerprints retail.cue > retail-pmc.txt
MayhemPmcAudit --fingerprints prototype.ccd > prototype-pmc.txt
```

Or use extracted archives and their corresponding executables:

```
MayhemPmcAudit --fingerprints --exe SLUS_009.63 retail/DATA.BIG > retail-pmc.txt
MayhemPmcAudit --fingerprints --prototype-exe PSX.EXE prototype/DATA.BIG > prototype-pmc.txt
```

The tagged TSV lines PMC_BANK_V1 and PMC_RECORD_V1 contain checksums,
revision, executable anchor/scale flags, channel map, bank name, row,
ID, label, layout, offset, byte length, duration, rotation/root counts,
mode and hashes. PMC_RAW_ONLY_V1 identifies structurally valid records
whose decoder failed (not candidates in decoded comparisons).
The logs also retain error messages and audit totals. Preserve the
original logs with provenance. Nonzero exit status indicates failures.

Python 3 comparison (no dependencies):

```
python tools/compare_pmc_fingerprints.py retail-pmc.txt prototype-pmc.txt > matches.tsv
python tools/compare_pmc_fingerprints.py retail-pmc.txt prototype-pmc.txt --bank base_pw.pmc --row 116 --include-metadata > walk-back.tsv
```

The first command lists raw/decoded hash matches across all decoded
rows; the second includes weaker duration/count candidates for a
selected row. The comparison labels hash evidence explicitly and
does not claim direct byte equality or near-key equivalence across
logs. Exact matches do not imply equal native gameplay state, action,
response role or chain. Same hash across revisions does not imply the
same native ID namespace.

## Candidate reference cases from user diagnostics

These are user-supplied retail viewer observations. Actual byte/hash
values, key timestamps and native execution have not been acquired
in this session.

| Bank / row | Label / native ID | Ticks | Rotation / root keys | Mode | Candidate |
|---|---|---:|---|---:|---|
| anim01 #95 | none | 22 | 8 / 8 | 2 | Visual walking backwards |
| base_pw #116 | WLKBWD / 112 | 22 | 8 / 8 | 0 | Walking backwards |
| anim01 #96 | none | 22 | 7 / 7 | 2 | Visual walking forwards |
| base_pw #117 | WLKFWD / 113 | 22 | 7 / 7 | 0 | Walking forwards |
| WS_pw #91 / ST_pw #91 | MLTDWN / 223 | 138 | 49 / 49 | 254 | Scorpion Death Lock roster title; Meltdown CAW title |
| WR_pw #87 | MLTDWN / 223 | 138 | 49 / 49 | 254 | Meltdown roster and CAW title |

For the walking pairs, the reported sizes are respectively 728/648
and 700/612 bytes. Raw bytes therefore cannot be identical. Matching
timestamps, rotations and root trajectories are the next evidence,
not a row offset extrapolation. The three MLTDWN records have equal
reported size (2104 bytes), key counts, ID, mode and duration; that
does not establish even binary equivalence without hashes/byte checks.

The user also reported Hogan HH 237/238 PWRSLAM (RUNNING LEG DROP
roster vs RUNNING PWRSLAM CAW), Goldberg GO 222/221 PWRSLAM
(JACKHAMMER), Hall SH 225/226 PWRBOMB (OUTSIDER'S EDGE), Nash KN
232/231 PWRBOMB (JACKKNIFE POWERBOMB), DDP DP 202/201 DIAMCUT, and
Rey RM 220/219 HURAA/HURAA_D. Different advertised and directory
names alone do not establish erroneous selection; paired responses
must be traced and visually validated independently. No assignments
or native states are changed. The five legacy/alternate banks remain
eligible for scans, without assuming a wrestler identity.

## Validation / limits

Synthetic C++ tests cover standard SHA-256 and CRC32 vectors, exact
and different-ID records, matching keys under dissimilar compact/
numbered layouts and modes, distinct component hashes, metadata-only
false matches, near threshold, rejection, scan accounting, and
unchanged inputs. The portable PMC regression suites (motion,
catalogue, diagnostics, weapon, scene, identification) passed.
A generated BIGF archive with three wholly artificial PMC banks was
used to exercise the portable audit and cross-log comparison,
yielding one raw+decoded, one decoded-only, and one metadata-only
match for the target. A Windows no-disc GUI smoke test now also
checks the new search button; see CI for the Windows result.

Original retail/prototype `DATA.BIG` and disc images were not available
in the local workspace or a matching accessible Google Drive search.
The previously documented 5,556 retail and 5,550 prototype record
counts are historical, not a new checksum census. No original game
binary has been altered or distributed. No claim of corrected native
animation selection, contact, state or chaining is made here.
