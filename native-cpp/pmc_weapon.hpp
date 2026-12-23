#pragma once
#include "pmc_catalog.hpp"
namespace mayhem {
// PMO is a separate bank of rigid rotations, indexed by the actor's PMC ID.
struct PmoEntry {std::string label; unsigned id{},sizeHint{}; size_t offset{},end{}; char family()const{return label.empty()?0:label.back();}};
inline std::vector<PmoEntry> inspectPmo(std::span<const uint8_t> b){
 pmc_require(b.size()>=4&&b[0]==1&&b[1]==0x4e,"PMO: unsupported header");
 unsigned count=pmc_u16(b,2);pmc_require(count&&count<=570,"PMO: invalid count");
 size_t p=4;std::vector<PmoEntry> out;std::set<unsigned> ids;
 for(unsigned i=0;i<count;++i){
  PmoEntry e;
  while(p<b.size()&&b[p]){pmc_require(b[p]>=32&&b[p]<127&&e.label.size()<31,"PMO: invalid label");e.label+=char(b[p++]);}
  pmc_require(p<b.size()&&!e.label.empty(),"PMO: truncated name");p=(p+4)&~size_t(3);
  e.sizeHint=pmc_u16(b,p);e.id=pmc_u16(b,p+2);e.offset=pmc_u32(b,p+4);p+=8;
  pmc_require(e.offset<=32767&&e.id<570&&ids.insert(e.id).second,"PMO: invalid native offset or duplicate ID");
  pmc_require(e.label.size()>=3&&e.label[e.label.size()-2]=='_'&&(e.family()=='B'||e.family()=='C'||e.family()=='T'),"PMO: unsupported prop family");
  out.push_back(e);
 }
 for(size_t i=0;i<out.size();++i){
  auto& e=out[i];auto next=i+1<out.size()?out[i+1].offset:b.size()-p;
  pmc_require(e.offset<next&&next<=b.size()-p&&(next-e.offset)/4==e.sizeHint,"PMO: inconsistent record extent");
  e.end=p+next;e.offset+=p;
 }
 return out;
}
inline const PmoEntry* matchingPmo(const std::vector<PmoEntry>& rows,std::string_view bank,const PmcEntry& e){
 if(!e.valid||!e.hasId||(bank!="wpn_pw.pmc"&&bank!="base_pw.pmc"))return nullptr;
 for(const auto& row:rows)if(row.id==e.id&&((bank=="base_pw.pmc")== (row.family()=='T'))){
  auto stem=std::string_view(row.label).substr(0,row.label.size()-2);
  // PMC's fixed label field truncates CHRSRING to CHRSRIN.
  if(!e.label.empty()&&stem.starts_with(e.label))return &row;
 }return nullptr;
}
struct PmoClip {PmoEntry entry;std::vector<unsigned> ticks;std::vector<PoseVec> keys;unsigned spillKeys{},unusedKeys{};};
inline int pmoAngle(uint16_t value){return (((int(value)-32768)>>3)+1)>>1;}
inline PmoClip decodePmo(std::span<const uint8_t> b,const PmoEntry& e,const PmcClip& actor){
 pmc_require(actor.hasId&&actor.id==e.id&&!actor.ticks.empty()&&actor.ticks.size()==actor.keys.size(),"PMO: missing matching actor timeline");
 pmc_require(e.offset<e.end&&e.end<=b.size(),"PMO: invalid record");
 PmoClip out;out.entry=e;out.ticks=actor.ticks;
 size_t n=actor.ticks.size(),physical=(e.end-e.offset)/6;
 pmc_require(n<=(b.size()-e.offset)/6,"PMO: key outside bank");
 if(n>physical){
  // Three original records use the next six bytes, as the native
  // sampler is bounded by PMC time, not by PMO descriptor length.
  pmc_require(n==physical+1&&(e.label=="CHRSWNG_C"||e.label=="CHRDROP_C"||e.label=="BATSRING_B"),"PMO: unexpected short track");
  out.spillKeys=1;
 }else out.unusedKeys=unsigned(physical-n);
 for(size_t i=0;i<n;++i){PoseVec v{};for(size_t a=0;a<3;++a)v[a]=pmoAngle(pmc_u16(b,e.offset+i*6+a*2));out.keys.push_back(v);}
 return out;
}
inline PoseVec samplePmo(const PmoClip& clip,double tick){
 pmc_require(!clip.ticks.empty()&&clip.ticks.size()==clip.keys.size()&&std::isfinite(tick),"PMO: invalid time");
 auto hi=std::lower_bound(clip.ticks.begin(),clip.ticks.end(),tick);
 if(hi==clip.ticks.begin())return clip.keys.front();
 if(hi==clip.ticks.end())return clip.keys.back();
 size_t j=hi-clip.ticks.begin(),i=j-1;if(tick==*hi)return clip.keys[j];
 int w=int((uint64_t(tick*4096)-uint64_t(clip.ticks[i])*4096)/(clip.ticks[j]-clip.ticks[i]));
 PoseVec v{};for(unsigned a=0;a<3;++a){int x=int(clip.keys[i][a]),y=int(clip.keys[j][a]);if(std::abs(x-y)>2048){if(x<0)x+=4096;else if(y<0)y+=4096;}v[a]=std::bit_cast<int16_t>(uint16_t((x*(4096-w)+y*w)>>12));}return v;
}
inline PoseVec pmoAttachment(const std::array<PoseVec,20>& joints,bool belt,int actorHeight=0){
 PoseVec p{};for(unsigned a=0;a<3;++a)p[a]=std::bit_cast<int16_t>(uint16_t(int(joints[7][a])+int(joints[17][a])))>>1;
 p[1]+=belt?26+actorHeight:-26-actorHeight;return p;
}
inline ObjModel posePmoModel(const ObjModel& prop,const PmoClip& clip,double tick,PoseVec translation={}){
 pmc_require(!prop.skeletalPose,"PMO: expected rigid geometry");auto out=prop;
 // Native entity rotation mode 1 (GAME 800B21CC): X, Z, Y.
 auto rotation=pmcRotation(samplePmo(clip,tick),true);
 for(auto& v:out.vertices){auto p=poseAdd(poseMul(rotation,PoseVec{double(v[0]),double(v[1]),double(v[2])}),translation);
  for(unsigned a=0;a<3;++a){pmc_require(p[a]>=-32768&&p[a]<=32767,"PMO: vertex overflow");v[a]=int16_t(p[a]);}}
 out.previewReference=prop.vertices;return out;
}
inline ObjModel appendPmoModel(ObjModel actor,const ObjModel& prop,unsigned textureBase,unsigned textureCount){
 auto vb=actor.vertices.size(),gb=actor.groups.size();
 actor.vertices.insert(actor.vertices.end(),prop.vertices.begin(),prop.vertices.end());
 for(auto g:prop.groups){g.first+=vb;actor.groups.push_back(g);}
 for(auto f:prop.faces){f.group+=unsigned(gb);for(unsigned i=0;i<f.count;++i)f.index[i]+=unsigned(vb);
  if(f.textured){f.material=f.material<textureCount?textureBase+f.material:65536u;f.alternateMaterial=f.alternateMaterial<textureCount?textureBase+f.alternateMaterial:65536u;}actor.faces.push_back(f);}
 return actor;
}
inline std::array<unsigned,14> pmoRetailModelSlots(std::span<const uint8_t> overlay){
 constexpr size_t base=0x800b08e0;
 pmc_require(pmc_u32(overlay,0x800b21cc-base)==0x0c0111a9&&pmc_u32(overlay,0x800b22fc-base)==0x0c0151b1&&pmc_u32(overlay,0x800b23c8-base)==0x0c0111ae,"PMO: retail GAME overlay anchors unmatched");
 std::array<unsigned,14> slots{};for(size_t i=0;i<slots.size();++i){slots[i]=pmc_u16(overlay,0x800b0930-base+i*2);pmc_require(slots[i]<192,"PMO: invalid model slot");}return slots;
}
inline char pmoModelFamily(std::string_view name){
 if(name=="bat.p3o"||name=="bat2.p3o")return 'B';
 if(name=="chair.p3o")return 'C';
 if(name=="tt_belt.p3o")return 'T';
 return 0;
}
inline std::string_view pmoPreviewModel(char family){return family=='B'?"bat.p3o":family=='C'?"chair.p3o":family=='T'?"tt_belt.p3o":"";}
}
