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
 std::cout<<"26 native music slots, 26 separate CD entries; metadata search and unknown-file fallback passed\n";
}

