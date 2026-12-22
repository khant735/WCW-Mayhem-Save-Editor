#include "psx_disc.hpp"
#include "pmc_catalog.hpp"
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
static bool listRecords=false;
static PmcMetadataTable metadata;
static PmcSignatureNames signatures;
static void readMetadata(std::span<const uint8_t> b){
 try{metadata=inspectPmcMetadata(b);std::cout<<"PCH metadata rows="<<metadata.size()<<"\n";}
 catch(const std::exception& e){metadata.clear();std::cout<<"PCH metadata unavailable: "<<e.what()<<"\n";}
}
static void bankReport(const std::string& name,std::span<const uint8_t> b,const PmcProfile& profile,Totals& total){
 ++total.banks;
 try{
  auto d=inspectPmc(b);size_t good=0,bad=0,keys=0;std::set<unsigned> ids;unsigned minTick=255,maxTick=0;
  total.entries+=d.entries.size();std::array<size_t,pmcCategoryNames.size()> categories{};
  for(size_t i=0;i<d.entries.size();++i){const auto& e=d.entries[i];auto c=classifyPmc(name,e,metadata,signatures);++categories[size_t(c.category)];
   if(listRecords){
    std::cout<<name<<" row="<<i+1<<" id="<<(e.hasId?std::to_string(e.id):"-")<<" label="<<e.label<<" category="<<pmcCategoryNames[size_t(c.category)]<<" ["<<c.evidence<<"]";
    if(e.valid&&e.hasId&&e.id<metadata.size()){
     const auto& m=metadata[e.id];std::cout<<" text1="<<m.first<<" text2="<<m.second<<" response IDs=";
     for(int id:m.responses)std::cout<<id<<",";
    }
    std::cout<<"\n";
   }try{
    if(!e.valid)throw std::runtime_error(e.error);
    auto clip=decodePmcClip(b,e,profile);++good;if(clip.hasId)ids.insert(clip.id);keys+=clip.keys.size();
    minTick=std::min(minTick,clip.duration);maxTick=std::max(maxTick,clip.duration);
   }catch(const std::exception& ex){++bad;std::cout<<name<<" row="<<i<<" id="<<e.id<<" rejected: "<<ex.what()<<"\n";}}
  total.decoded+=good;total.failures+=bad;
  std::cout<<name<<" layout="<<d.layout<<" entries="<<d.entries.size()<<" decoded="<<good<<" rejected="<<bad<<" unique_ids="<<ids.size()<<" keys="<<keys;
  if(good)std::cout<<" ticks="<<minTick<<".."<<maxTick;
  std::cout<<"\n";
  if(listRecords){std::cout<<"  categories: ";for(size_t j=1;j<categories.size();++j)if(categories[j])std::cout<<pmcCategoryNames[j]<<"="<<categories[j]<<"; ";std::cout<<"\n";}
 }catch(const std::exception& ex){++total.failures;std::cout<<name<<" rejected: "<<ex.what()<<"\n";}
}
static void dataReport(std::span<const uint8_t> b,const PmcProfile& profile,Totals& total){
 auto entries=big_entries(b,true);metadata.clear();
 for(auto e:entries)if(obj_lower(e.name)=="wrestler.pch")readMetadata(b.subspan(e.offset,e.size));
 for(auto e:entries)if(obj_lower(e.name).ends_with(".pmc"))bankReport(e.name,b.subspan(e.offset,e.size),profile,total);
}
int main(int argc,char**argv){try{
 if(argc<2){std::cerr<<"Usage: MayhemPmcAudit [--list] [--stats stats.psx] [--pch wrestler.pch] [--exe SLUS_009.63] <PMC|DATA.BIG|disc image> ...\n";return 2;}
 PmcProfile profile;Totals total;
 for(int i=1;i<argc;++i){
  std::filesystem::path path(argv[i]);auto ext=obj_lower(path.extension().string());
  if(path=="--list"){listRecords=true;continue;}
  if(path=="--stats"){if(++i==argc)throw std::runtime_error("Missing stats argument");signatures=inspectPmcSignatures(readFile(argv[i]));continue;}
  if(path=="--pch"){if(++i==argc)throw std::runtime_error("Missing PCH argument");readMetadata(readFile(argv[i]));continue;}
  if(path=="--exe"){if(++i==argc)throw std::runtime_error("Missing executable argument");profile=pmcProfileFromExe(readFile(argv[i]));continue;}
  if(ext==".pmc")bankReport(path.filename().string(),readFile(path),profile,total);
  else if(ext==".big"){auto b=readFile(path);dataReport(b,profile,total);}
  else if(ext==".bin"||ext==".cue"||ext==".ccd"||ext==".img"||ext==".iso"){
   PSXDisc d(path);if(d.prototype)throw std::runtime_error("Prototype PMC profile not validated");
   profile=pmcProfileFromExe(d.read("SLUS_009.63"));
   signatures.clear();try{auto front=d.read("FE_MAIN.BIG");for(auto e:big_entries(front,true))if(obj_lower(e.name)=="stats.psx")signatures=inspectPmcSignatures(std::span<const uint8_t>(front).subspan(e.offset,e.size));}catch(const std::exception&){}
   auto b=d.read("DATA.BIG");dataReport(b,profile,total);
  }else throw std::runtime_error("Use a PMC bank, DATA.BIG or disc image");
 }
 std::cout<<"banks="<<total.banks<<" entries="<<total.entries<<" decoded="<<total.decoded<<" rejected="<<total.failures<<" channel_map="<<(profile.fromExecutable?"retail executable":"retail default")<<" scale="<<profile.scale<<(profile.scaleFromExecutable?" (executable)":" (retail default)")<<"\n";
 return total.banks&&total.failures==0?0:1;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}}
