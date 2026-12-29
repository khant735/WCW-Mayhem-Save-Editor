// Read-only geometry probe of original mounted-archive pairs. No game data exported.
// Same-model vertex distance is a numerical sanity check, not a collision or gameplay test.
#include "pmc_scene.hpp"
#include "big_core.hpp"
#include <fstream>
#include <iostream>
using namespace mayhem;
using namespace wcw;
static Bytes file(const char* p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("Cannot open archive");return Bytes(std::istreambuf_iterator<char>(f),{});}
static double closest(const ObjModel& a,const ObjModel& b){
 double best=1e30;for(auto x:a.vertices)for(auto y:b.vertices){double d=0;for(unsigned j=0;j<3;++j){double v=double(x[j])-y[j];d+=v*v;}best=std::min(best,d);}return std::sqrt(best);
}
int main(int argc,char** argv){try{
 bool retail=argc>1&&std::string_view(argv[1])=="--retail";if(retail){++argv;--argc;}
 if(argc!=4){std::cerr<<"Usage: MayhemPmcPairAudit [--retail] DATA.BIG MOTEX.BIG executable\n";return 2;}
 auto d=file(argv[1]),m=file(argv[2]),e=file(argv[3]);auto p=retail?pmcProfileFromExe(e):pmcProfileFromPrototypeExe(e);
 pmc_require(p.rootPlacementFromExecutable&&p.mirrorFromExecutable,"Native root and mirror anchors not matched");
 std::map<std::string,BigEntry> models,banks;for(auto x:big_entries(m,true))models.emplace(obj_lower(x.name),x);for(auto x:big_entries(d,true))banks.emplace(obj_lower(x.name),x);
 auto span=[](const Bytes& b,const BigEntry& x){return std::span<const uint8_t>(b).subspan(x.offset,x.size);};
 auto metadata=inspectPmcMetadata(span(d,banks.at("wrestler.pch")));
 size_t pairs=0,poses=0,sting=0,examples=0;
 for(auto& [name,entry]:banks){
  if(pmcBankAssociation(name)!="retail wrestler bank")continue;
  auto model=name.substr(0,2);if(model=="sy")model="sr";auto mb=span(m,models.at(model+"_psx.p3o"));
  auto raw=decodeObjP3O(mb,false);auto layout=decodeP3OLayout(mb);
  auto b=span(d,entry);auto dir=inspectPmcBank(b,name,p);
  for(size_t i=0;i<dir.entries.size();++i){
   auto response=pmcPairedRow(dir,i,metadata);if(!response)continue;
   auto a=decodePmcClip(b,dir.entries[i],p),v=decodePmcClip(b,dir.entries[*response],p);
   if(!pmcAuthoredPairEligible(name,dir,metadata,p,a,v))continue;
   ++pairs;
   auto sample=[&](const PmcClip& c,unsigned t,bool mirror){
    t=pmcHoldTick(t,c.duration);
    return posePmcModel(raw,mb,layout.sections[4],samplePmcPose(c,t,p,mirror),pmcAuthoredPairRoot(a,c,t,mirror));
   };
   unsigned duration=pmcPairDuration(a.duration,v.duration);
   for(unsigned tick:{0u,duration/2,duration-1})for(bool mirror:{false,true}){
    auto A=sample(a,tick,mirror),V=sample(v,tick,mirror);
    auto combined=A;appendPmcSceneInstance(combined,V,{},0,{0,0});
    pmc_require(combined.vertices.size()==A.vertices.size()+V.vertices.size()&&combined.faces.size()==A.faces.size()+V.faces.size(),"pair topology");
    auto x=pmcAuthoredPairRoot(a,a,tick,false),y=pmcAuthoredPairRoot(a,v,tick,false);
    auto ax=samplePmcRootAbsolute(a,pmcHoldTick(tick,a.duration)),vx=samplePmcRootAbsolute(v,pmcHoldTick(tick,v.duration));
    for(unsigned c=0;c<3;++c)pmc_require(y[c]-x[c]==vx[c]-ax[c],"shared origin lost relative coordinates");
    poses+=2;
   }
   auto label=dir.entries[i].label;
   bool example=(name=="st_pw.pmc"&&(label=="LEGLOKI"||label=="LEGLOKS"||label=="MLTDWN"))||
     ((name=="hh_pw.pmc"||name=="go_pw.pmc")&&label=="PWRSLAM"&&(a.id==(name=="hh_pw.pmc"?(retail?237u:231u):(retail?222u:216u))))||
     (name=="dp_pw.pmc"&&label=="DIAMCUT"&&a.id==(retail?202u:196u))||
     (name=="sh_pw.pmc"&&a.id==(retail?225u:219u))||(name=="kn_pw.pmc"&&a.id==(retail?232u:226u))||
     (name=="rm_pw.pmc"&&a.id==(retail?220u:214u));
   if(example){
    ++examples;
    std::cout<<name<<" "<<label<<" "<<a.id<<"/"<<v.id<<" "<<a.duration<<"/"<<v.duration<<" ticks";
    for(unsigned tick:{0u,25u,50u,100u}){
     if(tick>=std::min(a.duration,v.duration))continue;
     auto A=sample(a,tick,false),V=sample(v,tick,false);
     auto olda=posePmcModel(raw,mb,layout.sections[4],samplePmc(a,tick));
     auto oldv=posePmcModel(raw,mb,layout.sections[4],samplePmc(v,tick));
     ObjModel old;appendPmcSceneInstance(old,oldv,{0,0,750},180,{0,0},false);
     auto before=closest(olda,old),after=closest(A,V);
     std::cout<<" | "<<tick<<": "<<before<<" -> "<<after;
     if(name=="st_pw.pmc"&&(label=="LEGLOKI"||label=="LEGLOKS")&&tick==50){
      ++sting;pmc_require(after<20&&before>after*4,"Sting shared-root contact regression");
     }
    }
    std::cout<<"\n";
   }
  }
 }
 pmc_require(sting==2&&examples>=9,"reference cases missing");
 std::cout<<"Root anchors matched; qualifying pairs="<<pairs<<" sampled meshes="<<poses<<" reference cases="<<examples<<"; Sting contact regressions passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
