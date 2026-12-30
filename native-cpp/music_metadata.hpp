#pragma once
#include <array>
#include <string>
#include <string_view>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include "music_history.hpp"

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
inline std::string music_label(int index){
 if(index<0||index>=int(musicMetadata.size()))return {};
 const auto& m=musicMetadata[std::size_t(index)];
 return "Music #"+std::to_string(index)+" - "+m.title+" | "+m.associations+" (native index; payload unverified)";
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
inline std::string music_context_note(std::string_view query){
 auto q=music_lower(query);
 if(q.starts_with("history:"))return " | Reported real-life theme family (recording unverified)";
 if(q.starts_with("candidate:"))return " | Historical title hypothesis only (not identified)";
 if(q.starts_with("switch:"))return " | Conditional solo faction/arena selection";
 if(q.starts_with("team:"))return " | Team selection with default roster factions (either player slot)";
 if(q.starts_with("common:"))return " | Conditional common-faction team selection";
 return {};
}
inline bool music_matches(std::string_view filename,int index,std::string_view query){
 const auto q=music_lower(query);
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
  }
  for(std::size_t i=0;i<musicRosterContext.size();++i){
   const auto& r=musicRosterContext[i];
   const auto& h=historicalMusicContext[i];
   const auto mask=history?h.themes:candidate?h.hypotheses:solo?r.solo:team?r.team:commonMask;
   if(music_lower(r.name).find(name)!=std::string::npos&&(mask&(1u<<index)))return true;
  }
  return false;
 }
 return q.empty()||music_lower(filename).find(q)!=std::string::npos||music_lower(music_label(index)).find(q)!=std::string::npos;
}
}

