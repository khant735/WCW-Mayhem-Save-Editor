#include "psx_disc.hpp"
#include "pmc_motion.hpp"
#include <iostream>
using namespace wcw;
using namespace mayhem;
static Bytes readFile(const std::filesystem::path& p){
 auto size=std::filesystem::file_size(p);
 if(size>256ull*1024*1024)throw std::runtime_error("Input too large");
 std::ifstream f(p,std::ios::binary);Bytes b(size_t(size),0);
 if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size())))throw std::runtime_error("Cannot read file");
 return b;
}
struct Totals {size_t banks{},entries{},decoded{},failures{};};
static void bankReport(const std::string& name,std::span<const uint8_t> b,const PmcProfile& profile,Totals& total){
 ++total.banks;
 try{
  auto d=inspectPmc(b);size_t good=0,bad=0,keys=0;std::set<unsigned> ids;unsigned minTick=255,maxTick=0;
  total.entries+=d.entries.size();
  for(size_t i=0;i<d.entries.size();++i){const auto& e=d.entries[i];try{
    if(!e.valid)throw std::runtime_error(e.error);
    auto clip=decodePmcClip(b,e,profile);++good;if(clip.hasId)ids.insert(clip.id);keys+=clip.keys.size();
    minTick=std::min(minTick,clip.duration);maxTick=std::max(maxTick,clip.duration);
   }catch(const std::exception& ex){++bad;std::cout<<name<<" row="<<i<<" id="<<e.id<<" rejected: "<<ex.what()<<"\n";}}
  total.decoded+=good;total.failures+=bad;
  std::cout<<name<<" layout="<<d.layout<<" entries="<<d.entries.size()<<" decoded="<<good<<" rejected="<<bad<<" unique_ids="<<ids.size()<<" keys="<<keys;
  if(good)std::cout<<" ticks="<<minTick<<".."<<maxTick;
  std::cout<<"\n";
 }catch(const std::exception& ex){++total.failures;std::cout<<name<<" rejected: "<<ex.what()<<"\n";}
}
static void dataReport(std::span<const uint8_t> b,const PmcProfile& profile,Totals& total){
 for(auto e:big_entries(b,true))if(obj_lower(e.name).ends_with(".pmc"))bankReport(e.name,b.subspan(e.offset,e.size),profile,total);
}
int main(int argc,char**argv){try{
 if(argc<2){std::cerr<<"Usage: MayhemPmcAudit [--exe SLUS_009.63] <PMC|DATA.BIG|disc image> ...\n";return 2;}
 PmcProfile profile;Totals total;
 for(int i=1;i<argc;++i){
  std::filesystem::path path(argv[i]);auto ext=obj_lower(path.extension().string());
  if(path=="--exe"){if(++i==argc)throw std::runtime_error("Missing executable argument");profile=pmcProfileFromExe(readFile(argv[i]));continue;}
  if(ext==".pmc")bankReport(path.filename().string(),readFile(path),profile,total);
  else if(ext==".big"){auto b=readFile(path);dataReport(b,profile,total);}
  else if(ext==".bin"||ext==".cue"||ext==".ccd"||ext==".img"||ext==".iso"){
   PSXDisc d(path);if(d.prototype)throw std::runtime_error("Prototype PMC profile not validated");
   profile=pmcProfileFromExe(d.read("SLUS_009.63"));auto b=d.read("DATA.BIG");dataReport(b,profile,total);
  }else throw std::runtime_error("Use a PMC bank, DATA.BIG or disc image");
 }
 std::cout<<"banks="<<total.banks<<" entries="<<total.entries<<" decoded="<<total.decoded<<" rejected="<<total.failures<<" channel_map="<<(profile.fromExecutable?"retail executable":"retail default")<<" scale="<<profile.scale<<(profile.scaleFromExecutable?" (executable)":" (retail default)")<<"\n";
 return total.banks&&total.failures==0?0:1;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}}
