#pragma once
#include <array>
#include <string>
#include <string_view>
#include <algorithm>
#include <cctype>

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
 {"Shared direct-assignment theme","Eddy Guerrero / Eddie Guerrero; Juventud Guerrera; La Parka; Psychosis"},
 {"nWo Black and White faction theme","Eric Bischoff; Horace; Scott Norton; Stevie Ray"},
 {"WCW / arena-dependent fallback","Barry Windham; Bobby Blaze; Bobby Duncum Jr.; Bobby Eaton; Chavo Guerrero Jr.; Curt Hennig; Kaz Hayashi; Kenny Kaos; Norman Smiley; Prince Iaukea; Sgt. Buddy Lee Parker"},
 {"Arena-dependent alternate fallback","Arena selector 1 or 16: Barry Windham; Bobby Blaze; Bobby Duncum Jr.; Bobby Eaton; Chavo Guerrero Jr.; Curt Hennig; Kaz Hayashi; Kenny Kaos; Norman Smiley; Prince Iaukea; Sgt. Buddy Lee Parker"},
}};
inline std::string music_lower(std::string_view input){
 std::string out(input);for(auto& c:out)c=char(std::tolower(static_cast<unsigned char>(c)));return out;
}
inline std::string music_label(int index){
 if(index<0||index>=int(musicMetadata.size()))return {};
 const auto& m=musicMetadata[std::size_t(index)];
 return "Music #"+std::to_string(index)+" - "+m.title+" | "+m.associations+" (native index; payload unverified)";
}
inline bool music_matches(std::string_view filename,int index,std::string_view query){
 const auto q=music_lower(query);
 return q.empty()||music_lower(filename).find(q)!=std::string::npos||music_lower(music_label(index)).find(q)!=std::string::npos;
}
}
