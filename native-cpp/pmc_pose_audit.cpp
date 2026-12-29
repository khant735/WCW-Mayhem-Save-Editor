// Optional real-asset probe: requires user-supplied archives.
// Reports counts only; never modifies or exports game data.
#include "pmc_catalog.hpp"
#include "big_core.hpp"
#include <fstream>
#include <iostream>
using namespace mayhem;
using namespace wcw;
static Bytes file(const char* p){
 std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("Cannot open archive");
 return Bytes(std::istreambuf_iterator<char>(f),{});
}
int main(int argc,char** argv){try{
 bool retail=argc>1&&std::string_view(argv[1])=="--retail";
 if(retail){++argv;--argc;}
 if(argc<3||argc>5){std::cerr<<"Usage: MayhemPmcPoseAudit [--retail] <DATA.BIG> <MOTEX.BIG> [executable [FLUFF.OVR]]\n";return 2;}
 auto d=file(argv[1]),m=file(argv[2]);auto p=retail?(argc>=4?pmcProfileFromExe(file(argv[3])):PmcProfile{}):(argc>=4?pmcProfileFromPrototypeExe(file(argv[3])):pmcPrototypePreviewProfile());std::map<std::string,BigEntry> models;
 auto span=[](const Bytes& b,const BigEntry&e){return std::span<const uint8_t>(b).subspan(e.offset,e.size);};
 for(auto e:big_entries(m,true))models.emplace(obj_lower(e.name),e);
 size_t modelCount=0,records=0,poses=0,failed=0,changed=0,mirrored=0;
 // Exercise both local FE IDs, including every integer tick of each
 // Goldberg idle and nonzero Q12 interpolation between keys.
 for(auto e:big_entries(d,true))if(obj_lower(e.name)=="fluff.pmc"){
  auto bank=span(d,e),rawBytes=span(m,models.at("go_psx.p3o"));
  auto raw=decodeObjP3O(rawBytes,false),bind=decodeObjP3O(rawBytes,true);
  auto layout=decodeP3OLayout(rawBytes);auto dir=inspectPmcBank(bank,e.name,p);
  auto selected=pmcRosterIdleRow(dir,p.prototype);if(!selected)throw std::runtime_error("default roster idle missing");
  auto idle=decodePmcClip(bank,dir.entries[*selected],p);
  if(argc==5){
   auto overlay=file(argv[4]);const bool verified=pmcVerifiedPrototypeIdleCycle(overlay);
   if(verified==retail)throw std::runtime_error("FLUFF revision/cycle anchor mismatch");
   if(verified){
    auto other=pmcRosterIdleIdRow(dir,0);if(!other)throw std::runtime_error("Missing FEIDLE1");
    auto alternate=decodePmcClip(bank,dir.entries[*other],p);
    const unsigned cycle=idle.duration+alternate.duration;
    if(idle.id!=1||alternate.id!=0||cycle!=340)throw std::runtime_error("Unexpected FE cycle duration");
    for(unsigned t=0;t<cycle*2;++t){
     auto phase=pmcPrototypeIdleSample(t,idle.duration,alternate.duration);
     const auto& clip=phase.id==1?idle:alternate;
     if(phase.tick>=clip.duration||phase.id!=clip.id)throw std::runtime_error("Invalid FE phase");
     auto posed=posePmcModel(raw,rawBytes,layout.sections[4],samplePmc(clip,phase.tick));
     if(posed.vertices.size()!=bind.vertices.size())throw std::runtime_error("FE cycle topology changed");
    }
    std::cout<<"Prototype FE cycle: "<<idle.duration<<"/"<<alternate.duration<<" ticks, "<<cycle*2<<" poses\n";
   }else std::cout<<"Retail: no prototype cycle anchors; FEIDLE1 default unchanged\n";
  }
  auto first=posePmcModel(raw,rawBytes,layout.sections[4],samplePmc(idle,0));
  bool moving=false;
  for(unsigned tick=1;tick<idle.duration;++tick){
   auto next=posePmcModel(raw,rawBytes,layout.sections[4],samplePmc(idle,tick));
   moving|=next.vertices!=first.vertices;
  }
  if(first.vertices==bind.vertices||!moving)throw std::runtime_error("Goldberg default idle is static/bind");
  std::cout<<"default="<<dir.entries[*selected].label<<" (non-bind, moving)\n";
  for(auto& row:dir.entries){
   auto clip=decodePmcClip(bank,row,p);size_t checks=0;
   for(unsigned tick=0;tick<clip.duration;++tick)for(double frac:{0.,.5}){
    auto a=posePmcModel(raw,rawBytes,layout.sections[4],samplePmc(clip,tick+frac));
    auto b=posePmcModel(raw,rawBytes,layout.sections[4],samplePmc(clip,tick+frac),samplePmcRootDefault(clip,tick+frac));
    if(a.vertices.size()!=bind.vertices.size()||b.vertices.size()!=bind.vertices.size()||a.faces.size()!=bind.faces.size())throw std::runtime_error("FE pose topology changed");
    checks+=2;
   }
   std::cout<<row.label<<" "<<clip.duration<<" ticks, "<<checks<<" poses\n";
  }
 }
 for(auto e:big_entries(d,true)){
  auto name=obj_lower(e.name);if(pmcBankAssociation(name)!="retail wrestler bank")continue;
  // GO is the skeletal prototype Goldberg model; BG is static (one group).
  // Prototype Stevie Ray uses SR geometry, SY gameplay bank.
  auto code=name.substr(0,2);if(code=="sy")code="sr";
  auto mi=models.find(code+"_psx.p3o");
  if(mi==models.end()){std::cout<<name<<" missing model\n";++failed;continue;}
  try{
   auto rawBytes=span(m,mi->second),bank=span(d,e);
   auto raw=decodeObjP3O(rawBytes,false),bind=decodeObjP3O(rawBytes,true);
   auto layout=decodeP3OLayout(rawBytes);if(!bind.skeletalPose)throw std::runtime_error("no skeleton");
   ++modelCount;
   auto dir=inspectPmcBank(bank,name,p);
   for(auto& row:dir.entries)try{
    auto clip=decodePmcClip(bank,row,p);++records;
    auto ticks=std::array<unsigned,3>{0,clip.duration/2,clip.duration-1};
    bool motion=false;
    for(auto tick:ticks){auto a=posePmcModel(raw,rawBytes,layout.sections[4],samplePmc(clip,tick));auto b=posePmcModel(raw,rawBytes,layout.sections[4],samplePmc(clip,tick),samplePmcRootDefault(clip,tick));if(a.vertices.size()!=bind.vertices.size()||b.vertices.size()!=bind.vertices.size()||a.faces.size()!=bind.faces.size())throw std::runtime_error("mesh topology changed");motion|=a.vertices!=bind.vertices;poses+=2;
     if(p.mirrorFromExecutable){auto mirror=posePmcModel(raw,rawBytes,layout.sections[4],samplePmcPose(clip,tick,p,true));if(mirror.vertices.size()!=bind.vertices.size()||mirror.faces.size()!=bind.faces.size())throw std::runtime_error("mirrored mesh topology changed");++mirrored;}
    }
    changed+=motion;
   }catch(std::exception& ex){std::cout<<name<<" "<<row.id<<" "<<ex.what()<<"\n";++failed;}
  }catch(std::exception& ex){std::cout<<name<<" model "<<ex.what()<<"\n";++failed;}
 }
 std::cout<<"models="<<modelCount<<" clips="<<records<<" poses="<<poses<<" nonbind="<<changed<<" mirrored="<<mirrored<<" failures="<<failed<<"\n";return failed||!modelCount||!records?1:0;
}catch(const std::exception& ex){std::cerr<<ex.what()<<"\n";return 2;}}
