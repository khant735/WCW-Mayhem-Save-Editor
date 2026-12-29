#pragma once
// Read-only visual review catalogue. Exact decoded identity including mode
// and eligible response identity is required, never a footer ID or label alone.
#include "pmc_identity.hpp"
#include "pmc_scene.hpp"
namespace mayhem {
struct PmcVisualName {
 unsigned group,mode,pairMode;
 std::string_view decoded,pair,confidence,name,evidence;
};
inline constexpr PmcVisualName pmcVisualNames[]={
#include "pmc_visual_names.inc"
};
inline const PmcVisualName* pmcVisualLookup(std::string_view decoded,unsigned mode,
 std::string_view pair={},unsigned pairMode=0){
 for(const auto& n:pmcVisualNames)
  if(n.decoded==decoded&&n.mode==mode&&n.pair==pair&&n.pairMode==pairMode)return &n;
 return nullptr;
}
inline std::vector<const PmcVisualName*> pmcVisualBankNames(const std::string& name,
 std::span<const uint8_t> bytes,const PmcDirectory& dir,const PmcMetadataTable& metadata,
 const PmcProfile& profile){
 std::vector<const PmcVisualName*> result(dir.entries.size());
 if(!profile.fromExecutable||name.starts_with("external:"))return result;
 std::vector<std::optional<PmcClip>> clips(dir.entries.size());
 std::vector<std::string> hashes(dir.entries.size());
 for(size_t i=0;i<dir.entries.size();++i)try{
  const auto& e=dir.entries[i];if(!e.valid)continue;
  auto c=decodePmcClip(bytes,e,profile);
  hashes[i]=pmcHex(pmcIdentity(pmcRecordBytes(bytes,e),c).decoded);clips[i]=std::move(c);
 }catch(const std::exception&){}
 for(size_t i=0;i<clips.size();++i)if(clips[i]){
  auto pair=pmcPairedRow(dir,i,metadata);
  if(pair&&(!clips[*pair]||!pmcAuthoredPairEligible(name,dir,metadata,profile,*clips[i],*clips[*pair])))pair.reset();
  result[i]=pmcVisualLookup(hashes[i],clips[i]->mode,pair?hashes[*pair]:"",pair?clips[*pair]->mode:0);
 }
 return result;
}
inline std::string pmcVisualReport(const PmcVisualName* n){
 if(!n)return "Visual identification: not manually reviewed / no exact reviewed identity match.\n";
 return "Visual identification: "+std::string(n->name)+" | confidence: "+std::string(n->confidence)+
  " | group "+std::to_string(n->group)+" (reviewed representative; exact decoded identity)\nEvidence: "+std::string(n->evidence)+
  "\nRendered pose evidence is not proof of native move selection, contact timing or world placement.\n";
}
inline bool pmcVisualSearch(std::string_view query,std::string_view label,const PmcVisualName* n,
 std::string_view roster={},std::string_view caw={}){
 auto fold=[](std::string_view a){std::string b(a);for(char& c:b)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return b;};
 std::string text=fold(label);text+=' ';text+=fold(roster);text+=' ';text+=fold(caw);
 if(n){text+=' ';text+=fold(n->name);text+=' ';text+=fold(n->confidence);}
 std::istringstream terms(fold(query));std::string term;
 while(terms>>term)if(text.find(term)==std::string::npos)return false;
 return true;
}
}
