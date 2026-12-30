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
 std::cout<<"26 native music slots; metadata search and unknown-file fallback passed\n";
}

