#include "music_metadata.hpp"
#include <iostream>
int main(){
 using namespace mayhem;
 if(musicMetadata.size()!=26||!music_label(-1).empty()||!music_label(26).empty())return 1;
 if(!music_matches("original.asf",7,"goldberg")||!music_matches("original.asf",7,"INVASION")||
    !music_matches("original.asf",21,"wolfpac sting")||!music_matches("original.asf",20,"ric flair")||
    !music_matches("original.asf",19,"bret hart")||!music_matches("original.asf",13,"Rey Mysterio")||
    !music_matches("original.asf",-1,"ORIGINAL.ASF")||music_matches("original.asf",-1,"Goldberg")||
    music_matches("original.asf",7,"Raven")||!music_matches("original.asf",-1,""))return 2;
 if(musicRosterContext.size()!=56||
    !music_matches("original.asf",23,"switch: Scott Hall")||music_matches("original.asf",23,"switch: Hulk Hogan")||
    !music_matches("original.asf",23,"common: Hulk Hogan")||music_matches("original.asf",25,"common: Hogan")||
    !music_matches("original.asf",23,"team: Scott Hall")||
    !music_matches("original.asf",25,"switch: Scott Hall")||
    music_matches("original.asf",23,"switch: ")||music_matches("original.asf",-1,"team: Hall"))return 3;
 if(!music_matches("original.asf",23,"history: Hulk Hogan")||
    !music_matches("original.asf",23,"history: Scott Hall")||
    !music_matches("original.asf",23,"history: Bret Hart")||
    music_matches("original.asf",21,"history: Bret Hart")||
    !music_matches("original.asf",6,"history: Bam Bam Bigelow")||
    !music_matches("original.asf",13,"history: Konnan")||
    !music_matches("original.asf",15,"history: Chris Benoit")||
    !music_matches("original.asf",4,"history: Chavo Guerrero")||
    !music_matches("original.asf",23,"history: Rockhouse")||
    !music_matches("original.asf",22,"candidate: Rey Mysterio")||
    !music_matches("original.asf",19,"candidate: Bret Hart")||
    music_matches("original.asf",19,"candidate: Stevie Ray")||
    music_matches("original.asf",19,"candidate: Rap Sheet")||
    !music_matches("original.asf",22,"L.W.O.")||
    !music_matches("original.asf",22,"candidate: LWO")||
    music_matches("original.asf",22,"history: LWO")||
    music_matches("original.asf",19,"history: Doug Dellinger")||
    music_matches("original.asf",23,"history: ")||
    music_matches("original.asf",-1,"candidate: Rey")||
    music_matches("original.asf",25,"history: Hogan")||
    music_matches("original.asf",23,"Hulk Hogan"))return 4;
 if(musicCdReference.size()!=26||
    !music_cd_matches(musicCdReference[2],"Vampiro")||
    !music_cd_matches(musicCdReference[13],"George Michael")||
    !music_cd_matches(musicCdReference[13],"Everlast")||
    !music_cd_matches(musicCdReference[9],"Air Raid")||
    music_cd_matches(musicCdReference[13],"Invasion")||
    !music_matches("original.asf",6,"history: Kimberly Page")||
    !music_matches("original.asf",11,"history: Madusa")||
    !music_matches("original.asf",7,"history: Sid Vicious")||
    !music_matches("original.asf",21,"history: David Flair")||
    music_matches("original.asf",12,"history: Take It")||
    music_matches("original.asf",10,"history: Faith")||
    music_matches("original.asf",7,"history: Crush 'Em")||
    music_matches("original.asf",9,"history: Rey Mysterio")||
    music_matches("original.asf",-1,"history: Madusa"))return 5;
 unsigned linked=0;
 for(const auto& row:musicCdReference){
  if(row.relatedAsf>=0){++linked;if(row.relatedAsf>=26||!*row.familySearch)return 6;}
  else if(*row.familySearch)return 6;
 }
 if(linked!=7)return 6;
 auto archive=music_research_text(-1,"ZZMUSIC.BIG",true,"");
 auto selected=music_research_text(7,"m0015wr0.asf",false,"");
 auto filtered=music_research_text(7,"m0015wr0.asf",false,"  Faith  ");
 auto unknown=music_research_text(-1,"unknown.asf",false,"");
 if(archive.find("CD 26 | Bailando")==std::string::npos||
    selected.find("m0015wr0.asf")==std::string::npos||
    selected.find("CD 5 | Goldberg Theme")==std::string::npos||
    selected.find("CD 6 |")!=std::string::npos||
    filtered.find("CD 14 | Faith")==std::string::npos||
    filtered.find("No identified native ASF match")==std::string::npos||
    filtered.find("CD 5 |")!=std::string::npos||
    unknown.find("Native index not verified")==std::string::npos||
    unknown.find("CD 5 |")!=std::string::npos||
    music_research_text(-1,"ZZMUSIC.BIG",true,"not found anywhere").find("No CD reference matches")==std::string::npos)return 7;
 const auto retail=MusicAnalysisRevision::Retail,prototype=MusicAnalysisRevision::Prototype;
 if(music_analysis_revision(retailMusicArchiveSha)!=retail||
    music_analysis_revision(prototypeMusicArchiveSha)!=prototype||
    music_analysis_revision("modified")!=MusicAnalysisRevision::Unknown)return 8;
 for(int i=0;i<26;++i){
  for(auto rev:{retail,prototype}){
   const auto* t=asf_tempo(i,rev);
   if(!t||t->median<=0||t->alternate<=0||t->p10>t->median||t->p90<t->median||!t->windows||t->windows>t->total||t->seconds<=0)return 9;
   if(music_label(i,rev).find(music_bpm_label(*t))==std::string::npos)return 9;
   if(!music_matches(asfTempo[std::size_t(i)].filename,i,"bpm: "+music_decimal(t->median),rev))return 9;
  }
  const auto& t=cdTempo[std::size_t(i)];
  if(t.median<=0||t.p10>t.median||t.p90<t.median||!t.windows||t.windows>t.total||
     !music_cd_matches(musicCdReference[std::size_t(i)],"bpm: "+music_decimal(t.median)))return 10;
 }
 if(asf_tempo(7,MusicAnalysisRevision::Unknown)||asf_tempo(-1,retail)||asf_tempo(26,retail)||
    music_matches("m0015wr0.asf",7,"bpm: 110")||!music_matches("m0015wr0.asf",7,"bpm: 110",retail)||
    !music_cd_matches(musicCdReference[4],"bpm: 121.44")||
    asf_tempo(7,prototype)->seconds-asf_tempo(7,retail)->seconds<0.176||
    asf_tempo(7,retail)->median!=55.39||asf_tempo(7,retail)->alternate!=110.78)return 11;
 auto goldberg=music_research_text(7,"m0015wr0.asf",false,"",retail);
 auto ddp=music_research_text(6,"m0012wr0.asf",false,"",retail);
 auto faith=music_research_text(13,"m0030wr0.asf",false,"",prototype);
 auto wolfpac=music_research_text(3,"wolfpac.asf",false,"",retail);
 auto full=music_research_text(-1,"ZZMUSIC.BIG",true,"",prototype);
 for(const auto& row:asfTempo)if(full.find(row.filename)==std::string::npos)return 12;
 for(std::size_t i=0;i<cdTempo.size();++i)if(full.find("CD "+std::to_string(i+1)+" | ")==std::string::npos)return 12;
 if(full.size()>65535||full.find("Speech/interlude: rhythmic estimate only")==std::string::npos||
    goldberg.find("91.4%")==std::string::npos||goldberg.find("57.7%")==std::string::npos||
    ddp.find("Partial - shared audio only")==std::string::npos||ddp.find("14.6%")==std::string::npos||
    faith.find("Rhythmic likeness only (not a recording match)")==std::string::npos||
    wolfpac.find("CD 20 |")==std::string::npos||wolfpac.find("m01fcn00.asf")==std::string::npos||
    selected.find("Measured ASF BPM and recording matches unavailable")==std::string::npos||
    selected.find("Measured audio (vgmstream")!=std::string::npos)return 13;
 if(music_internal_audio_note(1).find("identical decoded PCM")==std::string::npos||
    music_internal_audio_note(19).find("70.3%")==std::string::npos)return 14;
 std::cout<<"26 native music slots, 26 separate CD entries; 78 source entries, tempo searches, graded waveform/spectral matches and unknown-file fallback passed\n";
}

