# WCW Mayhem — full-recording audio similarity audit
**31 December 2026 | Revised vgmstream r2168-only ASF decoding | Prototype + USA retail PlayStation archives versus WCW Mayhem: The Music FLAC CD collection**

## Scope and completion
- Sources: the two user-supplied original archives `ZZMUSIC.BIG` and `p-ZZMUSIC.BIG`, and the supplied 26-track FLAC CD collection.
- Both containers enumerated exactly 26 EA SCHl ASF entries, 52 total. There were 28 distinct encoded byte streams and 26 distinct decoded stereo PCM streams. Identical PCM aliases were analyzed once, then expanded to all original filenames and versions.
- All 26 game streams (32.88 minutes) and all 26 CD tracks (61.55 minutes) were analyzed end-to-end, 94.43 minutes of distinct input. No sampled-only or fingerprint-only comparison was used.
- Coverage: 676 distinct ASF–FLAC pair comparisons plus 325 ASF–ASF and 325 FLAC–FLAC, 1,326 distinct total pair comparisons. The cross-format output also expands to 1,352 original ASF-entry × FLAC combinations.
- All 52 ASF entries were independently decoded using official vgmstream CLI r2168 and matched the sample counts declared in their EA headers. The full analysis was regenerated from those WAV-derived PCM samples. The 26 FLACs were decoded successfully.
- No original source files were modified. No copyrighted audio, reconstructed music, or waveform exports are included in this analysis bundle.

## Principal results
The following are supported matches of recorded material, not identical files. The album may contain a different intro, edit, length, mix, fade or playback rate. “4s mean |r|” is the duration-weighted mean of absolute normalized waveform correlations for sequential windows covering the entire shorter input. “Coverage” is the fraction of the shorter input in windows with |r| ≥ 0.30 after local rate/offset optimization; it is not a probability. Spectral score is the initial whole-track aligned spectral/chroma combination (0.65 spectral + 0.35 chroma). All three measurements are useful together.

| Game ASF | Album track | Spectral score | 4s mean | Coverage | Evidence |
|---|---|---:|---:|---:|---|
| wolfpac.asf | 20 — Kevin Nash / Wolfpac Theme | 0.888 | 0.760 | 87.3% | High: same recorded material with different intro/length |
| m01fcn00.asf | 20 — Kevin Nash / Wolfpac Theme | 0.882 | 0.743 | 87.3% | High: shorter in-game version of same material |
| m0039wr0.asf | 11 — Sting Theme | 0.772 | 0.737 | 84.1% | High: long same-rate match, changed ending |
| m0027wr0.asf | 07 — Macho Man Randy Savage / What up Mach | 0.482 | 0.796 | 100% | High: local offsets reveal rearranged/repeated parts |
| m0025wr0.asf | 13 — Buff Bagwell / Buff Daddy | 0.483 | 0.648 | 77.8% | High: modified structure, repeated material |
| m0015wr0.asf (both revisions) | 05 — Goldberg / Invasion | 0.401 | 0.390 | 57.7% | High: shared recorded material after speed correction; substantial edits |
| m0012wr0.asf | 09 — Diamond Dallas Page / Self High Five | 0.344 | 0.213 | 14.6% | Partial match only: independently verified shared audio, not a proven complete recording match |
| m0030wr0.asf | 14 — Limp Bizkit feat. Everlast / Faith (Remix) | 0.235 | 0.326 | See detail | Low-band rhythmic likeness only, not accepted as a song match |

Other cross-format pairings did not establish a whole-recording or comparably convincing partial shared-recording match under this methodology. Their results are included in the complete tables, rather than suppressed or assigned names by guesswork. Very short speech/interlude tracks can produce incidental high feature scores.

### Goldberg / Invasion: non-obvious varispeed match
At native alignment the raw correlation was only about 0.015. After increasing the CD query duration by approximately 1.09405, multiple contiguous sections became strongly correlated. From CD time 8–28 s, the matched game starts progressed approximately 3.075, 7.451, 11.828, 16.204 and 20.581 s, exactly consistent with the same speed-adjusted recording. The five four-second waveform correlations were about −0.758, −0.811, −0.767, −0.791 and −0.810; independent mid-band correlations were 0.720–0.905 in magnitude. The later sections are weaker/rearranged and the intros/endings do not align equally well.

The game audio runs at approximately **91.4% of the CD playback speed** (8.6% slower), equivalent to a duration factor of 1.094, and to roughly −1.56 semitones (−156 cents) if the speed and pitch are coupled. The coarse independent chroma alignment found −2 semitones, consistent with the varispeed estimate at semitone resolution. The BPM estimates also agree: CD 60.72 (or 121.44 at double time) and game 55.39 (or 110.78 at double time). This demonstrates why a fixed-rate fingerprint or waveform comparison alone would miss the relationship. Not all of either track is an identical performance/mix.

### Wolfpac, Sting, Savage and Buff Daddy
- Wolfpac: the CD has about 6.95 seconds of material before the game-aligned portion. The long `wolfpac.asf` is 139.4 s; `m01fcn00.asf` is 64.57 s and strongly matches the opening portion of the long version. The CD is 62.76 s. The strong 200–1000 Hz correlation across the contiguous matching region is substantial, with high-band support, not solely rhythmic likeness.
- Sting: `m0039wr0.asf` is 66.61 s versus CD 76.24 s. The main matched region begins about 3.60 s into the CD; 56 s of game windows are strongly correlated, with small timing drift and a different tail. Fine constant rate search estimates 0.9999 query duration scale, essentially the same speed.
- Savage: CD 54.33 s versus game 76.62 s. Distinct CD sections align to game offsets near 0.43, 15.29, 29.32, 37.32 and 45.32 s (8 s block search); the best local offsets do not follow one single constant displacement. This supports edit/rearrangement, with strong same-speed waveform evidence.
- Buff Daddy: CD and game are approximately 71.97 s and 72.57 s; CD windows switch offsets across the game arrangement. Strong locally aligned correlations reach about 0.90 at native speed. A fixed whole-track alignment underestimates the connection.

### DDP: partial rather than whole-track match
The CD and game both estimate about 110 BPM. CD 20–24 s matches game near 5.28 s, with 4-second waveform correlation about 0.504 and independent 200–1000 Hz and 1–4 kHz correlations ~0.653 and ~0.540. A broader 8-second CD region (16–24 s) matches game near 1.28 s at |r| 0.330. Other sections are markedly less similar. This supports shared recorded material, possibly a different mix or rearrangement, not a verified same full-track recording. Further source versions would be needed to resolve it.

### Faith (Remix): avoid a false positive
After a ~0.979 timescale correction, `m0030wr0.asf` and CD 14 exhibit moderate ~0.326 mean local waveform likeness. BPM is about 93.66 vs 95.88 (CD half-time estimate 47.94 doubled). However, the matching offsets scatter across the album track; at a common midrange-aligned lag the mean absolute correlations in 55–200 Hz, 200–1000 Hz, and 1–4 kHz are 0.247, 0.076, 0.006 respectively. Combined chroma/spectral evidence remains weak. This is consistent with a shared rhythmic/bass pattern or similar production, not compelling proof of a shared complete recording or even a confirmed sample.

## BPM estimates for principal matches
Tempo is estimated from overlapping 20-second onset-autocorrelation windows every 10 seconds, with all windows' candidate peaks retained in the CSV. Half/double-time ambiguity is normal; quantiles are based on usable window peaks octave-folded to the median. Short or speech-heavy tracks have less reliable estimates.

| ASF | Game BPM median (p10–p90) | CD BPM median (p10–p90) |
|---|---:|---:|
| wolfpac | 91.93 (91.80–92.10) | 91.78 (91.66–92.04) |
| m01fcn00 | 91.94 (91.71–92.00) | 91.78 (91.66–92.04) |
| m0039wr0 | 138.33 (133.08–149.99) | 134.14 (97.26–143.25) |
| m0027wr0 | 75.16 (71.08–78.69), or ~150.32 | 150.40 (146.32–152.00), or ~75.20 |
| m0025wr0 | 123.28 (123.17–123.46) | 123.09 (122.65–123.28) |
| m0015wr0 | 55.39 (55.32–55.49), or ~110.78 | 60.72 (60.56–60.96), or ~121.44 |
| m0012wr0 | 110.11 (109.90–110.41) | 110.18 (109.64–133.59) |
| m0030wr0 | 93.66 (93.62–93.77) | 47.94 (47.77–48.05), or ~95.88 |

## Internal game archive relationships
- Prototype and retail `m0015wr0.asf`: 1,625,036 vs 1,621,144 stereo frames at 22,050 Hz. Identical through frame 1,621,115; only the final 28 overlapping frames differ. The prototype is 3,892 frames (0.176508 s) longer. Native overlapping stereo correlation 0.9999999998.
- Prototype and retail `m03fcn00.asf`: both have 1,516,312 frames; native stereo correlation 0.995257. 666,099 frames have at least one different channel sample; regression gain retail vs prototype ~0.972 (~−0.25 dB). This is a substantially similar recording with encoding/level differences, not a bit-perfect duplicate; precise cause is not established.
- `m01fcn00.asf` versus `wolfpac.asf`: 64.57 s vs 139.40 s; fixed-rate whole-overlap waveform correlation 0.950; adaptive mean |r| 0.944, essentially full coverage for the shorter version.
- `mayhem_w.asf` versus `mayhemfe.asf`: 68.25 vs 97.98 s. Same recording sections are reordered or repeated. Adaptive waveform mean |r| ~0.707 and 70.3% strong query coverage.
- `nitro.asf` and `nitrofe.asf`: bit-identical decoded PCM in both revisions despite encoded file differences.
- `thunder.asf` and `thunderf.asf`: bit-identical decoded PCM in both revisions despite encoded file differences.
- No other internal game pair reached the same evidence level. The FLAC–FLAC comparison was also performed; it did not establish another same-recording relationship.

## Decoder validation and methodology
The FFmpeg EA demuxer recognized the PS ADPCM input but, for the tested file, interpreted channel blocks incorrectly despite yielding the correct sample count. Its channel-0 correlation against the archived reference was approximately 0.0113, making it unsuitable for the ASF decoding step.

Official vgmstream CLI r2168 was used for **every ASF input**, at the original 22050 Hz stereo rate, with command `vgmstream-cli -i -W 1 -o output.wav input.asf`. This produces native PCM16 WAV and ignores loop instructions, playing the entire stream once. All four archived vgmstream r2168 WAVs (both versions of m0015wr0 and m03fcn00) matched this decode **sample-for-sample**; all 52 header-declared sample counts were verified. Compared with the superseded custom-decoder audit, 44 ASF entries are sample-identical and eight entries differ slightly (four distinct tracks, duplicated across prototype and retail). The entire comparison was regenerated from the vgmstream output; the previous alternate decode is not used as an analysis input. Full byte/PCM hashes were retained only for deduplication/provenance, not for musical matching. FFmpeg was used for FLAC decoding only.

For each distinct recording:
1. Decoded full native PCM; downmixed and resampled to common 11,025 Hz for matched-band time-frequency comparisons. No external audio was added.
2. 2,048-point Hann-window FFT with ~20 ms hop over the complete signal; 48 log-spaced spectral bands, flux/onset, envelope, 16 grouped band fluctuations, and 12-bin chroma; robust per-track normalization. A 5 Hz coarse representation averages all frames, not selected snippets.
3. Per pair, exhaustive time-lag correlation of the whole shorter recording across the longer recording, with at least 70% overlap relative to the shorter transformed signal. Search duration factors 0.667–1.5 at multiple steps, including 0.8–1.25 in 0.025 increments; test all 12 chroma offsets at every tested factor. The reported global score is not a confidence percentage.
4. Full time-by-time similarity matrix and gap-penalized local alignment, detecting edits, inserted/deleted sections, and nonuniform duration changes. Independent native-rate band-limited waveform cross-correlation for all pairings; sequential 8-second blocks span the shorter recording and search the complete longer recording, at unity and best coarse scale. No single block determines a match.
5. All 676 cross-format pairs also underwent sequential 6-second waveform searches covering the entire shorter input, using BPM-derived time factors, perturbations around those factors, the spectral best scale and unity. These scans account for blockwise fluctuation, but may align repeated percussion or other ambiguous sounds.
6. 85 shortlisted/strong pairings were refined using the original ~50 Hz spectral trajectories, denser rate search and sequential 6-second waveform checks. 13 focused pairs were evaluated with contiguous ~4-second local time-rate searches and separate 55–200, 200–1000 and 1000–4000 Hz correlations at a common mid-band lag. These checks distinguish broadband recorded-material correspondence from rhythmic-only resemblance.
7. Each accepted match was assessed using waveform correlation, consistent alignment/structure, spectral/chroma evidence and BPM context. Strong negative waveform correlations are accepted in magnitude because a polarity/phase difference may exist; this alone does not prove an intentional stereo polarity inversion.
8. Timing and tempo vary by section. Reported coverage is coverage of windows with selected correlation thresholds, not percentage of identical PCM and not calibrated probability. Local alignment is permissive and can align repeated phrases by chance, so waveform and band checks are essential.

The coarser rate grid, octave ambiguity in BPM, mono downmix, and 11.025 kHz common analysis band are deliberate trade-offs for tractable exhaustive comparison. Fine validation is more intensive for promising pairs than for all 1,326 pairs. Very heavily remixed/re-recorded, independent pitch-shifted, or extremely time-warped versions can remain unrecognized. This is a data-driven music comparison, not a guarantee of completeness beyond the supplied audio.
 
## Asset Viewer integration

The viewer embeds the non-audio aggregate findings in `native-cpp/music_analysis.hpp`. [Complete tempo inventory (78 source entries)](2026-12-31-music-tempo.csv): 26 retail ASF entries, 26 prototype ASF entries, 26 CD FLAC tracks. The native ASF indices are zero-based; CD track numbers are one-based. Original filename and selector history remain independent of measured recording relationships. The two speech interludes (CD 17 and 22) have numerical rhythmic estimates, not established musical BPM. Tempo range is the 10th–90th percentile of usable octave-folded window estimates, not a confidence interval or exact instantaneous beat map. Alternate values are half/double-time possibilities, not additional measured tempos.

Only the two exact audited ZZMUSIC.BIG SHA-256 payloads in recognized executable revisions receive ASF-specific measured data. A modified archive retains the pre-existing native-index provenance rules but receives no original-audio BPM or selected-track match claims. The CD reference continues to describe the previously analyzed CD regardless of which game archive is loaded. No audio files, private storage locations or reconstructible waveforms are included in this repository. CD search is still independent of ASF selection and playback. Use `bpm: 110` to search estimated medians or octave alternatives. 
