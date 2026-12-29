#pragma once
// Read-only experimental PMC container and motion inspector. No game data
// is embedded. Record fields are derived from the retail loader trace.
#include "p3o_obj.hpp"
#include <bit>
#include <optional>
#include <set>
namespace mayhem {
inline uint16_t pmc_u16(std::span<const uint8_t> b,size_t p) {
 if(p>b.size()||b.size()-p<2)throw std::runtime_error("PMC: truncated halfword");
 return uint16_t(b[p]|(uint16_t(b[p+1])<<8));
}
inline uint32_t pmc_u32(std::span<const uint8_t> b,size_t p) {
 return uint32_t(pmc_u16(b,p))|(uint32_t(pmc_u16(b,p+2))<<16);
}
inline int pmc_s16(std::span<const uint8_t> b,size_t p) {
 return std::bit_cast<int16_t>(pmc_u16(b,p));
}
inline void pmc_require(bool ok,const char* message) {if(!ok)throw std::runtime_error(message);}
struct PmcEntry {
 size_t offset{},end{},footer{};
 unsigned id{};
 bool valid=false,hasId=false,compact=false; // compact directory can still have numbered footer
 std::string label;
 std::string error;
};
struct PmcDirectory {
 unsigned layout{};
 std::vector<PmcEntry> entries;
};
inline PmcDirectory inspectPmc(std::span<const uint8_t> b,unsigned idLimit=570) {
 pmc_require(b.size()>=4,"PMC: truncated bank header");
 size_t count=pmc_u16(b,0),stride=b[2]==0?12:4,table=4+count*stride;
 pmc_require(count>0&&count<=4096&&b[2]<=1&&table<=b.size(),"PMC: invalid bank directory");
 PmcDirectory out;out.layout=b[2];out.entries.resize(count);
 std::vector<size_t> starts;
 for(size_t i=0;i<count;++i){
  auto& e=out.entries[i];e.offset=pmc_u32(b,4+i*stride);e.hasId=(out.layout==0);e.compact=out.layout==1;
  if(e.hasId){
   const size_t at=8+i*stride;
   for(size_t j=0;j<8&&b[at+j];++j){auto c=b[at+j];if(c<32||c>126){e.label.clear();break;}e.label+=char(c);}
  }
  if(e.offset>=table&&e.offset<=b.size()&&b.size()-e.offset>=4)starts.push_back(e.offset);
 }
 std::sort(starts.begin(),starts.end());starts.erase(std::unique(starts.begin(),starts.end()),starts.end());
 for(auto& e:out.entries)try{
  pmc_require(std::binary_search(starts.begin(),starts.end(),e.offset),"PMC: invalid record offset");
  auto next=std::upper_bound(starts.begin(),starts.end(),e.offset);
  e.end=next==starts.end()?b.size():*next;
  pmc_require(e.end-e.offset>=4,"PMC: overlapping records");
  auto record=b.subspan(e.offset,e.end-e.offset);
  e.footer=pmc_u16(record,2);
  pmc_require(e.footer>=344&&e.footer<=record.size()&&record.size()-e.footer>=2,"PMC: invalid footer");
  auto timingMatches=[&](size_t pos){
   if(pos>record.size()||record.size()-pos<2)return false;
   unsigned duration=record[pos],n=record[pos+1];
   if(!duration||!n||n>record.size()-pos-2||record[pos+2]!=0)return false;
   for(unsigned j=1;j<n;++j)if(record[pos+2+j]<=record[pos+1+j])return false;
   return unsigned(record[pos+1+n])+1==duration;
  };
  bool numbered=record.size()-e.footer>=6&&pmc_u16(record,e.footer)<idLimit&&
    pmc_u16(record,e.footer+2)==record.size()&&timingMatches(e.footer+4);
  bool unnumbered=out.layout==1&&timingMatches(e.footer);
  pmc_require(numbered!=unnumbered,"PMC: invalid or ambiguous footer layout");
  e.hasId=numbered;
  if(e.hasId){
   e.id=pmc_u16(record,e.footer);
   pmc_require(e.id<idLimit,"PMC: ID outside selected namespace");
   pmc_require(pmc_u16(record,e.footer+2)==record.size(),"PMC: retail record extent mismatch");
  }
  e.valid=true;
 }catch(const std::exception& ex){e.error=ex.what();}
 return out;
}
struct PmcProfile {
 std::array<unsigned,20> channel{},mirrorChannel{};
 int scale=336;
 bool fromExecutable=false;
 bool scaleFromExecutable=false;
 bool prototype=false;
 bool mirrorFromExecutable=false;
 bool rootPlacementFromExecutable=false;
 PmcProfile(){for(unsigned j=0;j<20;++j)channel[j]=mirrorChannel[j]=j;}
};
inline bool pmcVerifyRootPlacement(std::span<const uint8_t> exe,bool prototype){
 if(exe.size()<2048||pmc_u32(exe,0x18)!=0x80010000||pmc_u32(exe,0x1c)>exe.size()-2048)return false;
 auto w=[&](size_t a){return a>=0x80010000&&a-0x80010000+4<=pmc_u32(exe,0x1c)?pmc_u32(exe,2048+a-0x80010000):0u;};
 const size_t read=prototype?0x80057cb0:0x80054cb0, render=prototype?0x800482f0:0x80044f30;
 const size_t blend=prototype?0x80047f68:0x80044ba8;
 return w(read+0x1c)==0x9462014c&&w(read+0xdc)==0x24040e66&&
  w(prototype?0x800938cc:0x8008f4cc)==3800&&
  w(blend)==0x24031000&&w(blend+0x2c)==0xa6820000&&w(blend+0x58)==0xa6820002&&w(blend+0x84)==0xa6820004&&
  w(render)==(prototype?0x0c011f8eu:0x0c01129eu)&&w(render+8)==0x92620051&&
  w(render+0x10)==0x30420001&&w(render+0x24)==0x00021023&&w(render+0x28)==0xa6020000&&
  w(render+0x4c)==0x00621823&&w(render+0x50)==(prototype?0x0c011ee5u:0x0c0111f5u);
}
inline PmcProfile pmcProfileFromExe(std::span<const uint8_t> exe) {
 // Static configuration is read from the user's disc, never a guessed
 // channel ordering. The retail instruction anchors reject other revisions.
 pmc_require(exe.size()>=2048&&std::string(exe.begin(),exe.begin()+8)=="PS-X EXE","PMC: unsupported executable");
 size_t load=pmc_u32(exe,0x18),extent=pmc_u32(exe,0x1c);
 auto address=[&](size_t a,size_t n) {
  pmc_require(a>=load&&a-load<=extent&&n<=extent-(a-load)&&a-load<=exe.size()-2048&&n<=exe.size()-2048-(a-load),"PMC: executable address outside text");
  return 2048+a-load;
 };
 pmc_require(pmc_u32(exe,address(0x8004584c,4))==0x92630156&&pmc_u32(exe,address(0x80055bd4,4))==0x24460006,
  "PMC: retail decoder anchors not matched");
 PmcProfile p;std::array<bool,20> seen{};
 auto map=address(0x8008f3a0,20);
 for(unsigned j=0;j<20;++j){
  unsigned v=exe[map+j];pmc_require(v<20&&!seen[v],"PMC: invalid retail channel map");p.channel[j]=v;seen[v]=true;
 }
 auto scale=pmc_u32(exe,address(0x8008b344,4));
 if(scale>0&&scale<=4096){p.scale=int(scale);p.scaleFromExecutable=true;}
 // Mirror support is optional: require the real selector and sign branch,
 // and reject maps that move the specially scaled joint 1.
 try{
  if(pmc_u32(exe,address(0x800554cc,4))==0x92830051&&
     pmc_u32(exe,address(0x800554e8,4))==0x2442f3b4&&
     pmc_u32(exe,address(0x80055698,4))==0x00021023&&
     pmc_u32(exe,address(0x80055ae4,4))==0x00031023){
   auto mirror=address(0x8008f3b4,20);seen.fill(false);
   for(unsigned j=0;j<20;++j){unsigned v=exe[mirror+j];pmc_require(v<20&&!seen[v],"PMC: invalid retail mirror map");p.mirrorChannel[j]=v;seen[v]=true;}
   p.mirrorFromExecutable=p.channel[1]==p.mirrorChannel[1];
  }
 }catch(const std::runtime_error&){p.mirrorFromExecutable=false;}
 p.rootPlacementFromExecutable=pmcVerifyRootPlacement(exe,false);
 p.fromExecutable=true;return p;
}
// Verified July PSX.EXE: the previous generic scanner missed the
// different destination register ($fp) and removed special-ID branches.
// Check code references, not only the relocated data or executable name.
inline PmcProfile pmcProfileFromPrototypeExe(std::span<const uint8_t> exe){
 pmc_require(exe.size()>=2048&&std::string(exe.begin(),exe.begin()+8)=="PS-X EXE","PMC: unsupported executable");
 size_t load=pmc_u32(exe,0x18),extent=pmc_u32(exe,0x1c);
 pmc_require(load==0x80010000&&extent<=exe.size()-2048,"PMC: invalid prototype executable extent");
 auto at=[&](size_t a,size_t n){
  pmc_require(a>=load&&a-load<=extent&&n<=extent-(a-load),"PMC: prototype lookup outside text");
  return 2048+a-load;
 };
 auto word=[&](size_t a){return pmc_u32(exe,at(a,4));};
 auto match=[&](size_t a,std::initializer_list<uint32_t> expected){
  for(auto w:expected){pmc_require(word(a)==w,"PMC: July native decoder anchors not matched");a+=4;}
 };
 match(0x80048bf4,{0x92630156,0x240200ff,0x1062000a,0x2412ffff});
 match(0x80048c34,{0x24020001,0x12020004,0x3c028009,0x8c42f764,0x08012315,0xae82fe14,0x2402016c});
 match(0x8005824c,{0x3c028009,0x245e37a0,0x02402021,0x00002821});
 match(0x800582b0,{0x10400002,0x3c028009,0x245e37b4});
 match(0x800584e8,{0x3c028009,0x245e37a0,0x0000b021});
 // Both interpolation paths select scale by joint==1, not move ID.
 match(0x80058580,{0x24090001,0x12290004,0x3c028009,0x8c42f764,0x08016168,0xaec2fe14,0x2402016c});
 match(0x8005874c,{0x24020001,0x12220004,0x3c028009,0x8c42f764,0x080161db,0x3c09800a,0x2402016c});
 match(0x80058b74,{0x24460006,0x94c4000a,0x94d8000c,0x94d9000e,0x00981021});
 match(0x80058ba0,{0x240300ff,0x10430005,0x240f000b,0x240300fe,0x14430002,0x240f000c,0x240f000a});
 match(0x80058bd8,{0x24030000,0x3463b60b,0x00430018});
 match(0x80058c8c,{0x30c80007,0x24090008,0x01284823,0x000610c2});
 match(0x800571a0,{0x2c420234});match(0x800573b4,{0x2c420234});
 PmcProfile p;p.prototype=true;
 auto readMap=[&](size_t a,auto& out){std::array<bool,20> seen{};auto start=at(a,20);
  for(unsigned j=0;j<20;++j){unsigned v=exe[start+j];pmc_require(v<20&&!seen[v],"PMC: invalid prototype channel map");out[j]=v;seen[v]=true;}
 };
 readMap(0x800937a0,p.channel);readMap(0x800937b4,p.mirrorChannel);
 auto scale=word(0x8008f764);pmc_require(scale>0&&scale<=4096,"PMC: invalid prototype scale");
 p.scale=int(scale);p.fromExecutable=p.scaleFromExecutable=p.mirrorFromExecutable=true;p.rootPlacementFromExecutable=pmcVerifyRootPlacement(exe,true);return p;
}
inline PmcProfile pmcPrototypePreviewProfile(){PmcProfile p;p.prototype=true;return p;}
inline bool pmcSpecialScale(const PmcEntry& entry,const PmcProfile& profile){
 // Neither July interpolation branch performs the retail move-ID override.
 return entry.hasId&&!profile.prototype&&(entry.id==376||entry.id==377||entry.id==503||entry.id==504);
}
// FE IDs belong to fluff.pmc, not the gameplay namespace. Match both the
// local ID and directory label, never apply an ID-only fallback.
inline std::optional<size_t> pmcRosterIdleIdRow(const PmcDirectory& directory,unsigned id){
 if(id>1)return std::nullopt;
 const std::string_view label=id?"FEIDLE2":"FEIDLE1";
 for(size_t i=0;i<directory.entries.size();++i){
  const auto& e=directory.entries[i];
  if(e.valid&&e.hasId&&e.id==id&&e.label==label)return i;
 }
 return std::nullopt;
}
inline std::optional<size_t> pmcRosterIdleRow(const PmcDirectory& directory,bool prototype){
 return pmcRosterIdleIdRow(directory,prototype?1u:0u);
}
// Original July FLUFF.OVR initializes ID 1 and wraps the counter at 2;
// retail initializes ID 0 and resets every time it completes. Check the
// exact code anchors before enabling any automatic alternating preview.
inline bool pmcVerifiedPrototypeIdleCycle(std::span<const uint8_t> overlay){
 constexpr size_t base=0x800b4260;
 const auto matches=[&](size_t address,std::initializer_list<uint32_t> words){
  size_t off=address-base;
  if(off>overlay.size()||words.size()>(overlay.size()-off)/4)return false;
  for(auto word:words){if(pmc_u32(overlay,off)!=word)return false;off+=4;}return true;
 };
 return matches(0x800cc594,{0x24020001,0x0c011ec4,0xa4820048})&&
  matches(0x800cc5c0,{0x94850048,0x24020001,0xafa00010,0xafa00014,0xafa20018,0x0c011c46,0xafa2001c})&&
  matches(0x800ccb0c,{0x94820048,0,0x24420001,0xa4820048,0x3042ffff,0x2c420002,0x14400002,0,0xa4800048})&&
  matches(0x800ccb38,{0x94850048,0x00c03821,0xac800040,0xafa00010,0xafa00014,0xafb60018,0x0c011c46});
}
struct PmcIdleSample {unsigned id,tick;};
inline PmcIdleSample pmcPrototypeIdleSample(unsigned sceneTick,unsigned firstDuration,unsigned secondDuration){
 pmc_require(firstDuration>0&&secondDuration>0&&firstDuration<=255&&secondDuration<=255,"PMC idle: invalid clip duration");
 unsigned t=sceneTick%(firstDuration+secondDuration);
 return t<firstDuration?PmcIdleSample{1,t}:PmcIdleSample{0,t-firstDuration};
}
inline constexpr unsigned pmcPreviewFPS=30;
// Preview only: both tracks keep their native 30 Hz timing. The shorter
// track holds its last sample; no contact trigger or time stretch is inferred.
inline unsigned pmcHoldTick(unsigned tick,unsigned duration){
 pmc_require(duration>0,"PMC preview: zero duration");return std::min(tick,duration-1);
}
inline unsigned pmcPairDuration(unsigned primary,unsigned response){
 pmc_require(primary>0&&response>0,"PMC preview: zero pair duration");return std::max(primary,response);
}

inline unsigned pmcPlaybackTick(unsigned start,uint64_t milliseconds,unsigned duration){
 pmc_require(duration!=0,"PMC: zero duration");
 // Split before multiplying to avoid overflow even for a long-running clock.
 return unsigned((uint64_t(start)%duration+(milliseconds/1000%duration)*pmcPreviewFPS+
                  (milliseconds%1000)*pmcPreviewFPS/1000)%duration);
}
using PmcAngles=std::array<std::array<double,3>,20>; // PSX angle units (4096/revolution)
struct PmcClip {
 unsigned id{},duration{},mode{};
 bool hasId=false;
 std::vector<unsigned> ticks;
 std::vector<PmcAngles> keys;
 std::vector<std::array<double,3>> rootKeys;
};
inline unsigned pmc_bits(std::span<const uint8_t> b,size_t bit,unsigned width) {
 pmc_require(width<=24&&bit<=b.size()*8&&width<=b.size()*8-bit,"PMC: packed channel outside record");
 unsigned value=0;
 for(unsigned k=0;k<width;++k)value|=unsigned((b[(bit+k)/8]>>((bit+k)%8))&1u)<<k;
 return value;
}
inline PmcClip decodePmcClip(std::span<const uint8_t> bank,const PmcEntry& entry,const PmcProfile& profile={}) {
 pmc_require(entry.valid&&entry.offset<entry.end&&entry.end<=bank.size(),"PMC: invalid entry");
 auto b=bank.subspan(entry.offset,entry.end-entry.offset);
 // 20 angle descriptors + one additional translation descriptor, then mode.
 constexpr size_t header=344;
 size_t footer=entry.footer,footerFields=entry.hasId?6:2;
 pmc_require(footer>=header&&footer<=b.size()&&b.size()-footer>=footerFields,"PMC: unsupported motion header/footer");
 pmc_require(pmc_u16(b,0)==0x105,"PMC: unsupported motion record signature");
 size_t timing=footer+(entry.hasId?4:0);
 unsigned n=b[timing+1];pmc_require(n&&n<=b.size()-timing-2,"PMC: invalid keyframe table");
 PmcClip clip;clip.id=entry.id;clip.hasId=entry.hasId;clip.duration=b[timing];clip.mode=b[342];
 auto timeline=b.subspan(timing+2,n);
 for(unsigned v:timeline){
  pmc_require(clip.ticks.empty()||v>clip.ticks.back(),"PMC: non-increasing keyframe timeline");clip.ticks.push_back(v);
 }
 pmc_require(clip.ticks.front()==0&&clip.duration>0&&clip.ticks.back()+1==clip.duration,"PMC: incompatible timeline duration");
 clip.keys.resize(n);
 // SLUS 0x80055C04 / 0x80055C10 have branch delay slots:
 // FF jumps with shift 11; FE falls through to shift 10; 00
 // takes the second branch with shift 12. Do not reverse 00 and FE.
 // The ID-less anim01 bank is a different packing convention: paired
 // timelines/base vectors demonstrate approximately 4x finer deltas
 // for mode 2 than numbered mode 0 (mode 1 remains a hypothesis).
 unsigned shift=12;
 if(clip.mode==254)shift=10;
 else if(clip.mode==255)shift=11;
 else if(!entry.hasId&&clip.mode==1)shift=13;
 else if(!entry.hasId&&clip.mode==2)shift=14;
 // Numbered compact animfe mode 1: direct native unpacker uses shift 12.
 // The original bank loader path is untraced; preview remains experimental.
 else if(entry.compact&&entry.hasId&&clip.mode==1)shift=12;
 else pmc_require(clip.mode==0,"PMC: unsupported motion quantization");
 size_t rootStream=pmc_u16(b,332);
 pmc_require(rootStream>=header&&rootStream<=footer&&size_t(n)*6<=footer-rootStream,"PMC: root track truncated");
 for(unsigned i=0;i<n;++i)clip.rootKeys.push_back({double(pmc_s16(b,rootStream+i*6)),double(pmc_s16(b,rootStream+i*6+2)),double(pmc_s16(b,rootStream+i*6+4))});
 std::array<bool,20> seen{};
 const bool specialScale=pmcSpecialScale(entry,profile);
 pmc_require(profile.scale>0&&profile.scale<=4096,"PMC: invalid rotation scale");
 for(unsigned joint=0;joint<20;++joint){
  unsigned channel=profile.channel[joint];pmc_require(channel<20&&!seen[channel],"PMC: invalid channel permutation");seen[channel]=true;
  size_t d=6+16*channel,stream=pmc_u16(b,d+6);
  unsigned flags=pmc_u16(b,d+8);
  std::array<unsigned,3> widths{pmc_u16(b,d+10),pmc_u16(b,d+12),pmc_u16(b,d+14)};
  unsigned stride=0;
  for(unsigned a=0;a<3;++a){pmc_require(widths[a]<=24,"PMC: unsupported packed width");
   pmc_require((flags&(1u<<a))||widths[a]==0,"PMC: inactive channel has packed width");
   stride+=widths[a];
  }
  if(stride){
   pmc_require(stream>=header&&stream<=rootStream,"PMC: packed stream outside data");
   pmc_require(size_t(stride)*n<=(rootStream-stream)*8,"PMC: packed stream truncated");
  }
  const unsigned scale=(joint==1||specialScale)?364:unsigned(profile.scale);
  for(unsigned i=0;i<n;++i){
   size_t bit=size_t(i)*stride;
   auto packed=stride?b.subspan(stream,footer-stream):std::span<const uint8_t>{};
   for(unsigned a=0;a<3;++a){
    int base=(pmc_s16(b,d+2*a)*int(scale))>>12;
    unsigned value=0;
    if(flags&(1u<<a)){value=pmc_bits(packed,bit,widths[a]);bit+=widths[a];}
    // Original angle units, with unsigned packed deltas. Keep the low word
    // and signed shift semantics explicit, then interpret the resulting s16.
    int delta=std::bit_cast<int32_t>(uint32_t(value)*uint32_t(46603))>>shift;
    clip.keys[i][joint][a]=std::bit_cast<int16_t>(uint16_t(base+delta));
   }
  }
 }
 return clip;
}
// Native opposite-sign wrap; retain the documented linear preview fallback
// for same-sign out-of-range endpoints rather than introducing a full turn.
inline int16_t pmcInterpolateAngle(int x,int y,int weight) {
 if(std::abs(x-y)>2048){
  if(x<0&&y>=0)x+=4096;
  else if(y<0&&x>=0)y+=4096;
 }
 return std::bit_cast<int16_t>(uint16_t((int64_t(x)*(4096-weight)+int64_t(y)*weight)>>12));
}
inline PmcAngles samplePmc(const PmcClip& clip,double tick) {
 pmc_require(!clip.ticks.empty()&&clip.keys.size()==clip.ticks.size()&&std::isfinite(tick),"PMC: invalid animation time");
 auto hi=std::lower_bound(clip.ticks.begin(),clip.ticks.end(),tick);
 if(hi==clip.ticks.begin())return clip.keys.front();
 if(hi==clip.ticks.end())return clip.keys.back();
 size_t j=size_t(hi-clip.ticks.begin()),i=j-1;
 if(tick==*hi)return clip.keys[j];
 // Native Q12 weight (retail 5572C–55790, July equivalent); the
 // signed halfword wrap is performed only across opposite signs.
 int weight=int((uint64_t(tick*4096)-uint64_t(clip.ticks[i])*4096)/(clip.ticks[j]-clip.ticks[i]));
 PmcAngles out{};
 for(unsigned bone=0;bone<20;++bone)for(unsigned a=0;a<3;++a){
  int x=int(clip.keys[i][bone][a]),y=int(clip.keys[j][bone][a]);
  out[bone][a]=pmcInterpolateAngle(x,y,weight);
 }
 return out;
}
// Native actor +0x51 bit 0: select the mirrored descriptor map, then
// negate Y/Z *after* interpolation (signed Q12 rounding is asymmetric).
// This is a rotation-only pose option, not native world/root placement.
inline PmcAngles samplePmcPose(const PmcClip& clip,double tick,const PmcProfile& profile,bool mirror){
 auto normal=samplePmc(clip,tick);
 if(!mirror)return normal;
 pmc_require(profile.mirrorFromExecutable&&profile.channel[1]==profile.mirrorChannel[1],"PMC: mirror map unavailable");
 std::array<unsigned,20> inverse{};std::array<bool,20> seen{};
 for(unsigned j=0;j<20;++j){auto c=profile.channel[j];pmc_require(c<20&&!seen[c],"PMC: invalid normal map");inverse[c]=j;seen[c]=true;}
 seen.fill(false);PmcAngles out{};
 for(unsigned j=0;j<20;++j){auto c=profile.mirrorChannel[j];pmc_require(c<20&&!seen[c],"PMC: invalid mirror map");seen[c]=true;
  out[j]=normal[inverse[c]];
  for(unsigned a:{1u,2u})out[j][a]=std::bit_cast<int16_t>(uint16_t(-int(out[j][a])));
 }
 return out;
}
// Position samples are stored as three signed halfwords per keyframe in
// descriptor 20. Preview travel is relative to the first key, not game physics.
inline std::array<double,3> samplePmcRoot(const PmcClip& clip,double tick) {
 pmc_require(!clip.ticks.empty()&&clip.rootKeys.size()==clip.ticks.size()&&std::isfinite(tick),"PMC: invalid root track");
 auto hi=std::lower_bound(clip.ticks.begin(),clip.ticks.end(),tick);
 size_t right=size_t(hi-clip.ticks.begin());
 std::array<double,3> out{};
 if(!right||clip.ticks.size()==1)return out;
 if(right==clip.ticks.size())right--;
 size_t left=right-1;
 double f=std::clamp((tick-clip.ticks[left])/double(clip.ticks[right]-clip.ticks[left]),0.,1.);
 for(unsigned a=0;a<3;++a)out[a]=clip.rootKeys[left][a]*(1-f)+clip.rootKeys[right][a]*f-clip.rootKeys.front()[a];
 return out;
}
// Both original executables scale each root key before Q12 interpolation.
// This is the stable/default path (countdown zero, no action-ID 45 special
// branch). Retain the absolute scaled sample; the caller chooses its origin.
// This does not reproduce native world placement.
inline std::array<double,3> samplePmcRootAbsolute(const PmcClip& clip,double tick,bool mirror=false) {
 pmc_require(!clip.ticks.empty()&&clip.rootKeys.size()==clip.ticks.size()&&std::isfinite(tick),"PMC: invalid root track");
 constexpr std::array<int,3> scale{3686,3800,3686};
 auto key=[&](size_t i,unsigned a){return int64_t(clip.rootKeys[i][a])*scale[a]>>12;};
 auto hi=std::lower_bound(clip.ticks.begin(),clip.ticks.end(),tick);
 size_t right=size_t(hi-clip.ticks.begin());
 std::array<double,3> out{};
 if(!right||clip.ticks.size()==1){for(unsigned a=0;a<3;++a)out[a]=double(key(0,a));if(mirror)out[0]=-out[0];return out;}
 if(right==clip.ticks.size())right--;
 size_t left=right-1;
 double t=std::clamp(tick,double(clip.ticks[left]),double(clip.ticks[right]));
 int weight=int((uint64_t(t*4096)-uint64_t(clip.ticks[left])*4096)/(clip.ticks[right]-clip.ticks[left]));
 for(unsigned a=0;a<3;++a){
  auto sampled=(key(left,a)*(4096-weight)+key(right,a)*weight)>>12;
  out[a]=double(sampled);
 }
 // Main executable mirrors the sampled signed X halfword before world transform.
 if(mirror)out[0]=-out[0];
 return out;
}
inline std::array<double,3> samplePmcRootDefault(const PmcClip& clip,double tick){
 auto out=samplePmcRootAbsolute(clip,tick),origin=samplePmcRootAbsolute(clip,0);
 for(unsigned a=0;a<3;++a)out[a]-=origin[a];return out;
}

// Native rotation routines use signed Q12 matrix coefficients, arithmetic
// shifts and integer anchor transforms. Keep original mesh coordinates.
using PoseVec=std::array<double,3>;
using PoseMat=std::array<std::array<int,3>,3>;
inline PoseVec poseAdd(PoseVec a,const PoseVec& b){for(unsigned i=0;i<3;++i)a[i]+=b[i];return a;}
inline int pmcQ12(int64_t v){return int(v>>12);}
inline int pmcQMul(int a,int b){return pmcQ12(int64_t(a)*b);}
inline PoseVec poseMul(const PoseMat& m,const PoseVec& v){
 PoseVec out{};
 for(unsigned i=0;i<3;++i){int64_t sum=0;for(unsigned j=0;j<3;++j)sum+=int64_t(m[i][j])*int64_t(v[j]);out[i]=pmcQ12(sum);}
 return out;
}
inline PoseMat poseMatMul(const PoseMat& a,const PoseMat& b){
 PoseMat m{};for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j){
  int64_t sum=0;for(unsigned k=0;k<3;++k)sum+=int64_t(a[i][k])*b[k][j];
  m[i][j]=std::clamp(pmcQ12(sum),-32768,32767);
 }return m;
}
inline std::array<int,2> pmcSinCos(double angle){
 pmc_require(std::isfinite(angle)&&angle>=-32768&&angle<=32767,"PMC: invalid angle");
 // Both executables' 4096-entry packed sin/cos tables exactly equal
 // round(4096*sin/cos(2*pi*i/4096)); generate rather than distribute.
 static const auto table=[]{
  std::array<std::array<int,2>,4096> t{};
  for(unsigned i=0;i<t.size();++i){
   double v=i*(6.283185307179586476925286766559/4096.);
   t[i]={int(std::lround(4096*std::sin(v))),int(std::lround(4096*std::cos(v)))};
  }return t;
 }();
 return table[unsigned(int(angle))&4095];
}
inline PoseMat pmcRotation(PoseVec angle,bool root){
 const auto [sx,cx]=pmcSinCos(angle[0]);const auto [sy,cy]=pmcSinCos(angle[1]);const auto [sz,cz]=pmcSinCos(angle[2]);
 if(root){
  // Native root helper calls X, then Z, then Y; pre-multiply each.
  PoseMat rx{{{4096,0,0},{0,cx,-sx},{0,sx,cx}}},ry{{{cy,0,sy},{0,4096,0},{-sy,0,cy}}},rz{{{cz,-sz,0},{sz,cz,0},{0,0,4096}}};
  return poseMatMul(ry,poseMatMul(rz,rx));
 }
 // 8005D1A0 / 80060000: GPF shifts the individual products
 // before the sums (not a single floating Rz*Ry*Rx multiplication).
 const int cxsy=pmcQMul(cx,sy),sxsy=pmcQMul(sx,sy);
 return {{{pmcQMul(cz,cy),pmcQMul(cz,sxsy)-pmcQMul(cx,sz),pmcQMul(cz,cxsy)+pmcQMul(sx,sz)},
          {pmcQMul(sz,cy),pmcQMul(sz,sxsy)+pmcQMul(cx,cz),pmcQMul(sz,cxsy)-pmcQMul(sx,cz)},
          {-sy,pmcQMul(cy,sx),pmcQMul(cy,cx)}}};
}
inline ObjModel posePmcModel(const ObjModel& raw,std::span<const uint8_t> data,size_t start,const PmcAngles& angles,PoseVec rootTravel={},std::array<PoseVec,20>* jointOrigins=nullptr) {
 constexpr std::array<int,20> parents{11,-1,4,9,19,3,2,6,1,1,8,19,14,18,19,13,12,16,1,10};
 pmc_require(!raw.skeletalPose&&raw.groups.size()==19&&start<=data.size()&&data.size()-start>=404&&pmc_u32(data,start)==20,"PMC: incompatible model joint table");
 std::array<PoseVec,20> primary{},secondary{},origin{};std::array<PoseMat,20> world{};
 std::array<bool,20> done{};
 for(unsigned j=0;j<20;++j){
  size_t p=start+4+20*j;
  pmc_require(pmc_u32(data,p+16)==uint32_t(parents[j]),"PMC: unsupported model hierarchy");
  for(unsigned a=0;a<3;++a){primary[j][a]=pmc_s16(data,p+2*a);secondary[j][a]=pmc_s16(data,p+8+2*a);}
 }
 auto resolve=[&](auto&& self,unsigned j)->void{
  if(done[j])return;
  int parent=parents[j];auto rotation=pmcRotation(angles[j],parent<0);
  if(parent<0){world[j]=rotation;for(unsigned a=0;a<3;++a){pmc_require(std::isfinite(rootTravel[a])&&std::abs(rootTravel[a])<=65536,"PMC: invalid root travel");origin[j][a]=std::floor(rootTravel[a]);}}
  else{
   self(self,unsigned(parent));world[j]=poseMatMul(world[parent],rotation);
   origin[j]=poseAdd(poseAdd(origin[parent],poseMul(world[parent],primary[parent])),poseMul(world[j],secondary[j]));
  }
  done[j]=true;
 };
 for(unsigned j=0;j<20;++j)resolve(resolve,j);
 if(jointOrigins)*jointOrigins=origin;
 auto out=raw;
 for(unsigned g=0;g<19;++g){
  auto group=raw.groups[g];unsigned j=g+(g>=11);
  pmc_require(group.first<=raw.vertices.size()&&group.count<=raw.vertices.size()-group.first,"PMC: invalid model group");
  for(size_t i=group.first;i<group.first+group.count;++i){
   const auto& v=raw.vertices[i];auto p=poseAdd(origin[j],poseMul(world[j],PoseVec{double(v[0]),double(v[1]),double(v[2])}));
   for(unsigned a=0;a<3;++a){pmc_require(std::isfinite(p[a])&&p[a]>-32768.5&&p[a]<32767.5,"PMC: posed vertex overflow");out.vertices[i][a]=int16_t(std::lround(p[a]));}
  }
 }
 out.skeletalPose=true;return out;
}
}
