#pragma once
#include <array>
#include <string>
#include <string_view>
#include <sstream>
#include <iomanip>
#include <locale>

namespace mayhem {
// Measured 2026-12-31 from vgmstream r2168 (ASF) and supplied FLAC CD.
// No audio data; original archive digests gate application of static results.
enum class MusicAnalysisRevision { Unknown, Retail, Prototype };
inline constexpr std::string_view retailMusicArchiveSha="df30d0b89c651da6c982b2ee1ac0d4b60872cb97295e9e23a0ec6743152905a1";
inline constexpr std::string_view prototypeMusicArchiveSha="8b50416def56c0ad68b4351ee47f214fce62161650af0111b4b16f0a5cd71e7f";
inline MusicAnalysisRevision music_analysis_revision(std::string_view sha){
 if(sha==retailMusicArchiveSha)return MusicAnalysisRevision::Retail;
 if(sha==prototypeMusicArchiveSha)return MusicAnalysisRevision::Prototype;
 return MusicAnalysisRevision::Unknown;
}
struct MusicTempo {double median, p10, p90, alternate; unsigned windows,total; double seconds;};
struct AsfTempo {const char* filename; MusicTempo retail,prototype;};
inline constexpr std::array<AsfTempo,26> asfTempo{{
 {"mayhemfe.asf", {52.02, 51.99, 55.44, 104.04, 9, 9, 97.983}, {52.02, 51.99, 55.44, 104.04, 9, 9, 97.983}},
 {"thunderf.asf", {50.02, 50.01, 66.74, 100.04, 7, 7, 78.367}, {50.02, 50.01, 66.74, 100.04, 7, 7, 78.367}},
 {"nitrofe.asf", {117.80, 117.65, 118.03, 58.90, 12, 12, 123.274}, {117.80, 117.65, 118.03, 58.90, 12, 12, 123.274}},
 {"wolfpac.asf", {91.93, 91.80, 92.10, 183.86, 13, 13, 139.402}, {91.93, 91.80, 92.10, 183.86, 13, 13, 139.402}},
 {"m0003wr0.asf", {210.04, 208.05, 239.20, 105.02, 7, 7, 70.547}, {210.04, 208.05, 239.20, 105.02, 7, 7, 70.547}},
 {"m0010wr0.asf", {125.04, 124.98, 125.13, 62.52, 7, 7, 77.457}, {125.04, 124.98, 125.13, 62.52, 7, 7, 77.457}},
 {"m0012wr0.asf", {110.11, 109.90, 110.41, 55.05, 7, 7, 74.610}, {110.11, 109.90, 110.41, 55.05, 7, 7, 74.610}},
 {"m0015wr0.asf", {55.39, 55.32, 55.49, 110.78, 7, 7, 73.521}, {55.39, 55.32, 55.49, 110.78, 7, 7, 73.698}},
 {"m0018wr0.asf", {123.15, 122.62, 123.91, 61.58, 7, 7, 72.517}, {123.15, 122.62, 123.91, 61.58, 7, 7, 72.517}},
 {"m0020wr0.asf", {100.13, 99.97, 100.15, 50.06, 6, 6, 64.663}, {100.13, 99.97, 100.15, 50.06, 6, 6, 64.663}},
 {"m0025wr0.asf", {123.28, 123.17, 123.46, 61.64, 7, 7, 72.570}, {123.28, 123.17, 123.46, 61.64, 7, 7, 72.570}},
 {"m0027wr0.asf", {75.16, 71.08, 78.69, 150.32, 7, 7, 76.625}, {75.16, 71.08, 78.69, 150.32, 7, 7, 76.625}},
 {"m0029wr0.asf", {73.25, 55.03, 73.30, 146.50, 7, 7, 74.678}, {73.25, 55.03, 73.30, 146.50, 7, 7, 74.678}},
 {"m0030wr0.asf", {93.66, 93.62, 93.77, 187.32, 7, 7, 72.670}, {93.66, 93.62, 93.77, 187.32, 7, 7, 72.670}},
 {"m0031wr0.asf", {60.05, 59.65, 60.09, 120.10, 6, 6, 64.319}, {60.05, 59.65, 60.09, 120.10, 6, 6, 64.319}},
 {"m0032wr0.asf", {72.02, 71.85, 72.06, 144.04, 6, 6, 61.636}, {72.02, 71.85, 72.06, 144.04, 6, 6, 61.636}},
 {"m0039wr0.asf", {138.33, 133.08, 149.99, 69.17, 5, 6, 66.611}, {138.33, 133.08, 149.99, 69.17, 5, 6, 66.611}},
 {"m0056wr0.asf", {54.08, 53.98, 54.15, 108.16, 6, 6, 65.926}, {54.08, 53.98, 54.15, 108.16, 6, 6, 65.926}},
 {"m0057wr0.asf", {60.06, 60.03, 60.12, 120.12, 6, 6, 67.681}, {60.06, 60.03, 60.12, 120.12, 6, 6, 67.681}},
 {"mayhem_w.asf", {51.99, 51.93, 69.00, 103.98, 6, 6, 68.254}, {51.99, 51.93, 69.00, 103.98, 6, 6, 68.254}},
 {"m00fcn00.asf", {76.33, 76.08, 102.24, 152.66, 6, 6, 62.067}, {76.33, 76.08, 102.24, 152.66, 6, 6, 62.067}},
 {"m01fcn00.asf", {91.94, 91.71, 92.00, 183.88, 6, 6, 64.569}, {91.94, 91.71, 92.00, 183.88, 6, 6, 64.569}},
 {"m02fcn00.asf", {69.96, 69.89, 70.12, 139.92, 7, 7, 71.751}, {69.96, 69.89, 70.12, 139.92, 7, 7, 71.751}},
 {"m03fcn00.asf", {140.51, 140.09, 164.44, 70.25, 6, 6, 68.767}, {140.51, 140.09, 164.44, 70.25, 6, 6, 68.767}},
 {"nitro.asf", {117.80, 117.65, 118.03, 58.90, 12, 12, 123.274}, {117.80, 117.65, 118.03, 58.90, 12, 12, 123.274}},
 {"thunder.asf", {50.02, 50.01, 66.74, 100.04, 7, 7, 78.367}, {50.02, 50.01, 66.74, 100.04, 7, 7, 78.367}},
}};
inline constexpr std::array<MusicTempo,26> cdTempo{{
 {97.71, 97.36, 98.08, 195.42, 7, 7, 71.400}, // CD 1
 {114.68, 114.59, 114.77, 57.34, 2, 2, 29.733}, // CD 2
 {110.45, 109.44, 146.90, 55.23, 20, 20, 200.973}, // CD 3
 {110.31, 91.89, 131.94, 55.16, 26, 26, 265.867}, // CD 4
 {60.72, 60.56, 60.96, 121.44, 6, 6, 69.267}, // CD 5
 {58.96, 58.93, 59.02, 117.92, 19, 19, 192.933}, // CD 6
 {150.40, 146.32, 152.00, 75.20, 5, 5, 54.333}, // CD 7
 {97.15, 96.87, 97.50, 194.30, 14, 14, 149.893}, // CD 8
 {110.18, 109.64, 133.59, 55.09, 5, 5, 54.773}, // CD 9
 {71.95, 53.96, 72.13, 143.90, 18, 18, 182.160}, // CD 10
 {134.14, 97.26, 143.25, 67.07, 6, 7, 76.240}, // CD 11
 {145.51, 121.06, 149.20, 72.75, 42, 42, 422.293}, // CD 12
 {123.09, 122.65, 123.28, 61.55, 7, 7, 71.973}, // CD 13
 {47.94, 47.77, 48.05, 95.88, 21, 21, 210.093}, // CD 14
 {129.14, 128.63, 146.01, 64.57, 7, 7, 77.973}, // CD 15
 {88.14, 88.00, 88.50, 176.28, 25, 25, 251.400}, // CD 16
 {98.18, 98.18, 98.18, 196.36, 1, 1, 16.693}, // CD 17
 {58.00, 43.49, 58.09, 116.00, 25, 25, 250.573}, // CD 18
 {48.64, 48.52, 48.82, 97.28, 21, 21, 214.133}, // CD 19
 {91.78, 91.66, 92.04, 183.56, 6, 6, 62.760}, // CD 20
 {59.42, 50.57, 68.16, 118.84, 20, 20, 202.173}, // CD 21
 {74.51, 74.51, 74.51, 149.02, 1, 1, 11.560}, // CD 22
 {96.65, 96.44, 96.81, 193.30, 22, 22, 226.533}, // CD 23
 {48.49, 48.46, 49.13, 96.98, 13, 13, 131.200}, // CD 24
 {94.97, 94.89, 97.73, 189.94, 10, 10, 107.107}, // CD 25
 {133.00, 132.76, 133.16, 66.50, 8, 8, 89.067}, // CD 26
}};
inline const MusicTempo* asf_tempo(int index,MusicAnalysisRevision revision){
 if(index<0||index>=int(asfTempo.size())||revision==MusicAnalysisRevision::Unknown)return nullptr;
 const auto& row=asfTempo[std::size_t(index)];
 return revision==MusicAnalysisRevision::Prototype?&row.prototype:&row.retail;
}
inline std::string music_decimal(double value,int digits=2){
 std::ostringstream s;s.imbue(std::locale::classic());s<<std::fixed<<std::setprecision(digits)<<value;return s.str();
}
inline std::string music_bpm_label(const MusicTempo& t){
 return "BPM ~"+music_decimal(t.median)+" (alt "+music_decimal(t.alternate)+")";
}
inline std::string music_tempo_detail(const MusicTempo& t,bool speech=false){
 std::string out=music_bpm_label(t)+" | window p10-p90: "+music_decimal(t.p10)+"-"+music_decimal(t.p90)+
  " | usable windows "+std::to_string(t.windows)+"/"+std::to_string(t.total)+
  " | decoded duration "+music_decimal(t.seconds,3)+" s";
 if(speech)out+=" | Speech/interlude: rhythmic estimate only; musical BPM not established.";
 else if(t.windows<3)out+=" | Short recording: limited tempo evidence.";
 else if(t.p90-t.p10>t.median*0.10)out+=" | Wide tempo/metrical variation; median is not a constant tempo.";
 return out;
}
enum class AudioMatchGrade { High, Partial, RhythmicOnly };
struct MusicAudioMatch {int asf,cd; AudioMatchGrade grade; double coverage,waveMean,spectral; const char* note;};
// Coverage = fraction of shorter input in 4 s windows with |r| >= 0.30;
// waveform = duration-weighted mean |r|; spectral = coarse spectral/chroma score.
// These are similarity metrics, NOT probabilities of identity.
inline constexpr std::array<MusicAudioMatch,8> audioMatches{{
 {6,9,AudioMatchGrade::Partial,0.146056,0.212704,0.344338,"Shared recorded material; full-track identity not established."},
 {7,5,AudioMatchGrade::High,0.577478,0.390057,0.401259,"Varispeed and substantial edits. Game playback speed ~91.4% of CD (8.6% slower); duration factor ~1.094; coupled pitch change ~-1.56 semitones."},
 {10,13,AudioMatchGrade::High,0.778062,0.647508,0.482628,"Edited/rearranged recording; repeated sections."},
 {11,7,AudioMatchGrade::High,1.000000,0.796404,0.481715,"Strong same-rate evidence with rearranged/repeated sections."},
 {13,14,AudioMatchGrade::RhythmicOnly,0.660513,0.326179,0.235136,"Low-band rhythmic/bass likeness only; scattered offsets and weak mid/high-band evidence. Not a song identification."},
 {16,11,AudioMatchGrade::High,0.840703,0.737114,0.772385,"Same-rate shared recording; changed ending."},
 {21,20,AudioMatchGrade::High,0.872530,0.743105,0.882213,"Short game version; differing CD intro and length."},
 {3,20,AudioMatchGrade::High,0.872530,0.759635,0.887704,"Long game version; differing CD intro and length."},
}};
inline const char* music_audio_grade(AudioMatchGrade grade){
 switch(grade){case AudioMatchGrade::High:return "High - shared recorded material";
 case AudioMatchGrade::Partial:return "Partial - shared audio only";
 default:return "Rhythmic likeness only (not a recording match)";}
}
inline std::string music_match_detail(const MusicAudioMatch& m,MusicAnalysisRevision revision=MusicAnalysisRevision::Unknown){
 // Goldberg retail and prototype coarse spectral scores differ slightly but the verdict is identical.
 const double spectral=m.asf==7&&revision==MusicAnalysisRevision::Retail?0.401382:m.spectral;
 return std::string(music_audio_grade(m.grade))+" | Strong-window coverage "+music_decimal(m.coverage*100,1)+
  "% | mean |r| "+music_decimal(m.waveMean,3)+" | spectral/chroma "+music_decimal(spectral,3)+" | "+m.note;
}
inline std::string music_internal_audio_note(int i){
 switch(i){
 case 0: case 19:return "mayhemfe.asf (#0) / mayhem_w.asf (#19): shared reordered material; 70.3% strong-window coverage; 0.707 mean |r|.";
 case 1: case 25:return "thunderf.asf (#1) / thunder.asf (#25): identical decoded PCM in both revisions.";
 case 2: case 24:return "nitrofe.asf (#2) / nitro.asf (#24): identical decoded PCM in both revisions.";
 case 3: case 21:return "wolfpac.asf (#3) / m01fcn00.asf (#21): long/short recording variants (139.40 s / 64.57 s); ~0.944 mean |r|; full shorter-window coverage.";
 case 7:return "Prototype Invasion is 0.176508 s longer; only the final 28 overlapping stereo frames differ.";
 case 23:return "Prototype/retail m03fcn00.asf: same-length altered encode/level; native stereo correlation 0.995257; retail gain ~-0.25 dB; cause unverified.";
 default:return "No additional internal ASF recording relationship established.";
 }
}
}
