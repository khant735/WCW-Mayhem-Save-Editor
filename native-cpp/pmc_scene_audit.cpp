#include "pmc_scene.hpp"
#include "caw_composition.hpp"
#include "big_core.hpp"
#include "p3o_gpu_scene.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iomanip>
using namespace mayhem;
using namespace wcw;
using Clock=std::chrono::steady_clock;
static Bytes file(const char* p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("missing input");return Bytes(std::istreambuf_iterator<char>(f),{});}
struct Asset{std::string name;std::span<const uint8_t> bytes;ObjModel bind,raw;size_t joints{};PmcSceneMaterialRange materials;};
int main(int argc,char** argv){try{
 if(argc!=5&&argc!=6){std::cerr<<"Usage: MayhemPmcSceneAudit retail|prototype DATA.BIG MOTEX.BIG executable [CAW_PSX.BIG]\n";return 2;}
 auto d=file(argv[2]),m=file(argv[3]),exe=file(argv[4]);auto profile=std::string_view(argv[1])=="retail"?pmcProfileFromExe(exe):pmcProfileFromPrototypeExe(exe);
 auto index=[](const Bytes& b){std::map<std::string,BigEntry> r;for(auto e:big_entries(b,true))r.emplace(obj_lower(e.name),e);return r;};
 auto di=index(d),mi=index(m);
 auto get=[](const Bytes& b,const auto& idx,std::string name){auto e=idx.at(name);return std::span<const uint8_t>(b).subspan(e.offset,e.size);};
 auto bank=get(d,di,"wpn_pw.pmc");auto dir=inspectPmcBank(bank,"wpn_pw.pmc",profile);
 auto meta=inspectPmcMetadata(get(d,di,"wrestler.pch"));auto pmoraw=get(d,di,"wpn1_pw.pmo");auto pmo=inspectPmo(pmoraw);
 auto weapon=std::find_if(dir.entries.begin(),dir.entries.end(),[](const auto& e){return e.label=="BATSWNG"&&e.valid;});if(weapon==dir.entries.end())throw std::runtime_error("no BATSWNG");
 auto responseId=pmcSceneResponse(meta,weapon->id,0);if(!responseId)throw std::runtime_error("no default weapon response");
 auto responseRow=pmcSceneUniqueRow(dir,*responseId);if(!responseRow)throw std::runtime_error("ambiguous or missing response");
 auto actorClip=decodePmcClip(bank,*weapon,profile),reaction=decodePmcClip(bank,dir.entries[*responseRow],profile);
 auto propClip=decodePmo(pmoraw,*matchingPmo(pmo,"wpn_pw.pmc",*weapon),actorClip);
 std::cout<<"BATSWNG "<<weapon->id<<" ("<<actorClip.duration<<" ticks) -> "<<dir.entries[*responseRow].label<<" "<<*responseId<<" ("<<reaction.duration<<" ticks)\n";
 std::vector<Image> textures;std::vector<Asset> assets;
 auto add=[&](std::string name){
  Asset a;a.name=name;a.bytes=get(m,mi,name);a.bind=decodeObjP3O(a.bytes);
  if(a.bind.skeletalPose){a.raw=decodeObjP3O(a.bytes,false);a.joints=decodeP3OLayout(a.bytes).sections[4];}
  a.materials.first=unsigned(textures.size());auto pt=name.substr(0,name.size()-4)+".ptl";
  if(mi.contains(pt)){TraversalBudget budget;auto node=resource_tree(pt,get(m,mi,pt),budget);
   if(node.error.empty())for(auto& t:objTextures(node))textures.push_back(std::move(t.image));}
  a.materials.count=unsigned(textures.size())-a.materials.first;assets.push_back(std::move(a));
 };
 add("go_psx.p3o");
 size_t staticCount=0,failed=0;
 for(auto& [name,e]:mi)if(name!="go_psx.p3o"&&name.ends_with("_psx.p3o")){
  try{add(name);if(!assets.back().bind.skeletalPose)++staticCount;}catch(const std::exception& ex){++failed;std::cout<<"Unavailable "<<name<<": "<<ex.what()<<"\n";}
 }
 std::optional<size_t> referee;
 std::vector<size_t> cawVariants,reconstructedVariants;
 if(argc==6){
  auto caw=file(argv[5]);TraversalBudget cb,tb;
  auto archive=resource_tree("CAW_PSX.BIG",caw,cb);
  auto ptl=resource_tree("at_psx.ptl",get(m,mi,"at_psx.ptl"),tb);
  for(const auto* rp:caw_all_recipes())for(unsigned body=0;body<3;++body)for(unsigned hair:{0u,2u})for(unsigned palette=1;palette<=(caw_reconstructed_index(rp->key)?6u:1u);++palette){
   const auto& recipe=*rp;
   Asset a;a.name=caw_variant_key("caw:"+std::string(recipe.key),body,hair,palette);a.bytes=get(m,mi,caw_model_name(body,hair));
   a.bind=decodeObjP3O(a.bytes);a.raw=decodeObjP3O(a.bytes,false);a.joints=decodeP3OLayout(a.bytes).sections[4];
   auto images=caw_bind_composition(a.bind,ptl,caw_compose_preset(archive,recipe,hair,palette));
   a.materials={unsigned(textures.size()),unsigned(images.size())};
   textures.insert(textures.end(),images.begin(),images.end());
   if(a.name==pmcRefereeTemplate)referee=assets.size();
   if(caw_is_reconstructed(a.name))reconstructedVariants.push_back(assets.size());else cawVariants.push_back(assets.size());
   assets.push_back(std::move(a));
  }
  if(!referee)throw std::runtime_error("Composed REF unavailable");
  std::cout<<cawVariants.size()<<" native-template and "<<reconstructedVariants.size()<<" reconstructed CAW variants added\n";
 }
 // Keep every compatible model selectable. For performance audit use 59 distinct skeletal
 // models where possible; also audit duplicates sharing the exact texture ranges.
 std::vector<size_t> skeletal;for(size_t i=1;i<assets.size();++i)if(assets[i].bind.skeletalPose)skeletal.push_back(i);
 std::cout<<"Roster assets: "<<assets.size()<<", animated="<<skeletal.size()+1<<", static="<<staticCount<<", rejected="<<failed<<"\n";
 if(skeletal.empty())throw std::runtime_error("no opponents");
 std::vector<PmcSceneRosterEntry> roster;
 std::array<size_t,pmcCommentatorSlots> commentators{};
 for(size_t i=0;i<assets.size();++i){
  const auto& name=assets[i].name;if(caw_composition_recipe(name)&&name!=caw_preset_id(name))continue;roster.push_back({name,name,pmcWrestlerIdentity(name),(name=="wf_psx.p3o"||caw_composition_recipe(name))&&assets[i].bind.skeletalPose,true,assets[i].bind.skeletalPose});
  for(size_t j=0;j<commentators.size();++j)if(name==pmcCommentatorModels[j])commentators[j]=i;
 }
 auto slots=pmcSceneDefaults();
 auto uniqueCount=pmcFillRoster(slots,roster,"go_psx.p3o");
 auto jobberCount=pmcFillRoster(slots,roster,"go_psx.p3o",{false,false,true,false});
 auto developerCount=pmcFillRoster(slots,roster,"go_psx.p3o",{false,false,false,true});
 auto cawCount=pmcFillRoster(slots,roster,"go_psx.p3o",{true});
 if(pmcFillRoster(slots,roster,"go_psx.p3o",{false,true})!=pmcOpponentSlots)throw std::runtime_error("fill with duplicates");
 std::cout<<"Unique wrestler fill (excluding primary): "<<uniqueCount<<"; including available CAW: "<<cawCount<<"; jobbers "<<jobberCount<<"; developers "<<developerCount<<"\n";
 for(auto i:commentators){if(!i||!assets[i].bind.skeletalPose)throw std::runtime_error("commentator missing or not skeletal");std::cout<<"Commentator "<<assets[i].name<<": "<<assets[i].bind.vertices.size()<<" vertices, "<<assets[i].bind.faces.size()<<" faces, "<<assets[i].materials.count<<" texture slots\n";}
 add("bat.p3o");auto& prop=assets.back();slots=pmcSceneDefaults();
 auto fluff=get(d,di,"fluff.pmc");auto idleDir=inspectPmcBank(fluff,"fluff.pmc",profile);auto idleRow=pmcRosterIdleRow(idleDir,profile.prototype);
 if(!idleRow)throw std::runtime_error("missing revision idle");
 auto idle=decodePmcClip(fluff,idleDir.entries[*idleRow],profile);
 for(const auto* variants:{&cawVariants,&reconstructedVariants})if(!variants->empty()){
  ObjModel scene;std::vector<Image> active;
  std::set<std::string> keys;
  for(size_t i=0;i<pmcSceneCapacity;++i){
   auto& a=assets[variants->at(i)];if(!keys.insert(a.name).second)throw std::runtime_error("CAW variant collision");
   auto pose=posePmcModel(a.raw,a.bytes,a.joints,samplePmc(idle,0));pose.previewReference=a.bind.vertices;
   PmcSceneMaterialRange range{unsigned(active.size()),a.materials.count};
   active.insert(active.end(),textures.begin()+a.materials.first,textures.begin()+a.materials.first+a.materials.count);
   appendPmcSceneInstance(scene,pose,i?pmcSceneGrid(i-1):PoseVec{},0,range);
  }
  auto gpu=makeGpuP3OScene(scene,{},ObjView::Textured,active,TextureFilter::Bilinear,false,0,{},nullptr);
  if(gpu.vertices.empty()||keys.size()!=pmcSceneCapacity)throw std::runtime_error("67 CAW variant scene failed");
  for(auto& f:scene.faces)if(f.textured&&f.material>=active.size())throw std::runtime_error("CAW variant material overflow");
  std::cout<<"67 separate "<<(variants==&reconstructedVariants?"reconstructed":"native-template")<<" CAW variant keys animated and assembled across all roles\n";
 }
 for(unsigned count:{2,4,8,16,32,60,67}){
  // Build material table only for the actual distinct active models (not the entire archive).
  for(bool duplicate:{false,true}){
   std::vector<Image> activeTextures;std::map<size_t,PmcSceneMaterialRange> ranges;
   auto range=[&](size_t i){auto found=ranges.find(i);if(found!=ranges.end())return found->second;
    auto old=assets[i].materials;PmcSceneMaterialRange result{unsigned(activeTextures.size()),old.count};
    activeTextures.insert(activeTextures.end(),textures.begin()+old.first,textures.begin()+old.first+old.count);ranges.emplace(i,result);return result;};
   unsigned checks=0;size_t vertices=0,faces=0,drawVertices=0;
   double totalMs=0,coldMs=0;unsigned repeats=4;GpuP3OMaterialCache cache;
   for(unsigned frame=0;frame<repeats;++frame){
    unsigned tick=frame+1==repeats?std::max(actorClip.duration,reaction.duration)-1:(frame*11)%actorClip.duration,rt=pmcSceneTick(tick,reaction.duration,true);auto start=Clock::now();
    std::array<PoseVec,20> joints{};auto actor=posePmcModel(assets[0].raw,assets[0].bytes,assets[0].joints,samplePmc(actorClip,tick),{},&joints);actor.previewReference=assets[0].bind.vertices;
    ObjModel scene;appendPmcSceneInstance(scene,actor,{},0,range(0));
    auto weaponModel=posePmoModel(prop.bind,propClip,tick,pmoAttachment(joints,false));appendPmcSceneInstance(scene,weaponModel,{},0,range(assets.size()-1),false);
    std::map<std::pair<size_t,bool>,ObjModel> poses;
    for(unsigned i=0;i<count-1;++i){
     bool support=i>=pmcOpponentSlots;
     // Commentators and, when the original CAW archive is provided, composed REF defaults.
     size_t index=duplicate?skeletal[0]:skeletal[i%skeletal.size()];
     if(pmcSlotRole(i)==PmcSceneRole::Commentator)index=commentators[i-pmcOpponentSlots];
     if(pmcSlotRole(i)==PmcSceneRole::Referee&&referee)index=*referee;
     auto& a=assets[index];auto [p,inserted]=poses.try_emplace(std::make_pair(index,support));
     if(inserted){p->second=posePmcModel(a.raw,a.bytes,a.joints,support?samplePmc(idle,tick%idle.duration):samplePmc(reaction,rt));p->second.previewReference=a.bind.vertices;}
     appendPmcSceneInstance(scene,p->second,slots[i].position,slots[i].yawDegrees,range(index));
    }
    auto gpu=makeGpuP3OScene(scene,{},ObjView::Textured,activeTextures,TextureFilter::Bilinear,false,0,{},nullptr,&cache);
    if(gpu.vertices.empty()||scene.vertices.empty()||poses.empty())throw std::runtime_error("empty scene");
    for(auto& f:scene.faces)for(unsigned j=0;j<f.count;++j)if(f.index[j]>=scene.vertices.size())throw std::runtime_error("index overflow");
    if(frame==0&&count==2){auto cpu=renderObjP3O(scene,{},ObjView::Textured,activeTextures,TextureFilter::Nearest,false,0,{},nullptr,256,256);if(cpu.pixels.size()!=256*256)throw std::runtime_error("software preview failed");}
    auto elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();if(frame==0)coldMs=elapsed;else totalMs+=elapsed;vertices=scene.vertices.size();faces=scene.faces.size();drawVertices=gpu.vertices.size();++checks;
   }
   std::cout<<count<<" actors "<<(duplicate?"duplicate":"distinct")<<" checks="<<checks<<" meshes="<<ranges.size()<<" texture slots="<<activeTextures.size()<<" verts="<<vertices<<" faces="<<faces<<" drawVerts="<<drawVertices<<" cold CPU ms="<<std::fixed<<std::setprecision(2)<<coldMs<<" warm CPU ms="<<totalMs/(repeats-1)<<"\n";
  }
 }
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
