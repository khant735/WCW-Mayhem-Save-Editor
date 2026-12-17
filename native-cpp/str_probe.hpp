#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <map>
#include <set>
namespace wcw {
struct StrProbe { unsigned sectors=0, video=0,audio=0,invalid=0,complete=0,incomplete=0,width=0,height=0; double fps_at_2x=0; };
inline StrProbe probe_str(const std::vector<std::uint8_t>& b){
 StrProbe r; struct Frame{unsigned expected=0,first=0;std::set<unsigned> chunks;bool bad=false;};
 std::map<unsigned,Frame> frames;
 for(std::size_t p=0;p+2352<=b.size();p+=2352){
 const auto* s=b.data()+p;unsigned i=r.sectors++;
 if(s[0]!=0||s[11]!=0||s[15]!=2||s[16]!=s[20]||s[17]!=s[21]||s[18]!=s[22]||s[19]!=s[23]){++r.invalid;continue;}
 if(s[18]&4)++r.audio;
 auto u16=[&](unsigned o){return unsigned(s[o])|(unsigned(s[o+1])<<8);};
 auto u32=[&](unsigned o){return u16(o)|(u16(o+2)<<16);};
 if(u32(24)!=0x80010160u)continue;
 ++r.video;unsigned chunk=u16(28),count=u16(30),id=u32(32);
 if(!count||count>256||chunk>=count){++r.invalid;continue;}
 auto& f=frames[id];if(!f.expected){f.expected=count;f.first=i;}
 if(f.expected!=count||!f.chunks.insert(chunk).second)f.bad=true;
 r.width=u16(40);r.height=u16(42);
 }
 unsigned first=0,last=0;
 for(const auto& [id,f]:frames){if(f.bad||f.chunks.size()!=f.expected){++r.incomplete;continue;}if(!r.complete)first=last=f.first;else{if(f.first<first)first=f.first;if(f.first>last)last=f.first;}++r.complete;}
 if(r.complete>1&&last>first)r.fps_at_2x=150.0*(r.complete-1)/(last-first);
 return r;
}
}
