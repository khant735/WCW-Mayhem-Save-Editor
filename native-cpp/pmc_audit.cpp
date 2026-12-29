#include "psx_disc.hpp"
#include "pmc_catalog.hpp"
#include "pmc_identity.hpp"
#include "pmc_scene.hpp"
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
struct Totals {size_t banks{},entries{},decoded{},failures{},angleIntervals{},sameNegativeWrap{},affectedClips{};int minAngle=32767,maxAngle=-32768;};
static bool listRecords=false, fingerprints=false, angleAudit=false;
static PmcMetadataTable metadata;
static std::optional<PmcContextRules> controllerRules;
static Bytes controllerExe;
static std::array<size_t,pmcMoveTypeNames.size()> controlCounts{};
static PmcRosterRoles roles;
static PmcTitles titles;
static Bytes stats;
static PmcRosterTitles rosterTitles;
static void joinStats(){rosterTitles.clear();if(!stats.empty()&&!roles.empty())try{rosterTitles=inspectPmcRosterTitles(stats,roles);}catch(const std::exception& e){std::cout<<"Roster titles unavailable: "<<e.what()<<"\n";}}
static void readMetadata(std::span<const uint8_t> b){
 if(controllerRules){controllerRules->reversalTable.reset();try{controllerRules->reversalTable=inspectPmcReversalTable(b);}catch(const std::exception&){} }
 try{metadata=inspectPmcMetadata(b);roles=inspectPmcRosterRoles(b);joinStats();std::cout<<"PCH metadata rows="<<metadata.size()<<" roster roles="<<roles.size()<<"\n";}
 catch(const std::exception& e){metadata.clear();roles.clear();rosterTitles.clear();std::cout<<"PCH metadata unavailable: "<<e.what()<<"\n";}
}
static void bankReport(const std::string& name,std::span<const uint8_t> b,const PmcProfile& profile,Totals& total){
 ++total.banks;
 const auto& bankMetadata=pmcMetadataForBank(name,metadata,profile.prototype);
 try{
  if(fingerprints)std::cout<<"PMC_BANK_V1\t"<<name<<"\t"<<b.size()<<"\t"<<pmcCrcHex(pmcCrc32(b))<<"\t"<<pmcHex(pmcSha256(b))<<"\n";
  auto d=inspectPmcBank(b,name,profile);size_t good=0,bad=0,keys=0;std::set<unsigned> ids;unsigned minTick=255,maxTick=0;
  total.entries+=d.entries.size();std::array<size_t,pmcCategoryNames.size()> categories{};
  for(size_t i=0;i<d.entries.size();++i){const auto& e=d.entries[i];auto c=classifyPmc(name,e,bankMetadata,roles);++categories[size_t(c.category)];
   auto control=pmcControlMask(name,e,bankMetadata,roles,controllerRules?&*controllerRules:nullptr);
   for(size_t k=26;k<controlCounts.size();++k)if(control&(uint64_t(1)<<k))++controlCounts[k];
   if(listRecords){
    std::cout<<name<<" row="<<i+1<<" id="<<(e.hasId?std::to_string(e.id):"-")<<" label="<<e.label<<" category="<<pmcCategoryNames[size_t(c.category)]<<" ["<<c.evidence<<"]";
    auto title=pmcFinisherTitle(name,e,roles,titles);
    if(c.category==PmcCategory::Finisher){auto roster=pmcRosterFinisherTitle(name,e,roles,rosterTitles);std::cout<<" roster title="<<roster<<" CAW title="<<title<<" ["<<pmcTitleComparison(roster,title)<<"]";}
    std::cout<<" move_types="<<pmcMoveTypeLabel(pmcMoveTypeMask(name,e,bankMetadata))<<" participants="<<pmcParticipantNames[size_t(classifyPmcParticipants(name,e,bankMetadata))];
    if(e.valid&&e.hasId&&e.id<bankMetadata.size()&&pmcBankStem(name)!="fluff"){
     const auto& m=bankMetadata[e.id];std::cout<<" action_class="<<m.actionClass<<" response_role="<<m.responseRole<<" response IDs=";
     for(int id:m.responses)std::cout<<id<<",";
    }
    std::cout<<"\n";
   }try{
    if(!e.valid)throw std::runtime_error(e.error);
    auto clip=decodePmcClip(b,e,profile);
    if(angleAudit){
     bool affected=false;
     for(size_t k=1;k<clip.keys.size();++k)for(size_t j=0;j<20;++j)for(size_t a=0;a<3;++a){
      int x=int(clip.keys[k-1][j][a]),y=int(clip.keys[k][j][a]);
      ++total.angleIntervals;total.minAngle=std::min({total.minAngle,x,y});total.maxAngle=std::max({total.maxAngle,x,y});
      if(x<0&&y<0&&std::abs(x-y)>2048){++total.sameNegativeWrap;affected=true;}
     }
     total.affectedClips+=affected;
    }
    if(fingerprints){
     auto raw=pmcRecordBytes(b,e);auto id=pmcIdentity(raw,clip);
     std::cout<<"PMC_RECORD_V1\t"<<(profile.prototype?"prototype":"retail")<<"\t"<<profile.fromExecutable<<"\t"<<profile.scale<<"\t"<<profile.scaleFromExecutable
      <<"\t"<<name<<"\t"<<i+1<<"\t"<<(e.hasId?std::to_string(e.id):"-")<<"\t"<<e.label<<"\t"<<d.layout<<"\t"<<e.offset<<"\t"<<raw.size()
      <<"\t"<<clip.duration<<"\t"<<clip.keys.size()<<"\t"<<clip.rootKeys.size()<<"\t"<<clip.mode
      <<"\t"<<pmcCrcHex(id.crc)<<"\t"<<pmcHex(id.raw)<<"\t"<<pmcHex(id.timing)<<"\t"<<pmcHex(id.rotation)<<"\t"<<pmcHex(id.root)<<"\t"<<pmcHex(id.decoded)<<"\t";
     for(auto channel:profile.channel)std::cout<<channel<<",";
     std::cout<<"\n";
    }
    ++good;if(clip.hasId)ids.insert(clip.id);keys+=clip.keys.size();
    if(listRecords&&pmcBankStem(name)!="fluff")if(auto row=pmcPairedRow(d,i,bankMetadata)){try{auto response=decodePmcClip(b,d.entries[*row],profile);auto duration=pmcPairDuration(clip.duration,response.duration);
     // Exercise both tracks, including the held sample of the shorter clip.
     for(unsigned tick=0;tick<duration;++tick){
      auto a=pmcHoldTick(tick,clip.duration),v=pmcHoldTick(tick,response.duration);
      (void)samplePmc(clip,a);(void)samplePmcRootDefault(clip,a);(void)samplePmc(response,v);(void)samplePmcRootDefault(response,v);
     }
     // Inspection offsets are deliberately arbitrary, not native timing estimates.
     for(unsigned delay:{1u,30u,pmcMaxResponseDelay}){
      auto span=std::max(clip.duration,pmcSceneSpan(response.duration,true,delay));
      for(unsigned tick=0;tick<span;++tick){
       auto a=pmcHoldTick(tick,clip.duration),v=pmcSceneTick(tick,response.duration,true,delay);
       (void)samplePmc(clip,a);(void)samplePmcRootDefault(clip,a);(void)samplePmc(response,v);(void)samplePmcRootDefault(response,v);
      }
     }
     std::cout<<name<<" pair-preview id="<<e.id<<" response="<<response.id<<" ticks="<<clip.duration<<"/"<<response.duration<<" span="<<duration<<" equipped="<<(c.category==PmcCategory::Finisher)<<"\n";}catch(const std::exception& ex){++total.failures;std::cout<<name<<" pair-preview error: "<<ex.what()<<"\n";} }
    minTick=std::min(minTick,clip.duration);maxTick=std::max(maxTick,clip.duration);
   }catch(const std::exception& ex){++bad;std::cout<<name<<" row="<<i+1<<" id="<<e.id<<" rejected: "<<ex.what()<<"\n";
    if(fingerprints&&e.valid){auto raw=pmcRecordBytes(b,e);std::cout<<"PMC_RAW_ONLY_V1\t"<<(profile.prototype?"prototype":"retail")<<"\t"<<name<<"\t"<<i+1<<"\t"<<raw.size()<<"\t"<<pmcCrcHex(pmcCrc32(raw))<<"\t"<<pmcHex(pmcSha256(raw))<<"\n";}
   }}
  total.decoded+=good;total.failures+=bad;
  std::cout<<name<<" layout="<<d.layout<<" entries="<<d.entries.size()<<" decoded="<<good<<" rejected="<<bad<<" unique_ids="<<ids.size()<<" keys="<<keys;
  if(good)std::cout<<" ticks="<<minTick<<".."<<maxTick;
  std::cout<<"\n";
  if(listRecords){std::cout<<"  categories: ";for(size_t j=1;j<categories.size();++j)if(categories[j])std::cout<<pmcCategoryNames[j]<<"="<<categories[j]<<"; ";std::cout<<"\n";}
 }catch(const std::exception& ex){++total.failures;std::cout<<name<<" rejected: "<<ex.what()<<"\n";}
}
static void dataReport(std::span<const uint8_t> b,const PmcProfile& profile,Totals& total){
 auto entries=big_entries(b,true);metadata.clear();roles.clear();rosterTitles.clear();
 for(auto e:entries)if(obj_lower(e.name)=="wrestler.pch")readMetadata(b.subspan(e.offset,e.size));
 for(auto e:entries)if(obj_lower(e.name).ends_with(".pmc"))bankReport(e.name,b.subspan(e.offset,e.size),profile,total);
 if(pmcReversalVerified(controllerRules?&*controllerRules:nullptr)){
  std::map<int,size_t> sets;for(auto& [stem,role]:roles)++sets[role.reversalSet];
  for(auto [set,count]:sets)std::cout<<"Reversal set "<<set<<" roster count="<<count<<"\n";
 }
 size_t contextual=0,equipped=0,localContext=0,localEquipped=0,class18=0;
 std::set<unsigned> sharedIds;
 for(const auto& e:entries)if(obj_lower(e.name)=="base_pw.pmc"){
  auto dir=inspectPmcBank(b.subspan(e.offset,e.size),e.name,profile);
  for(const auto& row:dir.entries)if(row.valid&&row.hasId)sharedIds.insert(row.id);
 }
 std::array<size_t,pmcContextRows> assigned{},own{},shared{},missing{};
 std::map<int,size_t> finContexts;
 for(const auto& [stem,role]:roles){
  std::set<unsigned> ids;
  for(const auto& e:entries)if(obj_lower(e.name)==stem+".pmc"){
   auto dir=inspectPmcBank(b.subspan(e.offset,e.size),e.name,profile);
   for(const auto& row:dir.entries)if(row.valid&&row.hasId)ids.insert(row.id);
   break;
  }
  auto count=[&](int id,size_t& total,size_t& own){if(id<0)return;++total;if(ids.count(unsigned(id)))++own;if(size_t(id)<metadata.size()&&metadata[id].actionClass==18)++class18;};
  for(auto id:role.contextualTaunts)count(id,contextual,localContext);
  for(auto id:role.taunts)count(id,equipped,localEquipped);
  ++finContexts[role.finisherContext];
  for(size_t ctx=0;ctx<pmcContextRows;++ctx)for(auto id:role.contextualMoves[ctx]){
   if(id<0)continue;++assigned[ctx];
   if(ids.count(unsigned(id)))++own[ctx];
   else if(sharedIds.count(unsigned(id)))++shared[ctx];
   else ++missing[ctx];
  }
 }
 for(size_t ctx=0;ctx<pmcContextRows;++ctx)
  std::cout<<"context "<<ctx<<" assigned="<<assigned[ctx]<<" own="<<own[ctx]<<" shared-only="<<shared[ctx]<<" unmatched="<<missing[ctx]<<"\n";
 for(const auto& [ctx,count]:finContexts)std::cout<<"equipped finisher context "<<ctx<<" roster count="<<count<<"\n";
 std::cout<<"taunt contextual slots="<<contextual<<" own-bank matches="<<localContext<<" equipped slots="<<equipped<<" own-bank matches="<<localEquipped<<" class18="<<class18<<"\n";

}
int main(int argc,char**argv){try{
 if(argc<2){std::cerr<<"Usage: MayhemPmcAudit [--list] [--angle-audit] [--fingerprints] [--game GAME.OVR (after executable option)] [--prototype] [--prototype-exe PSX.EXE] [--stats stats.psx] [--fluff FLUFF.OVR] [--pch wrestler.pch] [--exe SLUS_009.63] <PMC|DATA.BIG|disc image> ...\n";return 2;}
 PmcProfile profile;Totals total;
 for(int i=1;i<argc;++i){
  std::filesystem::path path(argv[i]);auto ext=obj_lower(path.extension().string());
  if(path=="--list"){listRecords=true;continue;}
  if(path=="--angle-audit"){angleAudit=true;continue;}
  if(path=="--fingerprints"){fingerprints=true;std::cout<<"PMC_RECORD_COLUMNS_V1\trevision\texecutable_anchors\tscale\texecutable_scale\tbank\trow\tid\tlabel\tlayout\toffset\tbytes\tduration\trotation_keys\troot_keys\tmode\tcrc32\traw_sha256\ttiming_sha256\trotation_sha256\troot_sha256\tdecoded_sha256\tchannel_map\n";continue;}
  if(path=="--game"){if(++i==argc)throw std::runtime_error("Missing GAME.OVR");
   auto rules=inspectPmcContextRules(readFile(argv[i]),profile.prototype);
   rules.controllerPadVerified=pmcVerifyDefaultController(controllerExe,profile.prototype);rules.reversalExeVerified=pmcVerifyReversalExecutable(controllerExe,profile.prototype);rules.abilityExeVerified=pmcVerifyAbilityExecutable(controllerExe,profile.prototype);controllerRules=rules;
   std::cout<<"Controller overlay/default pad anchors: "<<rules.controllerOverlayVerified<<"/"<<rules.controllerPadVerified<<"\n";
   std::cout<<"Loading route / target cycle / run latch anchors: "<<rules.loadingRoutesVerified<<"/"<<rules.targetCycleVerified<<"/"<<rules.runLatchVerified<<" | reversal overlay/exe: "<<rules.reversalOverlayVerified<<"/"<<rules.reversalExeVerified<<" | running path: "<<rules.runningPathVerified<<" | hold/escape/rope: "<<rules.holdPathVerified<<"/"<<rules.escapePathVerified<<"/"<<rules.ropePathVerified<<"\n";
   std::cout<<"Ability overlay/exe / interrupt / pin transitions: "<<rules.abilityOverlayVerified<<"/"<<rules.abilityExeVerified<<"/"<<rules.interruptVerified<<"/"<<rules.pinTransitionVerified<<"\n";
   std::cout<<"GAME.OVR mask/routing table: "<<rules.masks.size()<<" masks, "<<rules.route.size()<<" rows; anchors matched\n";continue;}
  if(path=="--prototype"){profile=pmcPrototypePreviewProfile();continue;}
  if(path=="--prototype-exe"){if(++i==argc)throw std::runtime_error("Missing prototype executable argument");controllerExe=readFile(argv[i]);profile=pmcProfileFromPrototypeExe(controllerExe);continue;}
  if(path=="--fluff"){if(++i==argc)throw std::runtime_error("Missing FLUFF argument");auto b=readFile(argv[i]);if(controllerRules){controllerRules->abilityFluffVerified=pmcVerifyAbilityFluff(b,profile.prototype);std::cout<<"Ability FLUFF anchors: "<<controllerRules->abilityFluffVerified<<"\n";}titles.clear();try{titles=inspectPmcFinisherTitles(b);}catch(const std::exception&){if(!profile.prototype)throw;}std::cout<<"CAW title keys="<<titles.size()<<"\n";continue;}
  if(path=="--stats"){if(++i==argc)throw std::runtime_error("Missing stats argument");stats=readFile(argv[i]);joinStats();continue;}
  if(path=="--pch"){if(++i==argc)throw std::runtime_error("Missing PCH argument");readMetadata(readFile(argv[i]));continue;}
  if(path=="--exe"){if(++i==argc)throw std::runtime_error("Missing executable argument");controllerExe=readFile(argv[i]);profile=pmcProfileFromExe(controllerExe);continue;}
  if(ext==".pmc")bankReport(path.filename().string(),readFile(path),profile,total);
  else if(ext==".big"){auto b=readFile(path);dataReport(b,profile,total);}
  else if(ext==".bin"||ext==".cue"||ext==".ccd"||ext==".img"||ext==".iso"){
   PSXDisc d(path);
   if(d.prototype)try{profile=pmcProfileFromPrototypeExe(d.read("PSX.EXE"));}catch(const std::exception& e){profile=pmcPrototypePreviewProfile();std::cout<<"Prototype compatibility preview: "<<e.what()<<"\n";}
   else profile=pmcProfileFromExe(d.read("SLUS_009.63"));
   titles.clear();try{titles=inspectPmcFinisherTitles(d.read("FLUFF.OVR"));}catch(const std::exception&){}
   stats.clear();try{auto front=d.read("FE_MAIN.BIG");for(auto e:big_entries(front,true))if(obj_lower(e.name)=="stats.psx"){stats.assign(front.begin()+e.offset,front.begin()+e.offset+e.size);break;}}catch(const std::exception&){}
   auto b=d.read("DATA.BIG");dataReport(b,profile,total);
  }else throw std::runtime_error("Use a PMC bank, DATA.BIG or disc image");
 }
 std::cout<<"banks="<<total.banks<<" entries="<<total.entries<<" decoded="<<total.decoded<<" rejected="<<total.failures<<" channel_map="<<(profile.prototype?(profile.fromExecutable?"prototype executable lookup":"prototype compatibility default"):(profile.fromExecutable?"retail executable":"retail default"))<<" scale="<<profile.scale<<(profile.scaleFromExecutable?" (executable)":(profile.prototype?" (prototype compatibility default)":" (retail default)"))<<"\n";
 if(controllerRules&&controllerRules->controllerVerified())for(size_t k=26;k<controlCounts.size();++k)std::cout<<pmcMoveTypeNames[k]<<": "<<controlCounts[k]<<" records\n";
 if(angleAudit)std::cout<<"angle intervals="<<total.angleIntervals<<" same-sign negative wraps="<<total.sameNegativeWrap<<" affected clips="<<total.affectedClips<<" range="<<total.minAngle<<".."<<total.maxAngle<<"\n";
 return total.banks&&total.failures==0?0:1;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}}
