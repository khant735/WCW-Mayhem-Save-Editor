#pragma once
#include <array>
#include <string>
#include <string_view>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include "music_history.hpp"
#include "music_cd_reference.hpp"
#include "music_analysis.hpp"

namespace mayhem {
// Native zero-based BIG directory index, identical selector in the July and retail executables.
// Archive payloads are not hash-verified: these are native assignments, not audio fingerprints.
struct MusicMetadata { const char* title; const char* associations; };
inline constexpr std::array<MusicMetadata,26> musicMetadata{{
 {"Menu / background music 1","Native rotating frontend pool; commercial title unknown"},
 {"Menu / background music 2","Native rotating frontend pool; commercial title unknown"},
 {"Menu / background music 3","Native rotating frontend pool; commercial title unknown"},
 {"Menu / background music 4","Native rotating frontend pool; commercial title unknown"},
 {"KIDMAN THEME","Kidman"},
 {"DISCO THEME","Disco Inferno"},
 {"SELF HIGH FIVE","Diamond Dallas Page / DDP"},
 {"INVASION","Goldberg"},
 {"KANYON THEME","Kanyon"},
 {"K-DOGG THEME","Konnan"},
 {"BUFF DADDY","Buff Bagwell"},
 {"WHAT A MACH!","Randy Savage / Macho Man"},
 {"WHAT ABOUT ME?","Raven"},
 {"PSYCHO","Rey Mysterio Jr."},
 {"DOG POUND","Rick Steiner"},
 {"SATURN THEME","Saturn / Perry Saturn"},
 {"STING","Sting (WS)"},
 {"WRATH THEME","Wrath"},
 {"CAT'S THE GREATEST","Ernest Miller / The Cat"},
 {"Shared theme / Cruiserweight and Hardcore fallback","Booker-T; Bret Hart; Mean Gene Okerlund; Alex Wright; Chris Jericho; Doug Dellinger; Jimmy Hart; Lash LeRoux; Lizmark Jr.; Sonny Onoo"},
 {"Horsemen faction theme","Arn Anderson; Chris Benoit; Dean Malenko; Ric Flair; Steve McMichael"},
 {"nWo Wolfpac faction theme","Hollywood Hogan; Kevin Nash; Lex Luger; Scott Hall; Scott Steiner; Wolfpac Sting"},
 {"L.W.O. theme (LWO; guide corroborated; recording unverified)","Eddy Guerrero / Eddie Guerrero; Juventud Guerrera; La Parka; Psychosis"},
 {"nWo Black and White faction theme","Eric Bischoff; Horace; Scott Norton; Stevie Ray"},
 {"WCW / arena-dependent fallback","Barry Windham; Bobby Blaze; Bobby Duncum Jr.; Bobby Eaton; Chavo Guerrero Jr.; Curt Hennig; Kaz Hayashi; Kenny Kaos; Norman Smiley; Prince Iaukea; Sgt. Buddy Lee Parker"},
 {"Arena-dependent alternate fallback","Arena selector 1: Barry Windham; Bobby Blaze; Bobby Duncum Jr.; Bobby Eaton; Chavo Guerrero Jr.; Curt Hennig; Kaz Hayashi; Kenny Kaos; Norman Smiley; Prince Iaukea; Sgt. Buddy Lee Parker"},
}};
inline std::string music_lower(std::string_view input){
 std::string out(input);for(auto& c:out)c=char(std::tolower(static_cast<unsigned char>(c)));return out;
}
inline std::string music_label(int index,MusicAnalysisRevision revision=MusicAnalysisRevision::Unknown){
 if(index<0||index>=int(musicMetadata.size()))return {};
 const auto& m=musicMetadata[std::size_t(index)];
 std::string out;
 if(const auto* t=asf_tempo(index,revision))out=music_bpm_label(*t)+" | ";
 out+="Music #"+std::to_string(index)+" - "+m.title+" | "+m.associations;
 out+=asf_tempo(index,revision)?" (audited original payload)":" (native index; payload unverified)";
 return out;
}
// Derived from native selector replay, not audio or observed real-life pairings.
// Bit n = stream index n. No-music (-1) is deliberately absent from ASF search.
struct MusicRosterContext {const char* name;std::uint32_t solo,team;};
inline constexpr std::array<MusicRosterContext,56> musicRosterContext{{
 {"\"MEAN\" GENE OKERLUND",0x3b80000u,0x3bd6cd0u},
 {"ALEX WRIGHT",0x3b80000u,0x3bd4fc0u},
 {"ARN ANDERSON",0x3b80000u,0x390880u},
 {"BAM BAM BIGELOW",0x0u,0x3bd68c0u},
 {"BARRY WINDHAM",0x3b80000u,0x3f82110u},
 {"BOBBY BLAZE",0x3b80000u,0x3f8b130u},
 {"BOBBY DUNCUM JR.",0x3b80000u,0x3f82110u},
 {"BOBBY EATON",0x3b80000u,0x3f8b130u},
 {"BOOKER-T",0x80000u,0x1b82000u},
 {"BRET HART",0x80000u,0x1380000u},
 {"BUFF BAGWELL",0x400u,0x1b82510u},
 {"CHAVO GUERRERO JR.",0x3000000u,0x3bfdfe0u},
 {"CHRIS BENOIT",0x3b80000u,0x3fd7fd0u},
 {"CHRIS JERICHO",0x3b80000u,0x3bd4fc0u},
 {"CURT HENNIG",0x3b80000u,0x3b82000u},
 {"DEAN MALENKO",0x3b80000u,0x3fd7fd0u},
 {"DIAMOND DALLAS PAGE / DDP",0x40u,0x1b82040u},
 {"DISCO INFERNO",0x20u,0x3fffff0u},
 {"DOUG DELLINGER",0x3b80000u,0x390880u},
 {"EDDY GUERRERO / Eddie Guerrero",0x400000u,0x3ffdfe0u},
 {"ERIC BISCHOFF",0x3b80000u,0x3fffff0u},
 {"ERNEST MILLER / The Cat",0x40000u,0x1bc2000u},
 {"GOLDBERG",0x80u,0x1380080u},
 {"HOLLYWOOD HOGAN / Hollywood Hulk Hogan / Hulk Hogan",0x200000u,0x390880u},
 {"HORACE",0x3b80000u,0x3bd6dd0u},
 {"JIMMY HART",0x3b80000u,0x3bd6cd0u},
 {"JUVENTUD GUERRERA",0x400000u,0x3fd4fc0u},
 {"KANYON",0x100u,0x3bd6dd0u},
 {"KAZ HAYASHI",0x3000000u,0x3bfdfe0u},
 {"KENNY KAOS",0x3b80000u,0x3f8b130u},
 {"KEVIN NASH",0x3b80000u,0x390880u},
 {"KIDMAN / Billy Kidman",0x10u,0x3bd4dd0u},
 {"KONNAN",0x200u,0x1f82310u},
 {"LA PARKA",0x400000u,0x3fd4fc0u},
 {"LASH LEROUX",0x3b80000u,0x3bd4dc0u},
 {"LEX LUGER",0x3b80000u,0x3bd68c0u},
 {"LIZMARK JR.",0x3b80000u,0x3bd5fc0u},
 {"NORMAN SMILEY",0x3b80000u,0x3f83110u},
 {"PRINCE IAUKEA",0x3000000u,0x3bfdfe0u},
 {"PSYCHOSIS",0x400000u,0x3ffdfe0u},
 {"RANDY SAVAGE",0x800u,0x1380800u},
 {"RAVEN",0x1000u,0x3fd7ed0u},
 {"REY MYSTERIO JR.",0x2000u,0x3bd68c0u},
 {"RIC FLAIR",0x3b80000u,0x390880u},
 {"RICK STEINER",0x4000u,0x1b86000u},
 {"SATURN / Perry Saturn",0x8000u,0x3ffeef0u},
 {"SCOTT HALL",0x3b80000u,0x3ffffd0u},
 {"SCOTT NORTON",0x3b80000u,0x3bd68c0u},
 {"SCOTT STEINER",0x200000u,0x390880u},
 {"SGT. BUDDY LEE PARKER / Sarge",0x3b80000u,0x3b82000u},
 {"SONNY ONOO",0x3b80000u,0x3bd68c0u},
 {"STEVE MCMICHAEL",0x3b80000u,0x3fd6fd0u},
 {"STEVIE RAY",0x3b80000u,0x3bd6dd0u},
 {"STING / Regular Sting",0x10000u,0x1390000u},
 {"WOLFPAC STING",0x3b80000u,0x390880u},
 {"WRATH",0x20000u,0x3fab130u},
}};
// CD reference lookup never returns playable archive entries or modifies native selectors.
inline bool music_cd_matches(const MusicCdReference& row, std::string_view query){
 const auto q=music_lower(query);
 const auto start=q.find_first_not_of(" \t");
 if(start==std::string::npos)return true;
 const auto term=q.substr(start,q.find_last_not_of(" \t")-start+1);
 if(term.starts_with("bpm:")){
  auto value=term.substr(4);const auto first=value.find_first_not_of(" \t");if(first==std::string::npos)return false;value=value.substr(first);
  for(std::size_t i=0;i<musicCdReference.size();++i)if(std::string_view(row.title)==musicCdReference[i].title)return music_bpm_label(cdTempo[i]).find(value)!=std::string::npos;
  return false;
 }
 for(const auto* field:{row.title,row.artist,row.duration,row.confidence,row.usage,row.familySearch})
  if(music_lower(field).find(term)!=std::string::npos)return true;
 return false;
}
inline std::string music_research_text(int index, std::string_view filename, bool archiveRoot, std::string_view query,MusicAnalysisRevision revision=MusicAnalysisRevision::Unknown){
 std::string out;
 const bool native=index>=0&&index<int(musicMetadata.size());
 if(!archiveRoot){
  out=std::string(filename)+"\r\n";
  if(native){
   out+=music_label(index,revision)+"\r\n";
   const auto* title=historicalThemeTitles[std::size_t(index)];
   if(*title)out+="Reported historical theme family: "+std::string(title)+"\r\n";
   const auto* hypothesis=hypotheticalThemeTitles[std::size_t(index)];
   if(*hypothesis)out+="Unverified title hypothesis: "+std::string(hypothesis)+"\r\n";
   std::string people;
   for(std::size_t i=0;i<musicRosterContext.size();++i)if(historicalMusicContext[i].themes&(1u<<index)){
    if(!people.empty())people+="; ";
    people+=musicRosterContext[i].name;
   }
   if(!people.empty())out+="Reported historical roster associations: "+people+"\r\n";
   if(const auto* t=asf_tempo(index,revision)){
    out+="Measured audio (vgmstream r2168): "+music_tempo_detail(*t)+"\r\n";
    out+="Internal game audio: "+music_internal_audio_note(index)+"\r\n";
    bool foundAudio=false;
    for(const auto& m:audioMatches)if(m.asf==index){
     foundAudio=true;out+="Audio comparison: CD "+std::to_string(m.cd)+" - "+musicCdReference[std::size_t(m.cd-1)].title+" | "+music_match_detail(m,revision)+"\r\n";
    }
    if(!foundAudio)out+="No supported CD recording match established in the full-track audit.\r\n";
   }else out+="Measured ASF BPM and recording matches unavailable: original archive payload not verified.\r\n";
  }else out+="Native index not verified; no ASF association or measured BPM inferred.\r\n";
  out+="\r\n";
 }
 if(archiveRoot&&query.find_first_not_of(" \t")==std::string_view::npos){
  out+="Full-track waveform/spectral audit (2026-12-31): 52 original ASF entries, 26 distinct decoded ASF recordings, 26 CD FLAC tracks; 1,326 distinct pair comparisons.\r\n";
  if(revision!=MusicAnalysisRevision::Unknown){
   out+="Verified archive - "+std::string(revision==MusicAnalysisRevision::Prototype?"July prototype":"USA retail")+" | ASF estimated tempo (half/double-time alternatives):\r\n";
   for(std::size_t i=0;i<asfTempo.size();++i)out+="#"+std::to_string(i)+" "+asfTempo[i].filename+" | "+music_bpm_label(*asf_tempo(int(i),revision))+"\r\n";
  }else out+="Original archive payload not verified; ASF measured BPM not applied.\r\n";
  out+="\r\n";
 }
 out+="WCW MAYHEM: THE MUSIC (1999) - Tommy Boy TBCD 1353\r\n";
 out+="CD reference only. Track numbers are 1-based; ASF selectors are 0-based. CD BPM and audio match findings refer only to the audited original recordings, not extra playable game assets or modified ASF files.\r\n";
 out+="Search all 26 CD tracks by title, artist, wrestler, faction, confidence or bpm: 110. Coverage is strong-window coverage, not an identity probability.\r\n";
 const bool searching=query.find_first_not_of(" \t")!=std::string_view::npos;
 unsigned found=0;
 for(std::size_t i=0;i<musicCdReference.size();++i){
  const auto& row=musicCdReference[i];
  bool audioRelated=false;for(const auto& m:audioMatches)if(m.asf==index&&m.cd==int(i+1))audioRelated=true;
  if(searching?!music_cd_matches(row,query):(!archiveRoot&&(!native||(row.relatedAsf!=index&&!(revision!=MusicAnalysisRevision::Unknown&&audioRelated)))))continue;
  ++found;
  out+="\r\nCD "+std::to_string(i+1)+" | "+row.title+" | "+row.duration+"\r\nArtist: "+row.artist+"\r\nHistorical status: "+row.confidence+"\r\n";
  out+="Measured CD tempo: "+music_tempo_detail(cdTempo[i],i==16||i==21)+"\r\n";
  out+=row.relatedAsf>=0?"Related native theme family: ASF #"+std::to_string(row.relatedAsf)+" (historical association)\r\n":"No identified native ASF match by historical association.\r\n";
  bool matched=false;
  for(const auto& m:audioMatches)if(m.cd==int(i+1)){
   matched=true;out+="Audited original ASF #"+std::to_string(m.asf)+" "+asfTempo[std::size_t(m.asf)].filename+" | "+music_match_detail(m,revision)+"\r\n";
  }
  if(!matched)out+="Audio audit: no supported ASF recording match established.\r\n";
  out+=std::string(row.usage)+"\r\n";
  if(*row.evidence)out+="Evidence: "+std::string(row.evidence)+"\r\n";
 }
 if(!found)out+=searching?"\r\nNo CD reference matches this search.\r\n":"\r\nNo CD theme-family link established for this ASF. Clear/select archive root or search by title, artist or person to explore the separate catalogue.\r\n";
 out+="\r\nAlbum track listing: https://www.wrestlingmedia.ws/music_tracks.php?id=33&ms=0\r\nTOC: https://musicbrainz.org/cdtoc/6e13bTCv7w4dWBZnjHQAKQMznqU-\r\nResearch: research/2026-12-31-asf-cd-full-track-audit.md; historical sources: research/2026-12-30-asf-cd-reference.md\r\n";
 return out;
}
inline std::string music_context_note(std::string_view query){
 auto q=music_lower(query);
 if(q.starts_with("history:"))return " | Reported real-life theme family (recording unverified)";
 if(q.starts_with("candidate:"))return " | Historical title hypothesis only (not identified)";
 if(q.starts_with("switch:"))return " | Conditional solo faction/arena selection";
 if(q.starts_with("team:"))return " | Team selection with default roster factions (either player slot)";
 if(q.starts_with("common:"))return " | Conditional common-faction team selection";
 return {};
}
inline bool music_matches(std::string_view filename,int index,std::string_view query,MusicAnalysisRevision revision=MusicAnalysisRevision::Unknown){
 const auto q=music_lower(query);
 if(q.starts_with("bpm:")){
  auto value=q.substr(4);const auto first=value.find_first_not_of(" \t");if(first==std::string::npos)return false;value=value.substr(first,value.find_last_not_of(" \t")-first+1);
  const auto* t=asf_tempo(index,revision);return t&&music_bpm_label(*t).find(value)!=std::string::npos;
 }
 const bool solo=q.starts_with("switch:"),team=q.starts_with("team:"),common=q.starts_with("common:");
 const bool history=q.starts_with("history:"),candidate=q.starts_with("candidate:");
 if(solo||team||common||history||candidate){
  if(index<0||index>=int(musicMetadata.size()))return false;
  auto name=q.substr(q.find(':')+1);
  const auto first=name.find_first_not_of(" \t");
  if(first==std::string::npos)return false;
  name=name.substr(first,name.find_last_not_of(" \t")-first+1);
  constexpr std::uint32_t commonMask=(1u<<19)|(1u<<20)|(1u<<21)|(1u<<23)|(1u<<24);
  static_assert(historicalMusicContext.size()==musicRosterContext.size());
  if(history||candidate){
   const auto* title=history?historicalThemeTitles[std::size_t(index)]:hypotheticalThemeTitles[std::size_t(index)];
   if(music_lower(title).find(name)!=std::string::npos)return true;
   if(history)for(const auto& row:musicCdReference)
    if(row.relatedAsf==index&&music_lower(row.familySearch).find(name)!=std::string::npos)return true;
  }
  for(std::size_t i=0;i<musicRosterContext.size();++i){
   const auto& r=musicRosterContext[i];
   const auto& h=historicalMusicContext[i];
   const auto mask=history?h.themes:candidate?h.hypotheses:solo?r.solo:team?r.team:commonMask;
   if(music_lower(r.name).find(name)!=std::string::npos&&(mask&(1u<<index)))return true;
  }
  return false;
 }
 return q.empty()||music_lower(filename).find(q)!=std::string::npos||music_lower(music_label(index,revision)).find(q)!=std::string::npos;
}
}

