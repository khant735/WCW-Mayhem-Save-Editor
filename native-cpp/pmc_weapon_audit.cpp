#include "pmc_weapon.hpp"
#include "big_core.hpp"
#include "p3o_gpu_scene.hpp"
#include <fstream>
#include <iostream>
using namespace mayhem;
using namespace wcw;
static Bytes file(const char* p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("missing input");return Bytes(std::istreambuf_iterator<char>(f),{});}
int main(int argc,char** argv){try{
 if(argc!=5){std::cerr<<"Usage: MayhemPmcWeaponAudit retail|prototype DATA.BIG MOTEX.BIG executable\n";return 2;}
 auto d=file(argv[2]),m=file(argv[3]),exe=file(argv[4]);
 auto profile=std::string_view(argv[1])=="retail"?pmcProfileFromExe(exe):pmcProfileFromPrototypeExe(exe);
 auto get=[](const Bytes& bytes,std::string_view name){for(auto e:big_entries(bytes,true))if(obj_lower(e.name)==name)return std::span<const uint8_t>(bytes).subspan(e.offset,e.size);throw std::runtime_error("missing "+std::string(name));};
 auto pmo=get(d,"wpn1_pw.pmo");auto rows=inspectPmo(pmo);
 auto actorBytes=get(m,"go_psx.p3o");auto actor=decodeObjP3O(actorBytes,false);auto layout=decodeP3OLayout(actorBytes);
 auto images=[&](std::string name){
  auto key=name.substr(0,name.size()-4)+".ptl";TraversalBudget budget;
  auto node=resource_tree(key,get(m,key),budget);if(!node.error.empty())throw std::runtime_error(node.error);
  std::vector<Image> out;for(auto& t:objTextures(node))out.push_back(std::move(t.image));return out;
 };
 auto actorTextures=images("go_psx.p3o");
 for(auto name:{"bat","bat2","cane","chair","cookie","crutch","fry_pan","guitar","ladder","mailbox","sink","stopsign","trashcan","grate","pipe","table","tazer","tt_belt"}){
  auto key=std::string(name)+".p3o";auto model=decodeObjP3O(get(m,key));auto tex=images(key);
  std::cout<<"asset "<<name<<" "<<model.vertices.size()<<" vertices "<<model.faces.size()<<" faces "<<tex.size()<<" TIMs\n";
 }
 unsigned found=0,frames=0,unmatched=0;
 for(auto name:{"wpn_pw.pmc","base_pw.pmc"}){
  auto b=get(d,name);auto directory=inspectPmcBank(b,name,profile);
  for(auto& e:directory.entries){
   auto row=matchingPmo(rows,name,e);
   if(!row){if(std::string_view(name)=="wpn_pw.pmc"){std::cout<<"response "<<e.label<<" "<<e.id<<"\n";++unmatched;}continue;}
   auto clip=decodePmcClip(b,e,profile);auto propClip=decodePmo(pmo,*row,clip);
   auto prop=decodeObjP3O(get(m,pmoPreviewModel(row->family())));
   auto textures=actorTextures,propTextures=images(std::string(pmoPreviewModel(row->family())));
   textures.insert(textures.end(),propTextures.begin(),propTextures.end());
   for(unsigned tick=0;tick<clip.duration;++tick)for(double frac:{0.,.5}){
    std::array<PoseVec,20> joints{};
    auto pose=posePmcModel(actor,actorBytes,layout.sections[4],samplePmc(clip,tick+frac),{},&joints);
    auto standalone=posePmoModel(prop,propClip,tick+frac);
    auto attached=posePmoModel(prop,propClip,tick+frac,pmoAttachment(joints,row->family()=='T'));
    auto combined=appendPmoModel(std::move(pose),attached,unsigned(actorTextures.size()),unsigned(propTextures.size()));
    if(standalone.faces.size()!=prop.faces.size()||combined.faces.size()!=actor.faces.size()+prop.faces.size()||combined.vertices.size()!=actor.vertices.size()+prop.vertices.size())throw std::runtime_error("topology changed");
    for(auto& f:combined.faces)for(unsigned i=0;i<f.count;++i)if(f.index[i]>=combined.vertices.size())throw std::runtime_error("bad merged index");
    if(!frac&&(tick==0||tick+1==clip.duration)){
     auto scene=makeGpuP3OScene(combined,{},ObjView::Textured,textures,TextureFilter::Bilinear,true);
     if(scene.vertices.empty()||scene.materials.empty())throw std::runtime_error("empty rendered scene");
    }
    ++frames;
   }
   ++found;std::cout<<row->label<<" "<<row->id<<" "<<clip.duration<<" ticks "<<clip.keys.size()<<" keys spill="<<propClip.spillKeys<<" unused="<<propClip.unusedKeys<<"\n";
  }
 }
 if(found!=rows.size()||unmatched!=7)throw std::runtime_error("incomplete PMO coverage");
 std::cout<<found<<" tracks, "<<unmatched<<" response records, "<<frames<<" synchronized pose checks\n";
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
