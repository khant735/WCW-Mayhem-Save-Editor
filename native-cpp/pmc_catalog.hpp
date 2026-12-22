#pragma once
// Read-only animation catalogue, deliberately separate from the motion codec.
#include "pmc_motion.hpp"
namespace mayhem {
enum class PmcCategory { All, Finisher, Signature, Move, Taunt, Idle, Movement, Reaction, General, Unknown };
inline constexpr std::array<const char*,10> pmcCategoryNames{
 "All animations","Finishers","Signature moves (unverified)","Ordinary moves (WIP)","Taunts","Idle / selection",
 "Movement","Reactions / victims","General / other","Unclassified"};
struct PmcMetadata {
 int actionClass=-1;
 bool responseRole=false;
 std::array<int,5> responses{-1,-1,-1,-1,-1}; // GAME.OVR 800C2D24 response selection
};
using PmcMetadataTable=std::vector<PmcMetadata>;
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
 // The two relocated offsets refer to binary payloads, not display titles.
 pmc_require(pos+n*28+4<=p.size(),"PMC metadata: truncated payload");
 PmcMetadataTable out(n);
 for(size_t i=0;i<n;++i){
  const auto q=pos+i*28;auto& m=out[i];
  m.actionClass=p[q+9];m.responseRole=p[q+25]!=0;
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
// Native CAW preset title key is distinct from the gameplay animation ID.
struct PmcRosterRole {
 int finisher=-1;
 std::array<int,2> taunts{-1,-1};
 unsigned titleKey{};
};
using PmcRosterRoles=std::map<std::string,PmcRosterRole>;
using PmcTitles=std::map<unsigned,std::string>;
inline PmcRosterRoles inspectPmcRosterRoles(std::span<const uint8_t> p){
 pmc_require(p.size()>=12&&pmc_u32(p,0)==0x5248434b&&pmc_u32(p,8)==508,"PMC roles: invalid PCH");
 size_t count=pmc_u32(p,4);
 pmc_require(count>0&&count<=256&&count<=(p.size()-12)/508,"PMC roles: invalid count");
 PmcRosterRoles out;
 for(size_t i=0;i<count;++i){
  size_t q=12+i*508;std::string code{char(p[q+0x1f8]),char(p[q+0x1f9])};code=obj_lower(code);
  if(code.size()!=2||!std::all_of(code.begin(),code.end(),[](char c){return c>='a'&&c<='z';}))continue;
  PmcRosterRole r;r.finisher=pmc_s16(p,q+0x1ec);r.taunts={pmc_s16(p,q+0x1e8),pmc_s16(p,q+0x1ea)};r.titleKey=pmc_u16(p,q+0x1f2);
  out.emplace(code+"_pw",r);
 }
 return out;
}
inline PmcTitles inspectPmcFinisherTitles(std::span<const uint8_t> p){
 // Retail FLUFF overlay base and native CAW table access anchors.
 constexpr size_t base=0x800b08e0,table=0x382f8;
 pmc_require(p.size()>=table+52*12&&pmc_u32(p,0x800c94c0-base)==0x24488bd8&&
 pmc_u32(p,0x800c9570-base)==0x8445003c&&pmc_u32(p,0x800c9574-base)==0x84620008,"PMC titles: unverified FLUFF revision");
 PmcTitles out;
 for(size_t i=0;i<52;++i){
  size_t q=table+i*12,ptr=pmc_u32(p,q+4),key=pmc_u32(p,q+8);
  pmc_require(ptr>=base&&ptr-base<p.size()&&key<4096,"PMC titles: invalid pointer/key");
  size_t start=ptr-base,end=start;
  while(end<p.size()&&end-start<100&&p[end]>=32&&p[end]<127)++end;
  pmc_require(end>start&&end<p.size()&&p[end]==0,"PMC titles: invalid title");
  pmc_require(out.emplace(key,std::string(p.begin()+start,p.begin()+end)).second,"PMC titles: duplicate key");
 }
 return out;
}
inline std::string pmcFinisherTitle(const std::string& bank,const PmcEntry& e,const PmcRosterRoles& roles,const PmcTitles& titles){
 auto it=roles.find(pmcBankStem(bank));
 if(!e.valid||!e.hasId||it==roles.end()||it->second.finisher!=int(e.id))return {};
 auto title=titles.find(it->second.titleKey);return title==titles.end()?std::string{}:title->second;
}
// Strict comparison: default response, same bank, unique ID on both sides,
// opponent-role flag and identical native durations. No spatial alignment claim.
inline std::optional<size_t> pmcPairedRow(const PmcDirectory& d,size_t row,const PmcMetadataTable& m){
 if(row>=d.entries.size())return {};
 const auto& e=d.entries[row];if(!e.valid||!e.hasId||e.id>=m.size()||m[e.id].responseRole)return {};
 int target=m[e.id].responses[0];if(target<0||size_t(target)>=m.size()||!m[target].responseRole)return {};
 size_t sourceCount=0;std::optional<size_t> result;
 for(size_t i=0;i<d.entries.size();++i){const auto& v=d.entries[i];if(!v.valid||!v.hasId)continue;
  if(v.id==e.id)++sourceCount;
  if(int(v.id)==target){if(result)return {};result=i;}
 }
 return sourceCount==1?result:std::nullopt;
}
inline ObjModel pmcComparePoses(ObjModel a,ObjModel b,const ObjModel& bind){
 pmc_require(!bind.vertices.empty()&&a.vertices.size()==bind.vertices.size()&&b.vertices.size()==bind.vertices.size(),"PMC pair: incompatible mesh");
 int lo=32767,hi=-32768;for(auto v:bind.vertices){lo=std::min(lo,int(v[0]));hi=std::max(hi,int(v[0]));}
 int separation=std::max(1,(hi-lo)*3/2),left=-separation/2,right=separation-left;
 auto shift=[](auto& vertices,int dx){for(auto& v:vertices){int x=int(v[0])+dx;pmc_require(x>=-32768&&x<=32767,"PMC pair: position overflow");v[0]=int16_t(x);}};
 shift(a.vertices,left);shift(b.vertices,right);
 a.previewReference=bind.vertices;auto other=bind.vertices;shift(a.previewReference,left);shift(other,right);
 a.previewReference.insert(a.previewReference.end(),other.begin(),other.end());
 const auto vertexBase=a.vertices.size(),groupBase=a.groups.size();
 a.vertices.insert(a.vertices.end(),b.vertices.begin(),b.vertices.end());
 for(auto g:b.groups){g.first+=vertexBase;a.groups.push_back(g);}
 for(auto f:b.faces){f.group+=unsigned(groupBase);for(unsigned i=0;i<f.count;++i)f.index[i]+=unsigned(vertexBase);a.faces.push_back(f);}
 return a;
}
struct PmcClassification {PmcCategory category=PmcCategory::Unknown;const char* evidence="unclassified";};
inline PmcClassification classifyPmc(const std::string& bank,const PmcEntry& e,const PmcMetadataTable& metadata={},const PmcRosterRoles& roles={}){
 if(!e.valid)return {};
 const auto s=pmcBankStem(bank),l=obj_lower(e.label);
 auto prefix=[&](std::string_view p){return l.starts_with(p);};
 auto oneOf=[&](std::initializer_list<std::string_view> names){return std::find(names.begin(),names.end(),l)!=names.end();};
 if(s=="fluff")return {PmcCategory::Idle,"front-end loader + roster observation"};
 if(!e.hasId)return {};
 auto role=roles.find(s);
 if(role!=roles.end()&&role->second.finisher==int(e.id))return {PmcCategory::Finisher,"native PCH assigned finisher"};
 if(role!=roles.end()&&std::find(role->second.taunts.begin(),role->second.taunts.end(),int(e.id))!=role->second.taunts.end())return {PmcCategory::Taunt,"native PCH assigned taunt"};
 if(e.id<metadata.size()&&metadata[e.id].actionClass==18)return {PmcCategory::Taunt,"native PCH action class 18"};
 if(e.id<metadata.size()&&metadata[e.id].responseRole)return {PmcCategory::Reaction,"native PCH response flag"};
 // Signature assignment not yet verified: do not guess from names.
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
inline std::vector<size_t> pmcFilteredEntries(const std::string& bank,const PmcDirectory& d,PmcCategory c,const PmcMetadataTable& metadata={},const PmcRosterRoles& roles={}){
 std::vector<size_t> rows;
 for(size_t i=0;i<d.entries.size();++i)if(c==PmcCategory::All||classifyPmc(bank,d.entries[i],metadata,roles).category==c)rows.push_back(i);
 return rows;
}
}
