// Read-only PMO/PMC visual audit. Reuses the original visual audit renderer.
#define main pmc_visual_audit_main
#include "pmc_visual_audit.cpp"
#undef main
#include "pmc_weapon.hpp"
int main(int argc,char** argv){try{
 if(argc!=5){std::cerr<<"Usage: pmc_prop_visual_audit output DATA.BIG MOTEX.BIG executable\n";return 2;}
 auto d=read(argv[2]),m=read(argv[3]),e=read(argv[4]);PmcProfile p;
 try{p=pmcProfileFromExe(e);}catch(const std::exception&){p=pmcProfileFromPrototypeExe(e);}
 auto db=entries(d),mb=entries(m);const auto pmoBytes=bytes(d,db.at("wpn1_pw.pmo"));auto rows=inspectPmo(pmoBytes);
 auto actorBytes=bytes(m,mb.at("go_psx.p3o"));Model actor{actorBytes,decodeObjP3O(actorBytes,false),decodeP3OLayout(actorBytes).sections[4]};
 fs::path folder=argv[1];fs::create_directories(folder);std::ofstream report(folder/"props.tsv");report<<"bank\trow\tid\tlabel\tpmo\tmodel\tduration\tstatus\n";
 size_t matches=0,failures=0,unmatched=0;
 const std::vector<Image> tex{{1,1,{{85,190,236,255}}},{1,1,{{242,152,83,255}}}};
 for(auto bank:{"wpn_pw.pmc","base_pw.pmc"}){
  auto b=bytes(d,db.at(bank));auto dir=inspectPmcBank(b,bank,p);
  for(size_t i=0;i<dir.entries.size();++i){const auto& en=dir.entries[i];auto row=matchingPmo(rows,bank,en);if(!row){if(std::string_view(bank)=="wpn_pw.pmc")++unmatched;continue;}++matches;
   auto name=std::string(pmoPreviewModel(row->family()));unsigned duration=0;std::string status="rendered";
   try{auto clip=decodePmcClip(b,en,p);duration=clip.duration;auto propClip=decodePmo(pmoBytes,*row,clip);auto prop=decodeObjP3O(bytes(m,mb.at(name)),false);
    auto mesh=[&](unsigned t){std::array<PoseVec,20> joints;auto actorPose=posePmcModel(actor.raw,actor.b,actor.joint,samplePmcPose(clip,t,p,false),samplePmcRootDefault(clip,t),&joints);tint(actorPose,0);
     auto propPose=posePmoModel(prop,propClip,t,pmoAttachment(joints,row->family()=='T'));tint(propPose,0);return appendPmoModel(actorPose,propPose,1,1);};
    std::array<int16_t,3> lo{32767,32767,32767},hi{-32768,-32768,-32768};for(unsigned t=0;t<duration;++t)for(auto q:mesh(t).vertices)for(int a=0;a<3;++a){lo[a]=std::min(lo[a],q[a]);hi[a]=std::max(hi[a],q[a]);}
    std::vector<std::array<int16_t,3>> ref;for(unsigned mask=0;mask<8;++mask)ref.push_back({mask&1?hi[0]:lo[0],mask&2?hi[1]:lo[1],mask&4?hi[2]:lo[2]});
    constexpr unsigned W=144,H=144,N=7;Image sheet{W*N,H*2,std::vector<Pixel>(W*N*H*2)};
    for(unsigned j=0;j<N;++j)for(unsigned k=0;k<2;++k){auto mm=mesh((duration-1)*j/(N-1));mm.previewReference=ref;P3OCamera c;c.yaw=k?100:25;c.pitch=k?22:12;c.zoom=1.23;
     auto im=renderObjP3O(mm,c,ObjView::Textured,tex,TextureFilter::Nearest,false,0,{},nullptr,W,H);for(unsigned y=0;y<H;++y)std::copy_n(im.pixels.begin()+y*W,W,sheet.pixels.begin()+(k*H+y)*sheet.width+j*W);}
    ppm(folder/(std::string(bank)+"-"+std::to_string(i+1)+".ppm"),sheet);
   }catch(const std::exception& ex){status=clean(ex.what());++failures;}
   report<<bank<<'\t'<<i+1<<'\t'<<en.id<<'\t'<<en.label<<'\t'<<row->label<<'\t'<<name<<'\t'<<duration<<'\t'<<status<<'\n';
  }
 }
 std::cout<<"PMO exact matches "<<matches<<", unmatched weapon rows "<<unmatched<<", failures "<<failures<<"\n";return failures?1:0;
}catch(const std::exception& ex){std::cerr<<ex.what()<<"\n";return 1;}}
