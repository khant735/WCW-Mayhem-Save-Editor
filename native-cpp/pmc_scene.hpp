#pragma once
#include "pmc_weapon.hpp"
namespace mayhem {
inline constexpr size_t pmcOpponentSlots=59;
enum class PmcSceneMode { AutoResponse, Idle, Manual, Bind };
struct PmcSceneSlot {
 std::string model,bank;
 size_t row{};
 PmcSceneMode mode=PmcSceneMode::AutoResponse;
 bool visible=true,weapon=true,rootTravel=false;
 unsigned responseVariant=0;
 PoseVec position{};
 int yawDegrees=180;
};
inline PoseVec pmcSceneGrid(size_t slot){
 pmc_require(slot<pmcOpponentSlots,"PMC scene: slot out of range");
 // The primary is at the origin. Every additional slot has its own position.
 constexpr int columns[]{0,1,-1,2,-2,3,-3,4};
 return {double(columns[slot%8]*750),0.,double((1+slot/8)*750)};
}
inline std::array<PmcSceneSlot,pmcOpponentSlots> pmcSceneDefaults(){
 std::array<PmcSceneSlot,pmcOpponentSlots> out{};
 for(size_t i=0;i<out.size();++i)out[i].position=pmcSceneGrid(i);
 return out;
}
inline std::optional<unsigned> pmcSceneResponse(const PmcMetadataTable& metadata,unsigned actorId,unsigned variant){
 if(actorId>=metadata.size()||variant>=5||metadata[actorId].responseRole)return {};
 int id=metadata[actorId].responses[variant];
 if(id<0||size_t(id)>=metadata.size()||unsigned(id)==actorId)return {};
 return unsigned(id);
}
inline std::optional<size_t> pmcSceneUniqueRow(const PmcDirectory& dir,unsigned id){
 std::optional<size_t> out;
 for(size_t i=0;i<dir.entries.size();++i){const auto& row=dir.entries[i];
  if(row.valid&&row.hasId&&row.id==id){if(out)return {};out=i;}}
 return out;
}
// One integer 30 Hz clock, no time stretching. Native reaction trigger delays
// are unknown; hold the final response frame instead of restarting mid-move.
inline unsigned pmcSceneTick(unsigned tick,unsigned duration,bool response){
 pmc_require(duration>0,"PMC scene: zero duration");
 return response?std::min(tick,duration-1):tick%duration;
}
struct PmcSceneMaterialRange {unsigned first{},count{};};
inline void appendPmcSceneInstance(ObjModel& scene,const ObjModel& instance,
 const PoseVec& position,int yawDegrees,PmcSceneMaterialRange materials,
 bool includeReference=true){
 pmc_require(yawDegrees>=-360&&yawDegrees<=360,"PMC scene: yaw out of range");
 for(double v:position)pmc_require(std::isfinite(v)&&std::abs(v)<=30000,"PMC scene: invalid position");
 auto vb=scene.vertices.size(),gb=scene.groups.size();
 pmc_require(vb+instance.vertices.size()<=4*1024*1024&&scene.faces.size()+instance.faces.size()<=512*1024,"PMC scene: mesh budget exceeded");
 auto rotation=pmcRotation({0.,double(yawDegrees*4096/360),0.},true);
 auto transform=[&](const auto& src){
  std::vector<std::array<int16_t,3>> result;result.reserve(src.size());
  for(const auto& v:src){auto p=poseAdd(poseMul(rotation,PoseVec{double(v[0]),double(v[1]),double(v[2])}),position);
   for(double x:p)pmc_require(x>=-32768&&x<=32767,"PMC scene: transformed vertex outside s16");
   result.push_back({int16_t(p[0]),int16_t(p[1]),int16_t(p[2])});}
  return result;
 };
 // Do not mutate the scene if a slot has invalid coordinates or indices.
 for(const auto& f:instance.faces){pmc_require(f.count==3||f.count==4,"PMC scene: invalid face count");
  for(unsigned i=0;i<f.count;++i)pmc_require(f.index[i]<instance.vertices.size(),"PMC scene: invalid geometry index");}
 auto vertices=transform(instance.vertices);
 std::vector<std::array<int16_t,3>> reference;
 if(includeReference)reference=transform(instance.previewReference.empty()?instance.vertices:instance.previewReference);
 if(includeReference&&scene.previewReference.empty()&&!scene.vertices.empty())scene.previewReference=scene.vertices;
 scene.vertices.insert(scene.vertices.end(),vertices.begin(),vertices.end());
 scene.previewReference.insert(scene.previewReference.end(),reference.begin(),reference.end());
 for(auto g:instance.groups){g.first+=vb;scene.groups.push_back(g);}
 for(auto f:instance.faces){
  f.group+=unsigned(gb);
  for(unsigned i=0;i<f.count;++i)f.index[i]+=unsigned(vb);
  if(f.textured){auto rebase=[&](unsigned m){return m<materials.count?materials.first+m:65536u;};f.material=rebase(f.material);f.alternateMaterial=rebase(f.alternateMaterial);}
  scene.faces.push_back(f);
 }
 scene.skeletalPose|=instance.skeletalPose;
}
}
