#pragma once
// Read-only animation catalogue, deliberately separate from the motion codec.
#include "pmc_motion.hpp"
namespace mayhem {
enum class PmcCategory { All, Finisher, Signature, Move, Taunt, Idle, Movement, Reaction, General, Unknown };
inline constexpr std::array<const char*,10> pmcCategoryNames{
 "All animations","Finishers","Signature moves","Ordinary moves (WIP)","Taunts","Idle / selection",
 "Movement","Reactions / victims","General / other","Unclassified"};
struct PmcMetadata {
 std::string first,second;
 std::array<int,5> responses{-1,-1,-1,-1,-1}; // GAME.OVR 800C2D24 response selection
};
using PmcMetadataTable=std::vector<PmcMetadata>;
using PmcSignatureNames=std::set<std::string>;
inline std::string pmcNameKey(const std::string& name){
 std::string out;for(char c:obj_lower(name))if((c>='a'&&c<='z')||(c>='0'&&c<='9'))out+=c;
 return out;
}
// Retail FE_MAIN stats.psx: 56 hometown/signature pairs. We use exact
// normalized string matches only; this is a name association, not proof
// of a wrestler's equipped move slot or of finisher mechanics.
inline PmcSignatureNames inspectPmcSignatures(std::span<const uint8_t> p){
 pmc_require(p.size()>=452&&pmc_u32(p,0)==112&&pmc_u32(p,4)==452,"PMC signatures: invalid stats table");
 PmcSignatureNames out;
 for(size_t i=1;i<112;i+=2){
  size_t start=pmc_u32(p,4+i*4),end=start;
  if(start<452||start>=p.size())continue;
  while(end<p.size()&&end-start<128&&p[end]>=32&&p[end]<127)++end;
  if(end==p.size()||p[end]!=0)continue;
  auto key=pmcNameKey(std::string(p.begin()+start,p.begin()+end));
  if(key.size()>=4)out.insert(std::move(key));
 }
 return out;
}
inline PmcMetadataTable inspectPmcMetadata(std::span<const uint8_t> p) {
 // 80014D44: header + 12 + count*stride, skip length-prefixed block,
 // then count and 28-byte records. 80021140 relocates the two offsets
 // relative to the end of that table plus four bytes.
 pmc_require(p.size()>=12&&pmc_u32(p,0)==0x5248434b&&pmc_u32(p,8)==508,"PMC metadata: invalid PCH");
 size_t count=pmc_u32(p,4);
 pmc_require(count>0&&count<256&&count<=(p.size()-12)/508,"PMC metadata: invalid PCH count");
 size_t pos=12+count*508;
 size_t skip=pmc_u32(p,pos);
 pmc_require(pos+4<=p.size()&&skip<=p.size()-pos-4,"PMC metadata: invalid string block");
 pos+=4+skip;
 size_t n=pmc_u32(p,pos);pos+=4;
 pmc_require(n>0&&n<=570&&n<=(p.size()-pos)/28,"PMC metadata: invalid ID table");
 size_t base=pos+n*28+4;
 pmc_require(base<=p.size(),"PMC metadata: truncated name pool");
 auto name=[&](size_t offset){
  if(offset>=p.size()-base)return std::string{};
  size_t start=base+offset,end=start;
  while(end<p.size()&&end-start<128&&p[end]>=32&&p[end]<127)++end;
  if(end==p.size()||p[end]!=0)return std::string{};
  return std::string(p.begin()+start,p.begin()+end);
 };
 PmcMetadataTable out(n);
 for(size_t i=0;i<n;++i){
  const auto q=pos+i*28;auto& m=out[i];
  m.first=name(pmc_u32(p,q));m.second=name(pmc_u32(p,q+4));
  constexpr std::array<size_t,5> fields{14,16,18,20,26};
  for(size_t j=0;j<fields.size();++j){
   int id=pmc_s16(p,q+fields[j]);if(id>=0&&id<570&&size_t(id)!=i)m.responses[j]=id;
  }
 }
 return out;
}
inline std::string pmcBankStem(std::string bank){
 bank=obj_lower(std::move(bank));if(bank.ends_with(".pmc"))bank.resize(bank.size()-4);return bank;
}
inline std::string pmcBankAssociation(const std::string& bank){
 const auto s=pmcBankStem(bank);
 if(s=="ba_pw"||s=="lm_pw")return "not in retail wrestler loader table";
 if(s=="fluff")return "front-end / roster";
 if(s=="base_pw")return "shared gameplay";
 if(s=="wpn_pw")return "weapons";
 if(s=="rev1_pw"||s=="rev2_pw"||s=="rev3_pw")return "reversal bank (name)";
 if(s=="anim01"||s=="animfe")return "alternate layout";
 // Verified prefix table at 8008ED14; not a roster name guess.
 constexpr std::string_view prefixes=" mg aw aa bb bw bl bd be bt bh mb cg cb cj ch dm dp di dd eg eb em go hh ho jh jg ka kz kk kn bk ko lp lx ll lj ns pi ps mm ra rm rf rs sa sh sn ss sg so sm sy ws st wr ";
 if(s.size()==5&&s.ends_with("_pw")&&prefixes.find(" "+s.substr(0,2)+" ")!=std::string_view::npos)
  return "retail wrestler bank";
 return {};
}
struct PmcClassification {PmcCategory category=PmcCategory::Unknown;const char* evidence="unclassified";};
inline PmcClassification classifyPmc(const std::string& bank,const PmcEntry& e,const PmcMetadataTable& metadata={},const PmcSignatureNames& signatures={}){
 if(!e.valid)return {};
 const auto s=pmcBankStem(bank),l=obj_lower(e.label);
 auto prefix=[&](std::string_view p){return l.starts_with(p);};
 auto oneOf=[&](std::initializer_list<std::string_view> names){return std::find(names.begin(),names.end(),l)!=names.end();};
 if(s=="fluff")return {PmcCategory::Idle,"front-end loader + roster observation"};
 if(!e.hasId)return {};
 // An ID is not itself proof a move is a finisher. Only explicit role
 // wording is treated as a candidate, and bank/record identity is retained.
 // Names in PCH are displayed independently of classification.
 if(e.id<metadata.size()){
  const auto a=obj_lower(metadata[e.id].first),b=obj_lower(metadata[e.id].second);
  auto explicitRole=[&](std::string_view role){return a==role||b==role||a.starts_with(std::string(role)+":")||b.starts_with(std::string(role)+":");};
  if(explicitRole("finisher")||explicitRole("finishing move"))return {PmcCategory::Finisher,"PCH role text (candidate)"};
  if(explicitRole("signature move"))return {PmcCategory::Signature,"PCH role text (candidate)"};
  if(explicitRole("taunt"))return {PmcCategory::Taunt,"PCH role text (candidate)"};
  if(signatures.contains(pmcNameKey(a))||signatures.contains(pmcNameKey(b)))
   return {PmcCategory::Signature,"exact roster stats/PCH name match (candidate)"};
 }
 if(prefix("taunt")||oneOf({"getsum"}))return {PmcCategory::Taunt,"PMC label (candidate)"};
 if(prefix("idle")||oneOf({"feidle","tbsitid"}))return {PmcCategory::Idle,"PMC label (candidate)"};
 if(prefix("frhdhit")||prefix("frsthit")||prefix("frlghit")||prefix("bkhit")||prefix("bkhdhit")||prefix("bklghit")||
    oneOf({"dazed","splat_b","splat_f","flthrop","faltoro","bkstgr"}))
  return {PmcCategory::Reaction,"PMC label (candidate)"};
 if(prefix("wlk")||prefix("run")||prefix("getup")||prefix("shfl")||prefix("clmb")||
    oneOf({"pivot","rolla","rlovra","rlovrb","smstep","stndhop","trnsits","sittost","aprclim","aprjump","ent2rop","enttoro","ext2rop","exttoro","tbkltri"}))
  return {PmcCategory::Movement,"PMC label (candidate)"};
 if(prefix("grpl")||prefix("apr")||prefix("pin")||prefix("tag")||prefix("lift")||oneOf({"tbksta","tbkljum"})||
    oneOf({"aaaaaaa","vicpose","blkstnc","cnrstnc","cnrrdst","rdstnc_","cnrrec","gplbrka","laytosi","mvgrpl","mvgrpl_","rgrplbk","iriwhip","irshwhp","tripoff","tripout","thr2rop","thrtoro","ddpslid","rprn","cldnapr"}))
  return {PmcCategory::General,"PMC label (candidate)"};
 if(oneOf({"dblxhnd","hedbutt","qckpnch","pwrpnch","kikfrnt","drpki","headtw","faclokf","bkbrkr","bkbrkr_","pwrbomb","armsmsh","bdyslam","gorilla","hiptoss","supvert","pwrslam","gutkn","gutkn_d","gorillb","bakdrop","clthrun","nervhld","slmsid","slmsid_","atom","atom_d","stmbdy","boscrab","knbody","sentona","elbodrp","tbklaxe","ftchktb","treewoe","tbkmoon","tbkshot","smrsltp","suprple","pildrvr","kikmajo"}))
  return {PmcCategory::Move,"PMC label (candidate; attacker/victim not proven)"};
 return {};
}
inline std::vector<size_t> pmcFilteredEntries(const std::string& bank,const PmcDirectory& d,PmcCategory c,const PmcMetadataTable& metadata={},const PmcSignatureNames& signatures={}){
 std::vector<size_t> rows;
 for(size_t i=0;i<d.entries.size();++i)if(c==PmcCategory::All||classifyPmc(bank,d.entries[i],metadata,signatures).category==c)rows.push_back(i);
 return rows;
}
}
