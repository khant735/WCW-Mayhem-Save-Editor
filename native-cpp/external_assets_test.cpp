#include "external_assets.hpp"
#include "big_core.hpp"
#include "pmc_scene.hpp"
#include <iostream>
#include <chrono>
using namespace wcw;
static void require(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
struct Temp {std::filesystem::path p=std::filesystem::temp_directory_path()/("mayhem-external-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Temp(){std::filesystem::create_directory(p);}~Temp(){std::error_code e;std::filesystem::remove_all(p,e);}};
static void write(const std::filesystem::path& p,const Bytes& b){std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());}
static Bytes tim(){return {16,0,0,0,2,0,0,0,14,0,0,0,0,0,0,0,1,0,1,0,31,0};}
static Bytes get(const Bytes& b,std::string key){for(auto& e:big_entries(b,true))if(external_lower(e.name)==key)return Bytes(b.begin()+e.offset,b.begin()+e.offset+e.size);throw std::runtime_error("Missing "+key);}
int main(int argc,char** argv)try{
 Temp temp;ExternalWorkspace ws;
 require(external_supported("sample.P3O")&&!external_supported("sample.p30"),"case or wrong extension");
 auto path=temp.p/"Sample.TIM";auto b=tim();write(path,b);auto k=ws.add(path,1);
 require(k=="sample.tim"&&ws.get(k).name=="Sample.TIM","case preservation");
 require(external_texture(ws.get(k)).pixels[0][0]==255,"initial TIM");
 auto changed=b;changed.back()=124;changed[20]=0;write(path,changed);ws.reload();
 require(external_texture(ws.get(k)).pixels[0][2]==255,"reload");
 ws.baseline=true;require(ws.get(k).original==b,"baseline");ws.baseline=false;require(ws.protects(path),"source protection");
 write(path,Bytes{1});try{ws.reload();throw 0;}catch(const std::runtime_error&){}require(ws.get(k).original==changed,"atomic malformed reload");
 write(path,changed);
 Bytes pal(512);pal[0]=31;auto pp=temp.p/"TEST.PAL";write(pp,pal);ws.add(pp,1);require(external_texture(ws.get("test.pal")).width==16,"palette");
 ws.models["example.p3o"].ptl=k;ws.models["example.p3o"].overrides[0]={k,0,0,"test.pal",0,false};
 require(ws.remove(k)&&std::filesystem::exists(path)&&ws.models["example.p3o"].ptl.empty()&&ws.models["example.p3o"].overrides.empty(),"remove reference / source protection");
 require(!ws.remove(k)&&ws.remove("test.pal")&&std::filesystem::exists(pp)&&ws.files.empty(),"clear remaining imported palette");
 auto bad=temp.p/"bad.p3o";write(bad,Bytes{1});try{ws.add(bad,0);throw 0;}catch(const std::runtime_error&){}
 // Optional real-disc archive checks, with extracted copies only in private temp.
 for(int a=1;a+2<argc;a+=3){
  auto motex=external_read(argv[a]),caw=external_read(argv[a+1]),data=external_read(argv[a+2]);
  auto revision=std::string(argv[a]);auto folder=temp.p/("revision"+std::to_string(a));std::filesystem::create_directory(folder);
  ExternalWorkspace assets;auto put=[&](const std::string& name,const Bytes& bytes,unsigned category){auto p=folder/name;write(p,bytes);return assets.add(p,category);};
  for(auto name:{"go_psx.p3o","at_psx.p3o","ringhigh.p3o","bat.p3o"}){
   auto key=put(name,get(motex,name),0);auto m=mayhem::decodeObjP3O(assets.get(key).original);
   require(!m.vertices.empty(),"empty model");auto ptl=std::filesystem::path(name).stem().string()+".ptl";
   try{put(ptl,get(motex,ptl),0);}catch(const std::exception&){continue;}
   auto textures=external_model_textures(assets,key,m);require(!textures.empty(),"no PTL textures");
   auto bundle=mayhem::makeObjBundle(m,"external-test",textures);require(bundle.mapped>0&&!bundle.pngs.empty(),"OBJ mapping");
  }
  TraversalBudget budget;auto archive=resource_tree("CAW_PSX.BIG",caw,budget);
  require(caw_unique_member(archive,"heads.psh")!=nullptr,"heads package absent");
  auto sh=put("heads.PSH",caw_unique_member(archive,"heads.psh")->original,1);
  Bytes bank;for(unsigned p=0;p<7;++p){auto row=caw_external_palette(archive,p);require(row.size()==512,"palette source missing");bank.insert(bank.end(),row.begin(),row.end());}
  auto palKey=put("all.pal",bank,1);
  const auto& part=assets.get(sh).children.front();auto t=shpp_texture(part.original);
  auto standalone=put("record.SHPP",part.original,1);
  require(external_texture(assets.get(sh)).pixels==external_texture(assets.get(standalone)).pixels,"SHPP directory / record");
  if(t.colors==256)require(external_texture(assets.get(standalone),0,0,&assets.get(palKey),1).width==t.width,"external CLUT");
  auto model=mayhem::decodeObjP3O(assets.get("at_psx.p3o").original);
  auto& settings=assets.models["at_psx.p3o"];settings.cawPreset="caw:damian";
  auto textures=external_model_textures(assets,"at_psx.p3o",model,&archive);
  require(textures.size()>=10,"native external CAW composition");
  settings.cawPreset.clear();settings.overrides[0]={standalone,0,0,palKey,0,false};
  auto replaced=external_model_textures(assets,"at_psx.p3o",model);
  require(replaced[0].image.pixels!=textures[0].image.pixels,"override did not change material");
  assets.baseline=true;auto base=external_model_textures(assets,"at_psx.p3o",model);assets.baseline=false;
  require(base[0].image.pixels!=replaced[0].image.pixels,"baseline override toggle");
  auto pmc=put("fluff.PMC",get(data,"fluff.pmc"),0);auto dir=mayhem::inspectPmcBank(assets.get(pmc).original,"fluff.pmc",{});require(!dir.entries.empty(),"PMC directory");
  auto actor=mayhem::decodeObjP3O(assets.get("go_psx.p3o").original);
  auto raw=mayhem::decodeObjP3O(assets.get("go_psx.p3o").original,false);
  auto joint=mayhem::decodeP3OLayout(assets.get("go_psx.p3o").original).sections[4];
  auto prototype=caw_revision_crc(archive.original)==0x4f4d5f28u;
  auto profile=prototype?mayhem::pmcPrototypePreviewProfile():mayhem::PmcProfile{};
  auto row=mayhem::pmcRosterIdleRow(dir,prototype);require(row.has_value(),"idle row");
  auto clip=mayhem::decodePmcClip(assets.get(pmc).original,dir.entries[*row],profile);
  auto posed=mayhem::posePmcModel(raw,assets.get("go_psx.p3o").original,joint,mayhem::samplePmc(clip,0),mayhem::PoseVec{});
  auto scene=posed;for(size_t slot=0;slot<mayhem::pmcAdditionalSlots;++slot)mayhem::appendPmcSceneInstance(scene,posed,mayhem::pmcSceneGrid(slot),0,{0,0});
  require(scene.vertices.size()==posed.vertices.size()*67,"67-slot external scene");
  unsigned pmoMatches=0;try{
   auto pmo=put("wpn1_pw.PMO",get(data,"wpn1_pw.pmo"),4);auto wpn=put("wpn_pw.PMC",get(data,"wpn_pw.pmc"),4);
   auto rows=mayhem::inspectPmo(assets.get(pmo).original);auto d=mayhem::inspectPmcBank(assets.get(wpn).original,"wpn_pw.pmc",profile);
   for(auto& e:d.entries)if(auto r=mayhem::matchingPmo(rows,"wpn_pw.pmc",e)){
    auto motion=mayhem::decodePmcClip(assets.get(wpn).original,e,profile);auto p=mayhem::decodePmo(assets.get(pmo).original,*r,motion);require(!p.keys.empty(),"PMO key");++pmoMatches;
   }
  }catch(const std::exception& e){std::cout<<"PMO diagnostic: "<<e.what()<<"\n";}
  std::cout<<(prototype?"Prototype":"Retail")<<": real P3O/PTL, SHPP/PSH, CLUT, PMC, CAW, OBJ, 67 slots; "<<pmoMatches<<" matching PMC/PMO records"<<std::endl;
 }
 std::cout<<"External asset tests passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
