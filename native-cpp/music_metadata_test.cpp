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
 std::cout<<"26 native music slots; metadata search and unknown-file fallback passed\n";
}
