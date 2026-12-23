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
 bool valid=false,hasId=false;
 std::string label;
 std::string error;
};
struct PmcDirectory {
 unsigned layout{};
 std::vector<PmcEntry> entries;
};
inline PmcDirectory inspectPmc(std::span<const uint8_t> b) {
 pmc_require(b.size()>=4,"PMC: truncated bank header");
 size_t count=pmc_u16(b,0),stride=b[2]==0?12:4,table=4+count*stride;
 pmc_require(count>0&&count<=4096&&b[2]<=1&&table<=b.size(),"PMC: invalid bank directory");
 PmcDirectory out;out.layout=b[2];out.entries.resize(count);
 std::vector<size_t> starts;
 for(size_t i=0;i<count;++i){
  auto& e=out.entries[i];e.offset=pmc_u32(b,4+i*stride);e.hasId=(out.layout==0);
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
  bool numbered=record.size()-e.footer>=6&&pmc_u16(record,e.footer)<570&&
    pmc_u16(record,e.footer+2)==record.size()&&timingMatches(e.footer+4);
  bool unnumbered=out.layout==1&&timingMatches(e.footer);
  pmc_require(numbered!=unnumbered,"PMC: invalid or ambiguous footer layout");
  e.hasId=numbered;
  if(e.hasId){
   e.id=pmc_u16(record,e.footer);
   pmc_require(e.id<570,"PMC: ID outside verified retail table");
   pmc_require(pmc_u16(record,e.footer+2)==record.size(),"PMC: retail record extent mismatch");
  }
  e.valid=true;
 }catch(const std::exception& ex){e.error=ex.what();}
 return out;
}
struct PmcProfile {
 std::array<unsigned,20> channel{};
 int scale=336;
 bool fromExecutable=false;
 bool scaleFromExecutable=false;
 bool prototype=false;
 PmcProfile(){for(unsigned j=0;j<20;++j)channel[j]=j;}
};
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
 p.fromExecutable=true;return p;
}
// The prototype moved code and data; do not read retail absolute addresses.
// Recognize invariant instruction sequences, resolve their relocated LUI +
// signed-low operands, and reject ambiguous matches. This is a conservative
// compatibility probe, not a claim that every prototype decoder is identical.
inline PmcProfile pmcProfileFromPrototypeExe(std::span<const uint8_t> exe){
 pmc_require(exe.size()>=2048&&std::string(exe.begin(),exe.begin()+8)=="PS-X EXE","PMC: unsupported executable");
 size_t load=pmc_u32(exe,0x18),extent=pmc_u32(exe,0x1c);
 pmc_require(extent<=exe.size()-2048&&extent>=64,"PMC: invalid executable extent");
 auto code=exe.subspan(2048,extent);
 auto at=[&](size_t a,size_t n){
  pmc_require(a>=load&&a-load<=extent&&n<=extent-(a-load),"PMC: prototype lookup outside text");
  return a-load;
 };
 auto address=[](uint32_t hi,uint32_t lo){return uint32_t((hi&0xffffu)<<16)+uint32_t(int32_t(std::bit_cast<int16_t>(uint16_t(lo))));};
 std::set<uint32_t> maps,scales;
 bool decoder=false;
 for(size_t q=0;q+84<=code.size();q+=4){
  auto w=[&](size_t i){return pmc_u32(code,q+i*4);};
  // 20-channel descriptor unpacker, quantization branches and delay slots.
  if(w(0)==0x24460006&&w(1)==0x94c4000a&&w(2)==0x94d8000c&&w(3)==0x94d9000e&&
     w(9)==0x90a20156&&w(11)==0x240300ff&&w(12)==0x10430005&&w(13)==0x240f000b&&
     w(14)==0x240300fe&&w(15)==0x14430002&&w(16)==0x240f000c&&w(17)==0x240f000a)decoder=true;
  // Map reference from the animation interpolation path; only addresses vary.
  if((w(0)&0xffff0000)==0x3c020000&&(w(1)&0xffff0000)==0x24420000&&
     w(2)==0x02402021&&w(3)==0x00002821&&w(4)==0xafa200a4)
   maps.insert(address(w(0),w(1)));
  if((w(0)&0xffff0000)==0x3c020000&&(w(1)&0xffff0000)==0x24420000&&
     w(2)==0xafa200a4&&w(3)==0x0000b021&&w(4)==0x02c0a821&&w(5)==0x02c08821)
   maps.insert(address(w(0),w(1)));
  // Base scale load plus special joint constant in the descriptor loader.
  if(w(0)==0x24020001&&w(1)==0x12020004&&(w(2)&0xffff0000)==0x3c020000&&
     (w(3)&0xffff0000)==0x8c420000&&(w(4)&0xfc000000)==0x08000000&&w(6)==0x2402016c)
   scales.insert(address(w(2),w(3)));
 }
 pmc_require(decoder&&maps.size()==1&&scales.size()==1,"PMC: relocated prototype decoder/lookups not uniquely matched");
 PmcProfile p;p.prototype=true;
 size_t map=at(*maps.begin(),20);std::array<bool,20> seen{};
 for(unsigned j=0;j<20;++j){unsigned v=code[map+j];pmc_require(v<20&&!seen[v],"PMC: invalid prototype channel map");p.channel[j]=v;seen[v]=true;}
 auto scale=pmc_u32(code,at(*scales.begin(),4));pmc_require(scale>0&&scale<=4096,"PMC: invalid prototype scale");
 p.scale=int(scale);p.fromExecutable=p.scaleFromExecutable=true;return p;
}
inline PmcProfile pmcPrototypePreviewProfile(){PmcProfile p;p.prototype=true;return p;}
inline bool pmcSpecialScale(const PmcEntry& entry,const PmcProfile& profile){
 if(!entry.hasId)return false;
 if(!profile.prototype)return entry.id==376||entry.id==377||entry.id==503||entry.id==504;
 // Exact matching payloads identify the shifted gameplay IDs. Require the
 // matching family label too: old, unassociated banks retain other ID sets.
 auto label=obj_lower(entry.label);
 return ((entry.id==370||entry.id==371)&&label=="toehold")||
        ((entry.id==497||entry.id==498)&&label=="thrtlft");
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
inline PmcAngles samplePmc(const PmcClip& clip,double tick) {
 pmc_require(!clip.ticks.empty()&&clip.keys.size()==clip.ticks.size()&&std::isfinite(tick),"PMC: invalid animation time");
 auto hi=std::lower_bound(clip.ticks.begin(),clip.ticks.end(),tick);
 if(hi==clip.ticks.begin())return clip.keys.front();
 if(hi==clip.ticks.end())return clip.keys.back();
 size_t j=size_t(hi-clip.ticks.begin()),i=j-1;
 if(tick==*hi)return clip.keys[j];
 double f=(tick-clip.ticks[i])/double(clip.ticks[j]-clip.ticks[i]);PmcAngles out{};
 for(unsigned bone=0;bone<20;++bone)for(unsigned a=0;a<3;++a){
  double x=clip.keys[i][bone][a],y=clip.keys[j][bone][a];
  out[bone][a]=x+std::remainder(y-x,4096.)*f;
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
// Preview-only forward kinematics for the existing V6 rigid groups. Separate
// parent-side and child-side offsets are transformed in their own spaces.
// Float rotations are deliberately not an exact PS1 GTE implementation.
using PoseVec=std::array<double,3>;
using PoseMat=std::array<PoseVec,3>;
inline PoseVec poseAdd(PoseVec a,const PoseVec& b){for(unsigned i=0;i<3;++i)a[i]+=b[i];return a;}
inline PoseVec poseMul(const PoseMat& m,const PoseVec& v){
 PoseVec out{};for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)out[i]+=m[i][j]*v[j];return out;
}
inline PoseMat poseMatMul(const PoseMat& a,const PoseMat& b){
 PoseMat m{};for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)for(unsigned k=0;k<3;++k)m[i][j]+=a[i][k]*b[k][j];return m;
}
inline PoseMat pmcRotation(PoseVec angle,bool root){
 constexpr double radians=6.283185307179586476925286766559/4096.;
 double x=angle[0]*radians,y=angle[1]*radians,z=angle[2]*radians;
 double cx=std::cos(x),sx=std::sin(x),cy=std::cos(y),sy=std::sin(y),cz=std::cos(z),sz=std::sin(z);
 PoseMat rx{{{1.,0.,0.},{0.,cx,-sx},{0.,sx,cx}}},ry{{{cy,0.,sy},{0.,1.,0.},{-sy,0.,cy}}},rz{{{cz,-sz,0.},{sz,cz,0.},{0.,0.,1.}}};
 return root?poseMatMul(ry,poseMatMul(rz,rx)):poseMatMul(rz,poseMatMul(ry,rx));
}
inline ObjModel posePmcModel(const ObjModel& raw,std::span<const uint8_t> data,size_t start,const PmcAngles& angles,PoseVec rootTravel={}) {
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
  if(parent<0){world[j]=rotation;origin[j]=rootTravel;}
  else{
   self(self,unsigned(parent));world[j]=poseMatMul(world[parent],rotation);
   origin[j]=poseAdd(poseAdd(origin[parent],poseMul(world[parent],primary[parent])),poseMul(world[j],secondary[j]));
  }
  done[j]=true;
 };
 for(unsigned j=0;j<20;++j)resolve(resolve,j);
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
