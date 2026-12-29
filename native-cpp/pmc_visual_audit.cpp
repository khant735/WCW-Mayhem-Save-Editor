// Read-only research tool. Contact sheets/frames are private local scratch
// outputs of the user's own mounted archives, not distributed game assets.
#include "pmc_scene.hpp"
#include "pmc_visual_names.hpp"
#include "p3o_render.hpp"
#include "big_core.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace mayhem;using namespace wcw;
namespace fs=std::filesystem;
static Bytes read(const fs::path& p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("input unavailable");return Bytes(std::istreambuf_iterator<char>(f),{});}
static auto entries(const Bytes& b){std::map<std::string,BigEntry> r;for(auto e:big_entries(b,true))r.emplace(obj_lower(e.name),e);return r;}
static auto bytes(const Bytes& b,const BigEntry& e){return std::span<const uint8_t>(b).subspan(e.offset,e.size);}
static void ppm(const fs::path& p,const Image& im){std::ofstream f(p,std::ios::binary);f<<"P6\n"<<im.width<<" "<<im.height<<"\n255\n";for(auto px:im.pixels)f.write(reinterpret_cast<const char*>(px.data()),3);if(!f)throw std::runtime_error("image write");}
static std::string clean(std::string s){for(auto& c:s)if(c=='\t'||c=='\n'||c=='\r')c=' ';return s;}
struct Model {std::span<const uint8_t> b;ObjModel raw;size_t joint;};
static void tint(ObjModel& m,unsigned material){for(auto& f:m.faces){f.material=material;f.textured=true;for(auto& uv:f.uv)uv={0,0};}}
static ObjModel at(const Model& m,const PmcClip& a,const PmcClip* v,unsigned t,const PmcProfile& p){
 auto pose=[&](const PmcClip& c){auto tick=pmcHoldTick(t,c.duration);return posePmcModel(m.raw,m.b,m.joint,samplePmcPose(c,tick,p,false),v?pmcAuthoredPairRoot(a,c,tick,false):samplePmcRootDefault(c,tick));};
 auto result=pose(a);tint(result,0);
 if(v){auto b=pose(*v);tint(b,0);appendPmcSceneInstance(result,b,{},0,{1,1},false);for(size_t i=result.faces.size()-b.faces.size();i<result.faces.size();++i)result.faces[i].material=1;}
 return result;
}
static void render(const fs::path& folder,unsigned group,const Model& model,const PmcClip& a,const PmcClip* v,const PmcProfile& p,bool full){
 const unsigned duration=v?pmcPairDuration(a.duration,v->duration):a.duration;
 std::array<int16_t,3> lo{32767,32767,32767},hi{-32768,-32768,-32768};
 // Sample every native tick for stable camera extent, not time-normalized playback.
 for(unsigned t=0;t<duration;++t)for(auto q:at(model,a,v,t,p).vertices)for(int i=0;i<3;++i){lo[i]=std::min(lo[i],q[i]);hi[i]=std::max(hi[i],q[i]);}
 std::vector<std::array<int16_t,3>> ref;for(unsigned mask=0;mask<8;++mask)ref.push_back({mask&1?hi[0]:lo[0],mask&2?hi[1]:lo[1],mask&4?hi[2]:lo[2]});
 constexpr unsigned W=144, H=144,N=7;
 const std::vector<Image> tex{{1,1,{{85,190,236,255}}},{1,1,{{242,152,83,255}}}};
 Image sheet{W*N,H*2,std::vector<Pixel>(W*N*H*2)};
 auto draw=[&](unsigned t,double yaw,double pitch,unsigned size){auto m=at(model,a,v,t,p);m.previewReference=ref;P3OCamera c;c.yaw=yaw;c.pitch=pitch;c.zoom=1.23;return renderObjP3O(m,c,ObjView::Textured,tex,TextureFilter::Nearest,false,0,{},nullptr,size,size);};
 for(unsigned i=0;i<N;++i)for(unsigned k=0;k<2;++k){auto im=draw((duration-1)*i/(N-1),k?100:25,k?22:12,W);for(unsigned y=0;y<H;++y)std::copy_n(im.pixels.begin()+y*W,W,sheet.pixels.begin()+(k*H+y)*sheet.width+i*W);}
 ppm(folder/(std::to_string(group)+".ppm"),sheet);
 if(full){auto dir=folder/("motion-"+std::to_string(group));fs::create_directories(dir);for(unsigned t=0;t<duration;++t){auto num=std::to_string(t);ppm(dir/("frame"+std::string(4-num.size(),'0')+num+".ppm"),draw(t,35,16,224));}}
}
int main(int argc,char** argv){try{
 const bool allFrames=argc==14&&std::string_view(argv[13])=="--all-frames";
 const bool indexOnly=argc==14&&std::string_view(argv[13])=="--index-only";
 const bool selectedFrames=argc==14&&std::string_view(argv[13]).starts_with("--motion-groups=");
 std::set<unsigned> selected;
 if(selectedFrames){std::istringstream input(std::string(argv[13]+16));std::string token;while(std::getline(input,token,',')){
  size_t used=0;unsigned long n=std::stoul(token,&used);pmc_require(used==token.size()&&n>0&&n<=100000,"Invalid motion group");selected.insert(unsigned(n));
 }pmc_require(!selected.empty(),"No motion groups selected");}
 if(argc!=13&&!allFrames&&!indexOnly&&!selectedFrames){std::cerr<<"Usage: pmc_visual_audit output retail-DATA MOTEX EXE GAME FLUFF prototype-DATA MOTEX EXE GAME FLUFF FE_MAIN [--all-frames | --index-only | --motion-groups=81,197]\n";return 2;}
 fs::path out=argv[1];fs::create_directories(out);
 std::ofstream index(out/"records.tsv"),groups(out/"groups.tsv");
 index<<"revision\tbank\trow\tid\tlabel\tmode\tduration\tdecoded_sha256\tgroup\tpaired_row\tpaired_id\tpaired_sha256\tcategory\tclass\tresponse_role\tcontexts\tcontrol_mask\troster_title\tcaw_title\n";
 groups<<"group\trevision\tbank\trow\tid\tlabel\tduration\tpaired_row\tpaired_id\tmodel\tdecoded_sha256\tpaired_sha256\tmode\tstatus\n";
 std::map<std::string,unsigned> ids;size_t rows=0, rendered=0,failed=0,reviewed=0;
 auto fe=read(argv[12]);auto fsentries=entries(fe);auto stats=bytes(fe,fsentries.at("stats.psx"));
 for(int rev=0;rev<2;++rev){
  int n=2+rev*5;auto d=read(argv[n]),m=read(argv[n+1]),e=read(argv[n+2]),game=read(argv[n+3]),fluff=read(argv[n+4]);
  auto p=rev?pmcProfileFromPrototypeExe(e):pmcProfileFromExe(e);auto db=entries(d),mb=entries(m);
  auto pch=bytes(d,db.at("wrestler.pch"));auto metadata=inspectPmcMetadata(pch);auto roles=inspectPmcRosterRoles(pch);auto titles=inspectPmcRosterTitles(stats,roles);
  PmcTitles caw;try{caw=inspectPmcFinisherTitles(fluff);}catch(const std::exception&){if(!rev)throw;}
  auto rules=inspectPmcContextRules(game,rev);rules.controllerPadVerified=pmcVerifyDefaultController(e,rev);rules.reversalExeVerified=pmcVerifyReversalExecutable(e,rev);rules.abilityExeVerified=pmcVerifyAbilityExecutable(e,rev);rules.reversalTable=inspectPmcReversalTable(pch);
  const auto version=rev?"prototype":"retail";
  for(auto& [bank,entry]:db){if(!bank.ends_with(".pmc"))continue;auto b=bytes(d,entry);auto dir=inspectPmcBank(b,bank,p);const auto& md=pmcMetadataForBank(bank,metadata,rev);
   std::string model=pmcBankAssociation(bank)=="retail wrestler bank"?bank.substr(0,2):"go";if(model=="sy")model="sr";model+="_psx.p3o";
   auto modelBytes=bytes(m,mb.at(model));Model mesh{modelBytes,decodeObjP3O(modelBytes,false),decodeP3OLayout(modelBytes).sections[4]};
   auto reviewedNames=pmcVisualBankNames(bank,b,dir,md,p);
   std::vector<PmcClip> clips;std::vector<std::string> hashes;
   for(auto& en:dir.entries){clips.push_back(decodePmcClip(b,en,p));hashes.push_back(pmcHex(pmcIdentity(pmcRecordBytes(b,en),clips.back()).decoded));}
   for(size_t i=0;i<clips.size();++i){const auto& en=dir.entries[i];const auto& a=clips[i];auto pair=pmcPairedRow(dir,i,md);if(pair&&!pmcAuthoredPairEligible(bank,dir,md,p,a,clips[*pair]))pair.reset();
    std::string ph=pair?hashes[*pair]:"",pr=pair?std::to_string(*pair+1):"",pi=pair?std::to_string(clips[*pair].id):"";
    // Mode and paired track included; namespace metadata is still retained per record.
    auto key=hashes[i]+":"+std::to_string(a.mode)+":"+ph+(pair?":"+std::to_string(clips[*pair].mode):"");
    auto [it,fresh]=ids.emplace(key,unsigned(ids.size()+1));auto group=it->second;std::string id=en.hasId?std::to_string(en.id):"";
    auto category=classifyPmc(bank,en,md,roles);std::string ctx;
    if(en.hasId)if(auto role=roles.find(pmcBankStem(bank));role!=roles.end())for(size_t r=0;r<pmcContextRows;++r)for(size_t c=0;c<pmcMoveColumns;++c)if(role->second.contextualMoves[r][c]==int(en.id)){if(!ctx.empty())ctx+=';';ctx+=std::to_string(r)+":"+std::to_string(c);}
    index<<version<<'\t'<<bank<<'\t'<<i+1<<'\t'<<id<<'\t'<<clean(en.label)<<'\t'<<a.mode<<'\t'<<a.duration<<'\t'<<hashes[i]<<'\t'<<group<<'\t'<<pr<<'\t'<<pi<<'\t'<<ph<<'\t'<<pmcCategoryNames[size_t(category.category)]<<'\t'<<(en.hasId&&en.id<md.size()?std::to_string(md[en.id].actionClass):"")<<'\t'<<(en.hasId&&en.id<md.size()?std::to_string(md[en.id].responseRole):"")<<'\t'<<ctx<<'\t'<<pmcControlMask(bank,en,md,roles,&rules)<<'\t'<<clean(pmcRosterFinisherTitle(bank,en,roles,titles))<<'\t'<<clean(pmcFinisherTitle(bank,en,roles,caw))<<'\n';
    ++rows;
    if(reviewedNames[i]){++reviewed;pmc_require(reviewedNames[i]->group==group,"visual lookup group mismatch");}
    if(fresh){std::string status=indexOnly?"index only":"rendered";try{auto label=obj_lower(en.label);bool full=label=="legloks"||label=="legloki"||label=="leglokf"||label=="cripfac"||label=="liontam"||label=="ddtinv"||label=="legdrop"||label=="tbkshot";if(!indexOnly){render(out,group,mesh,a,pair?&clips[*pair]:nullptr,p,(selectedFrames?selected.contains(group):full||allFrames));++rendered;}}catch(const std::exception& ex){++failed;status=clean(ex.what());}
     groups<<group<<'\t'<<version<<'\t'<<bank<<'\t'<<i+1<<'\t'<<id<<'\t'<<clean(en.label)<<'\t'<<a.duration<<'\t'<<pr<<'\t'<<pi<<'\t'<<model<<'\t'<<hashes[i]<<'\t'<<ph<<'\t'<<a.mode<<'\t'<<status<<'\n';
    }
   }
   std::cerr<<version<<" "<<bank<<" rows "<<rows<<" groups "<<ids.size()<<" rendered "<<rendered<<" failures "<<failed<<"\n";
  }
 }
 if(selectedFrames)pmc_require(*selected.rbegin()<=ids.size(),"Selected motion group not found");
 std::cout<<"Records "<<rows<<" groups "<<ids.size()<<" contact sheets "<<rendered<<" failed "<<failed<<" reviewed identity matches "<<reviewed<<"\n";return failed?1:0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
