#include "pmc_scene.hpp"
#include "p3o_gpu_scene.hpp"
#include <iostream>
using namespace mayhem;
static void check(bool b,const char* message){if(!b)throw std::runtime_error(message);}
int main(){try{
 PmcSceneSlot implicit;
 implicit.responseVariant=3;implicit.responseDelay=17;implicit.position={10,20,30};implicit.yawDegrees=90;
 check(pmcImplicitResponse(implicit,true)&&!pmcImplicitResponse(implicit,false),"implicit auto toggle");
 auto resolved=pmcResolveImplicitResponse(implicit,"go_psx.p3o",true);
 check(resolved.model=="go_psx.p3o"&&resolved.rootTravel&&resolved.responseVariant==3&&resolved.responseDelay==17&&resolved.position==implicit.position&&resolved.yawDegrees==90,"implicit preserves controls and inherits root");
 check(!pmcResolveImplicitResponse(implicit,"go_psx.p3o",false).rootTravel,"implicit root disabled");
 implicit.mirrorPose=true;check(pmcResolveImplicitResponse(implicit,"go_psx.p3o",false).mirrorPose,"implicit preserves independent mirror");
 implicit.rootTravel=true;
 check(pmcResolveImplicitResponse(implicit,"go_psx.p3o",false).rootTravel,"implicit explicit root opt-in");
 implicit.visible=false;check(!pmcImplicitResponse(implicit,true),"hidden slot never implicit");
 implicit.visible=true;implicit.mode=PmcSceneMode::Manual;check(!pmcImplicitResponse(implicit,true),"manual blank slot never implicit");
 implicit.mode=PmcSceneMode::AutoResponse;implicit.model="hh_psx.p3o";check(!pmcImplicitResponse(implicit,true),"explicit model not implicit");
 auto slots=pmcSceneDefaults();check(slots.size()==66&&pmcSceneCapacity==67,"slot count");
 check(pmcSlotRole(58)==PmcSceneRole::Opponent&&pmcSlotRole(59)==PmcSceneRole::Commentator&&pmcSlotRole(63)==PmcSceneRole::Referee,"role boundaries");
 for(size_t i=59;i<63;++i)check(slots[i].model==pmcCommentatorModels[i-59]&&!slots[i].visible&&!slots[i].weapon&&slots[i].mode==PmcSceneMode::Idle,"commentator defaults");
 for(size_t i=63;i<66;++i)check(slots[i].model==pmcRefereeTemplate&&!slots[i].visible&&pmcUnresolvedTemplate(slots[i].model),"unverified REF defaults");
 std::vector<PmcSceneRosterEntry> roster{
  {"bg_psx.p3o","Goldberg alias","go",false,true,false},{"go_psx.p3o","Goldberg","go"},{"ws_psx.p3o","Sting","ws"},{"st_psx.p3o","Sting costume","ws"},
  {"rm_psx.p3o","Rey","rm"},{"mr_psx.p3o","Rey costume","rm"},{"rf_psx.p3o","Ric Flair","rf"},
  {"mg_psx.p3o","Gene",""},{"wf_psx.p3o","Wireframe","",true,true},{"caw:ref","REF","caw:ref",true,false},
  {"at1_psx.p3o","Component",""},{"me_psx.p3o","Meng","me"},{"tm_psx.p3o","Tokyo Magnum","tm"},
  {"ta_psx.p3o","Tom Angus",""},{"nn_psx.p3o","Nolan Nelson",""},{"sj_psx.p3o","Jobber candidate",""},{"tf_psx.p3o","Jobber candidate",""}};
 check(pmcWrestlerIdentity("MR_psx.p3o")=="rm"&&pmcWrestlerIdentity("GO_psx.p3o")=="go"&&pmcWrestlerIdentity("st_psx.p3o")=="ws"&&pmcWrestlerIdentity("dd_psx.p3o").empty(),"identity aliases");
 check(pmcFillRoster(slots,roster,"bg_psx.p3o")==7&&slots[0].model=="ws_psx.p3o"&&slots[1].model=="st_psx.p3o"&&slots[2].model=="rm_psx.p3o"&&slots[3].model=="mr_psx.p3o"&&slots[7].model.empty(),"default alternate appearances and hidden wrestlers");
 check(pmcFillRoster(slots,roster,"st_psx.p3o")==7&&slots[0].model=="go_psx.p3o"&&slots[1].model=="ws_psx.p3o","prefer animated alias, exclude only primary costume");
 check(pmcFillRoster(slots,roster,"bg_psx.p3o",{true})==8&&slots[5].model=="wf_psx.p3o","opt-in available CAW only");
 check(pmcFillRoster(slots,roster,"bg_psx.p3o",{false,false,true,false})==9&&slots[7].model=="sj_psx.p3o"&&slots[8].model=="tf_psx.p3o","jobbers independently opt-in");
 check(pmcFillRoster(slots,roster,"bg_psx.p3o",{false,false,false,true})==9&&slots[7].model=="ta_psx.p3o"&&slots[8].model=="nn_psx.p3o","developers independently opt-in");
 check(pmcFillRoster(slots,roster,"bg_psx.p3o",{true,false,true,true})==12,"all optional groups");
 check(pmcFillRoster(slots,roster,"bg_psx.p3o",{false,true})==59&&slots[59].model=="mg_psx.p3o"&&slots[63].model==pmcRefereeTemplate,"duplicates and support slots preserved");
 slots=pmcSceneDefaults();
 std::set<PoseVec> positions;for(size_t i=0;i<slots.size();++i){auto& s=slots[i];if(i<59)check(s.model.empty(),"unused opponent default");positions.insert(s.position);s.model="go_psx.p3o";}
 check(positions.size()==66,"grid overlap");slots[0].model="st_psx.p3o";check(slots[1].model=="go_psx.p3o","independent model assignment");
 PmcMetadataTable metadata(6);metadata[1].responses={2,3,-1,4,5};
 metadata[2].responseRole=true;metadata[3].responseRole=true;
 check(pmcSceneResponse(metadata,1,0)==2&&pmcSceneResponse(metadata,1,1)==3&&!pmcSceneResponse(metadata,1,2),"response IDs");
 check(!pmcSceneResponse(metadata,1,3)&&!pmcSceneResponse(metadata,1,4),"unflagged contextual alternatives are not automatic victims");
 PmcSceneSlot manual;manual.mode=PmcSceneMode::Manual;
 check(!pmcSceneHoldTrack(manual,false),"manual loop default");
 manual.manualOneShot=true;check(pmcSceneHoldTrack(manual,false),"manual one-shot");
 check(pmcSceneTick(99,12,pmcSceneHoldTrack(manual,false),5)==11,"manual one-shot end hold");
 manual.mode=PmcSceneMode::Idle;check(!pmcSceneHoldTrack(manual,false),"idle unaffected");
 check(pmcSceneTick(30,12,true)==11&&pmcSceneTick(30,12,false)==6,"different duration timing");
 check(pmcSceneSpan(83,true,30)==113&&pmcSceneSpan(83,false,30)==83,"delayed span, idle unaffected");
 check(pmcSceneTick(0,83,true,30)==0&&pmcSceneTick(29,83,true,30)==0&&pmcSceneTick(30,83,true,30)==0&&pmcSceneTick(31,83,true,30)==1&&pmcSceneTick(112,83,true,30)==82&&pmcSceneTick(200,83,true,30)==82,"delayed start and end hold");
 check(pmcSceneTick(30,12,false,30)==6&&pmcSceneTick(300,1,true,255)==0,"idle and one tick response");
 bool invalidDelay=false;try{(void)pmcSceneSpan(83,true,256);}catch(const std::exception&){invalidDelay=true;}check(invalidDelay,"delay bounds");
 check(pmcPairDuration(105,83)==105&&pmcPairDuration(61,65)==65,"pair spans both directions");
 check(pmcHoldTick(104,105)==104&&pmcHoldTick(104,83)==82&&pmcHoldTick(64,61)==60,"pair final hold");
 check(pmcHoldTick(0,1)==0&&pmcHoldTick(10,1)==0,"one-tick track");
 bool badDuration=false;try{(void)pmcPairDuration(0,65);}catch(const std::exception&){badDuration=true;}
 check(badDuration,"zero-duration rejection");

 PmcDirectory dir;PmcEntry entry;entry.id=2;entry.valid=entry.hasId=true;dir.entries={entry};check(pmcSceneUniqueRow(dir,2)==0,"native ID lookup");dir.entries.push_back(entry);check(!pmcSceneUniqueRow(dir,2),"ambiguous ID rejection");
 // Same authored frame: subtract ONE common origin, never each track's first key.
 PmcClip attack,victim;attack.hasId=victim.hasId=true;attack.id=335;victim.id=336;
 attack.ticks={0,4};attack.duration=5;attack.rootKeys={{0,343,0},{100,200,200}};
 victim.ticks={0,2};victim.duration=3;victim.rootKeys={{150,75,184},{140,70,200}};
 PmcProfile auth;auth.fromExecutable=auth.mirrorFromExecutable=auth.rootPlacementFromExecutable=true;
 PmcMetadataTable am(570);am[335].actionClass=am[336].actionClass=9;am[335].responses[0]=336;am[336].responseRole=true;
 PmcDirectory ad;PmcEntry ae,ve;ae.valid=ve.valid=ae.hasId=ve.hasId=true;ae.id=335;ve.id=336;ad.entries={ae,ve};
 check(pmcAuthoredPairEligible("st_pw.pmc",ad,am,auth,attack,victim),"verified default pair");
 check(!pmcAuthoredPairEligible("base_pw.pmc",ad,am,auth,attack,victim),"shared bank fallback remains independent");
 auth.rootPlacementFromExecutable=false;check(!pmcAuthoredPairEligible("st_pw.pmc",ad,am,auth,attack,victim),"unverified profile stays independent");auth.rootPlacementFromExecutable=true;
 am[336].actionClass=4;check(!pmcAuthoredPairEligible("st_pw.pmc",ad,am,auth,attack,victim),"different class stays independent");am[336].actionClass=9;
 ad.entries.push_back(ve);check(!pmcAuthoredPairEligible("st_pw.pmc",ad,am,auth,attack,victim),"ambiguous pair rejected");ad.entries.pop_back();
 check(pmcAuthoredPairRoot(attack,attack,0,false)==PoseVec{0,0,0},"common origin primary start");
 check(pmcAuthoredPairRoot(attack,victim,0,false)==PoseVec{134,-249,165},"victim preserves authored relative XYZ");
 check(pmcAuthoredPairRoot(attack,victim,0,true)==PoseVec{-134,-249,165},"shared mirrored X");
 check(pmcAuthoredPairRoot(attack,victim,99,false)==pmcAuthoredPairRoot(attack,victim,2,false),"unequal terminal root holds");
 ObjModel actor;actor.vertices={{0,0,0},{100,0,0},{0,100,0}};actor.groups={{0,3}};actor.skeletalPose=true;ObjFace f;f.count=3;f.index={0,1,2,0};f.material=0;f.alternateMaterial=9;actor.faces={f};
 ObjModel scene=actor;scene.previewReference=actor.vertices;
 for(size_t i=0;i<slots.size();++i)appendPmcSceneInstance(scene,actor,slots[i].position,slots[i].yawDegrees,{unsigned(i%2),1});
 check(scene.vertices.size()==201&&scene.faces.size()==67&&scene.previewReference.size()==201,"67 instances topology");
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
 std::cout<<"67 total slots, role defaults, unique roster fill, optional CAWs and duplicates, native response IDs, timing, geometry and texture rebasing passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
