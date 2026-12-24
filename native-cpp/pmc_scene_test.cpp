#include "pmc_scene.hpp"
#include "p3o_gpu_scene.hpp"
#include <iostream>
using namespace mayhem;
static void check(bool b,const char* message){if(!b)throw std::runtime_error(message);}
int main(){try{
 auto slots=pmcSceneDefaults();check(slots.size()==59,"slot count");
 std::set<PoseVec> positions;for(auto& s:slots){check(s.model.empty(),"unused slot default");positions.insert(s.position);s.model="go_psx.p3o";}
 check(positions.size()==59,"grid overlap");slots[0].model="st_psx.p3o";check(slots[1].model=="go_psx.p3o","independent model assignment");
 PmcMetadataTable metadata(6);metadata[1].responses={2,3,-1,4,5};check(pmcSceneResponse(metadata,1,0)==2&&pmcSceneResponse(metadata,1,1)==3&&!pmcSceneResponse(metadata,1,2),"response IDs");
 check(pmcSceneTick(30,12,true)==11&&pmcSceneTick(30,12,false)==6,"different duration timing");
 PmcDirectory dir;PmcEntry entry;entry.id=2;entry.valid=entry.hasId=true;dir.entries={entry};check(pmcSceneUniqueRow(dir,2)==0,"native ID lookup");dir.entries.push_back(entry);check(!pmcSceneUniqueRow(dir,2),"ambiguous ID rejection");
 ObjModel actor;actor.vertices={{0,0,0},{100,0,0},{0,100,0}};actor.groups={{0,3}};actor.skeletalPose=true;ObjFace f;f.count=3;f.index={0,1,2,0};f.material=0;f.alternateMaterial=9;actor.faces={f};
 ObjModel scene=actor;scene.previewReference=actor.vertices;
 for(size_t i=0;i<slots.size();++i)appendPmcSceneInstance(scene,actor,slots[i].position,slots[i].yawDegrees,{unsigned(i%2),1});
 check(scene.vertices.size()==180&&scene.faces.size()==60&&scene.previewReference.size()==180,"60 instances topology");
 check(scene.faces[59].index[0]==177&&scene.faces[59].material==0&&scene.faces[59].alternateMaterial==65536,"material/index remapping");
 check(scene.vertices[4][0]==-100,"yaw transform");
 size_t before=scene.vertices.size();bool failed=false;try{appendPmcSceneInstance(scene,actor,{30001,0,0},0,{0,1});}catch(...){failed=true;}
 check(failed&&scene.vertices.size()==before,"invalid slot does not mutate scene");
 auto gpu=makeGpuP3OScene(scene,{},ObjView::Textured,{{1,1,{{255,255,255,255}}},{1,1,{{10,20,30,255}}}},TextureFilter::Nearest);
 check(gpu.materials.size()==2&&!gpu.vertices.empty(),"shared material rendering");
 GpuP3OMaterialCache cache;
 std::vector<wcw::Image> tex{{2,2,{{255,0,0,255},{0,255,0,255},{0,0,255,255},{255,255,255,255}}},{1,1,{{10,20,30,255}}}};
 auto first=makeGpuP3OScene(scene,{},ObjView::Textured,tex,TextureFilter::Bilinear,false,0,{},nullptr,&cache);
 check(cache.valid,"material cache populated");scene.vertices[1][0]+=15;
 auto cached=makeGpuP3OScene(scene,{},ObjView::Textured,tex,TextureFilter::Bilinear,false,0,{},nullptr,&cache);
 auto uncached=makeGpuP3OScene(scene,{},ObjView::Textured,tex,TextureFilter::Bilinear);
 check(cached.texels==uncached.texels&&cached.vertices.size()==uncached.vertices.size()&&cached.vertices[1].x==uncached.vertices[1].x,"cached scene uses animated coordinates and identical texture pack");
 scene.faces[0].material=1;
 auto changed=makeGpuP3OScene(scene,{},ObjView::Textured,tex,TextureFilter::Bilinear,false,0,{},nullptr,&cache);
 check(cache.faces[0].material==1,"topology change refreshes cache");
 cache.clear();check(!cache.valid,"texture change invalidation");
 std::cout<<"59 independent slots, duplicate assignments, native response IDs, timing, 60-instance geometry and texture rebasing passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
