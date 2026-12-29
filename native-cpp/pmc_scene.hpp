#pragma once
#include "pmc_weapon.hpp"
#include <set>
#include <string_view>
namespace mayhem {
inline constexpr size_t pmcOpponentSlots=59,pmcCommentatorSlots=4,pmcRefereeSlots=3;
inline constexpr size_t pmcAdditionalSlots=pmcOpponentSlots+pmcCommentatorSlots+pmcRefereeSlots;
inline constexpr size_t pmcSceneCapacity=1+pmcAdditionalSlots;
enum class PmcSceneRole { Opponent, Commentator, Referee };
inline PmcSceneRole pmcSlotRole(size_t slot){
 pmc_require(slot<pmcAdditionalSlots,"PMC scene: slot out of range");
 return slot<pmcOpponentSlots?PmcSceneRole::Opponent:slot<pmcOpponentSlots+pmcCommentatorSlots?PmcSceneRole::Commentator:PmcSceneRole::Referee;
}
inline std::string pmcSceneSlotLabel(size_t slot){
 switch(pmcSlotRole(slot)){
 case PmcSceneRole::Opponent:return "Opponent "+std::to_string(slot+1);
 case PmcSceneRole::Commentator:return "Commentary "+std::to_string(slot-pmcOpponentSlots+1);
 default:return "Referee "+std::to_string(slot-pmcOpponentSlots-pmcCommentatorSlots+1);
 }
}
inline constexpr std::array<const char*,4> pmcCommentatorModels{
 "mg_psx.p3o","eb_psx.p3o","jh_psx.p3o","dd_psx.p3o"};
inline constexpr std::string_view pmcRefereeTemplate="caw:ref"; // reserved template ID, not an archive filename
inline bool pmcUnresolvedTemplate(std::string_view model){return model.starts_with("caw:");}
// Verified PCH wrestler codes; manager/official codes MG DD EB JH SO excluded.
// The two hidden wrestlers and known costume aliases have distinct archive names.
inline std::string pmcWrestlerIdentity(std::string model){
 model=obj_lower(std::move(model));
 if(model=="mr_psx.p3o")return "rm";
 if(model=="bg_psx.p3o")return "go";
 if(model=="sr_psx.p3o")return "sy";
 if(model=="st_psx.p3o")return "ws";
 if(model.size()!=10||!model.ends_with("_psx.p3o"))return {};
 auto code=model.substr(0,2);
 constexpr std::string_view wrestlers=" aw aa bb bw bl bd be bt bh mb cg cb cj ch dm dp di eg em go hh ho jg ka kz kk kn bk ko lp lx ll lj ns pi ps mm ra rm rf rs sa sh sn ss sg sm sy ws wr me tm ";
 return wrestlers.find(" "+code+" ")!=std::string_view::npos?code:std::string{};
}
// Costume identity differs from wrestler identity: retain genuine alternate appearances.
inline std::string pmcRosterFillKey(std::string model){
 model=obj_lower(std::move(model));
 if(model=="st_psx.p3o")return "st";
 if(model=="mr_psx.p3o")return "mr";
 return pmcWrestlerIdentity(model);
}
inline bool pmcDeveloperModel(std::string model){
 model=obj_lower(std::move(model));return model=="ta_psx.p3o"||model=="nn_psx.p3o";
}
// NGGDYNLN selects LINKINFO slots 1–4. Slots 1 and 2 are the
// unnamed test-case/jobber candidates; slots 3 and 4 are developers.
inline bool pmcJobberCandidate(std::string model){
 model=obj_lower(std::move(model));return model=="sj_psx.p3o"||model=="tf_psx.p3o";
}
struct PmcRosterFillOptions {bool caws=false,duplicates=false,jobbers=false,developers=false;};
struct PmcSceneRosterEntry {
 std::string first,second; // archive key (or reserved template ID), display label
 std::string identity;
 bool caw=false,available=true;
 bool animated=true;
};
enum class PmcSceneMode { AutoResponse, Idle, Manual, Bind };
struct PmcSceneSlot {
 std::string model,bank;
 size_t row{};
 PmcSceneMode mode=PmcSceneMode::AutoResponse;
 bool visible=true,weapon=true,rootTravel=false;
 unsigned responseVariant=0;
 unsigned responseDelay=0; // user inspection offset, not native timing
 bool manualOneShot=false;
 bool mirrorPose=false; // manual native rotation mirror; not world placement
 PoseVec position{};
 int yawDegrees=180;
};
// A blank first opponent is implicit only when it remains a visible Auto
// Response slot. Preserve the user's variant, delay, yaw and positioning.
inline bool pmcImplicitResponse(const PmcSceneSlot& slot,bool autoFirst){
 return autoFirst&&slot.model.empty()&&slot.visible&&slot.mode==PmcSceneMode::AutoResponse;
}
inline PmcSceneSlot pmcResolveImplicitResponse(PmcSceneSlot slot,const std::string& model,bool primaryRoot){
 slot.model=model;
 slot.rootTravel=primaryRoot||slot.rootTravel;
 return slot;
}
inline bool pmcSceneHoldTrack(const PmcSceneSlot& slot,bool flaggedResponse){
 return flaggedResponse||(slot.mode==PmcSceneMode::Manual&&slot.manualOneShot);
}
inline PoseVec pmcSceneGrid(size_t slot){
 pmc_require(slot<pmcAdditionalSlots,"PMC scene: slot out of range");
 if(pmcSlotRole(slot)==PmcSceneRole::Commentator)return {double((int(slot-pmcOpponentSlots)*2-3)*750),0.,-2250.};
 if(pmcSlotRole(slot)==PmcSceneRole::Referee)return {double((int(slot-pmcOpponentSlots-pmcCommentatorSlots)-1)*750),0.,-750.};
 // The primary is at the origin. Every additional slot has its own position.
 constexpr int columns[]{0,1,-1,2,-2,3,-3,4};
 return {double(columns[slot%8]*750),0.,double((1+slot/8)*750)};
}
inline std::array<PmcSceneSlot,pmcAdditionalSlots> pmcSceneDefaults(){
 std::array<PmcSceneSlot,pmcAdditionalSlots> out{};
 for(size_t i=0;i<out.size();++i){
  auto& slot=out[i];slot.position=pmcSceneGrid(i);
  if(pmcSlotRole(i)==PmcSceneRole::Opponent)continue;
  slot.mode=PmcSceneMode::Idle;slot.visible=false;slot.weapon=false;slot.yawDegrees=0;
  slot.model=pmcSlotRole(i)==PmcSceneRole::Commentator?pmcCommentatorModels[i-pmcOpponentSlots]:std::string(pmcRefereeTemplate);
 }
 return out;
}
// Fill only the match opponents. Retain alternate appearances, but never silently repeat aliases or use component
// meshes to fill the remaining slots; explicit duplicate mode may cycle candidates.
inline size_t pmcFillRoster(std::array<PmcSceneSlot,pmcAdditionalSlots>& slots,
 const std::vector<PmcSceneRosterEntry>& roster,const std::string& primary,PmcRosterFillOptions options={}){
 std::set<std::string> seen;
 auto canonical=pmcRosterFillKey(primary);if(!canonical.empty())seen.insert(canonical);
 if(!primary.empty())seen.insert(obj_lower(primary));
 std::vector<const PmcSceneRosterEntry*> candidates;
 for(const auto& r:roster){
  if(!r.available)continue;
  if(r.caw){if(!options.caws)continue;}
  else if(pmcDeveloperModel(r.first)){if(!options.developers)continue;}
  else if(pmcJobberCandidate(r.first)){if(!options.jobbers)continue;}
  else if(pmcRosterFillKey(r.first).empty())continue;
  candidates.push_back(&r);
 }
 // A static Goldberg alias must not win alphabetic order over the skeletal GO.
 // Stable partition preserves the display order among animated entries.
 std::stable_partition(candidates.begin(),candidates.end(),[](auto* r){return r->animated;});
 if(!options.duplicates)std::erase_if(candidates,[&](auto* r){
  auto key=pmcRosterFillKey(r->first);
  if(key.empty())key=obj_lower(r->first);
  return !seen.insert(key).second;
 });
 size_t filled=0;
 for(size_t i=0;i<pmcOpponentSlots;++i){
  auto& slot=slots[i];auto pos=slot.position;auto yaw=slot.yawDegrees;
  slot=PmcSceneSlot{};slot.position=pos;slot.yawDegrees=yaw;
  if(candidates.empty()||(!options.duplicates&&i>=candidates.size()))continue;
  slot.model=candidates[i%candidates.size()]->first;++filled;
 }
 return filled;
}
inline std::optional<unsigned> pmcSceneResponse(const PmcMetadataTable& metadata,unsigned actorId,unsigned variant){
 if(actorId>=metadata.size()||variant>=5||metadata[actorId].responseRole)return {};
 int id=metadata[actorId].responses[variant];
 if(id<0||size_t(id)>=metadata.size()||unsigned(id)==actorId)return {};
 // A contextual ID is not necessarily a victim animation. Keep unflagged
 // transitions available for manual inspection; never auto-cast them as victims.
 if(!metadata[size_t(id)].responseRole)return {};
 return unsigned(id);
}
inline std::optional<size_t> pmcSceneUniqueRow(const PmcDirectory& dir,unsigned id){
 std::optional<size_t> out;
 for(size_t i=0;i<dir.entries.size();++i){const auto& row=dir.entries[i];
  if(row.valid&&row.hasId&&row.id==id){if(out)return {};out=i;}}
 return out;
}
// Shared authored-frame preview. Native root accessor and render mirror
// anchors are required; only the unique, same-class +14 pair qualifies.
inline bool pmcAuthoredPairEligible(const std::string& bank,const PmcDirectory& d,
 const PmcMetadataTable& metadata,const PmcProfile& profile,const PmcClip& actor,const PmcClip& victim){
 if(!profile.fromExecutable||!profile.rootPlacementFromExecutable||!profile.mirrorFromExecutable||
    pmcBankAssociation(bank)!="retail wrestler bank"||metadata.size()!=(profile.prototype?564u:570u)||
    !actor.hasId||!victim.hasId||actor.id>=metadata.size()||victim.id>=metadata.size())return false;
 // The stateful root-scale ID 45 path is not a stable-state preview.
 if(actor.id==45||victim.id==45||actor.id==(profile.prototype?118u:124u)||victim.id==(profile.prototype?118u:124u))return false;
 if(metadata[actor.id].actionClass<=0||metadata[actor.id].actionClass!=metadata[victim.id].actionClass)return false;
 auto row=pmcSceneUniqueRow(d,actor.id),response=pmcSceneUniqueRow(d,victim.id);
 return row&&response&&pmcPairedRow(d,*row,metadata)==response;
}
inline PoseVec pmcAuthoredPairRoot(const PmcClip& actor,const PmcClip& track,unsigned tick,bool mirror){
 auto root=samplePmcRootAbsolute(track,pmcHoldTick(tick,track.duration),mirror);
 auto common=samplePmcRootAbsolute(actor,0,mirror);
 for(unsigned a=0;a<3;++a)root[a]-=common[a];
 return root;
}
// One integer 30 Hz clock, no time stretching. Inspection-only phase offset:
// hold the first response pose before its start and its final pose afterward.
inline constexpr unsigned pmcMaxResponseDelay=255;
inline unsigned pmcSceneSpan(unsigned duration,bool response,unsigned delay=0){
 pmc_require(duration>0,"PMC scene: zero duration");
 pmc_require(delay<=pmcMaxResponseDelay,"PMC scene: response delay out of range");
 pmc_require(!response||duration<=UINT32_MAX-delay,"PMC scene: span overflow");
 return duration+(response?delay:0);
}
inline unsigned pmcSceneTick(unsigned tick,unsigned duration,bool response,unsigned delay=0){
 (void)pmcSceneSpan(duration,response,delay);
 return response?pmcHoldTick(tick>delay?tick-delay:0,duration):tick%duration;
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
