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
 int transitionA=-1, transitionB=-1; // signed ability selectors; either == 6 also gates linked holds
 int abilityMultiplier=-1; // raw unsigned halfword +12; native uses signed 16-bit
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
  m.transitionA=p[q+10];m.transitionB=p[q+11];m.abilityMultiplier=pmc_u16(p,q+12);
  constexpr std::array<size_t,5> fields{14,16,18,20,26};
  for(size_t j=0;j<fields.size();++j){
   int id=pmc_s16(p,q+fields[j]);if(id>=0&&size_t(id)<n&&size_t(id)!=i)m.responses[j]=id;
  }
 }
 return out;
}
inline std::string pmcBankStem(std::string bank){
 bank=obj_lower(std::move(bank));if(bank.ends_with(".pmc"))bank.resize(bank.size()-4);return bank;
}
inline std::string pmcBankAssociation(const std::string& bank){
 const auto s=pmcBankStem(bank);
 if(s=="ba_pw"||s=="lm_pw"||s=="sr_pw")return "not in retail wrestler loader table";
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
// July prototype PCH uses 564 native IDs. Three legacy banks are
// byte-identical to retail and are not proven to use the active ID namespace.
inline bool pmcPrototypeGameplayBank(const std::string& bank){
 auto a=pmcBankAssociation(bank);
 return a=="retail wrestler bank"||a=="shared gameplay"||a=="weapons"||a=="reversal bank (name)";
}
inline bool pmcLegacyBank(const std::string& bank){
 auto s=pmcBankStem(bank);return s=="ba_pw"||s=="lm_pw"||s=="sr_pw";
}
inline bool pmcAlternateBank(const std::string& bank){
 auto s=pmcBankStem(bank);return s=="anim01"||s=="animfe";
}
inline PmcDirectory inspectPmcBank(std::span<const uint8_t> bytes,const std::string& bank,const PmcProfile& profile){
 // Native loader limits are not the same as a structural record ID limit.
 // The three unused legacy banks have four well-formed IDs 571..573.
 auto limit=pmcLegacyBank(bank)?574u:(profile.prototype&&pmcPrototypeGameplayBank(bank)?564u:570u);
 return inspectPmc(bytes,limit);
}
inline const PmcMetadataTable& pmcMetadataForBank(const std::string& bank,const PmcMetadataTable& metadata,bool prototype){
 static const PmcMetadataTable empty;
 return pmcLegacyBank(bank)||pmcAlternateBank(bank)||(prototype&&(!pmcPrototypeGameplayBank(bank)||metadata.size()!=564))?empty:metadata;
}
// Translate retail semantic-rule IDs, NOT displayed IDs or native responses.
// The six inserted retail slots are 68..73; the observed payload matches
// are unchanged through 67 and shifted by +6 from prototype 68 onwards.
inline std::optional<unsigned> pmcNativeRuleId(unsigned retailId,const PmcMetadataTable& m){
 if(m.size()!=564)return retailId;
 if(retailId<68)return retailId;
 if(retailId<74)return {};
 return retailId-6;
}
// Native selector joins model names to PCH bank codes. A verified alias
// wins over filename inference; only known retail banks may be suggested.
inline std::string pmcModelBank(std::string model,const std::map<std::string,std::string>& native={}){
 model=obj_lower(std::move(model));
 if(auto it=native.find(model);it!=native.end())return it->second;
 if(model.size()!=10||!model.ends_with("_psx.p3o"))return {};
 auto code=model.substr(0,2);
 if(code=="bg")code="go";
 if(code=="sr")code="sy";
 auto bank=code+"_pw.pmc";
 return pmcBankAssociation(bank)=="retail wrestler bank"?bank:std::string{};
}
// Native CAW preset title key is distinct from the gameplay animation ID.
// Read the original GAME.OVR dispatch table from the mounted revision.
// The executable relocates the last metadata +4 pointer, skips its NUL-terminated
// string, then copies 88 bytes into the native reversal table (four rows, 11 IDs).
using PmcReversalTable=std::array<std::array<int,11>,4>;
inline PmcReversalTable inspectPmcReversalTable(std::span<const uint8_t> p){
 auto m=inspectPmcMetadata(p);
 pmc_require(m.size()==564||m.size()==570,"PMC reversal: unknown namespace");
 size_t pos=12+pmc_u32(p,4)*508;pos+=4+pmc_u32(p,pos);pos+=4;
 const size_t end=pos+m.size()*28, payload=end+4, extent=pmc_u32(p,end);
 pmc_require(extent<=p.size()-payload,"PMC reversal: payload bounds");
 const size_t offset=pmc_u32(p,end-24);
 pmc_require(offset<extent,"PMC reversal: last string pointer");
 size_t start=payload+offset;
 while(start<payload+extent&&p[start])++start;
 pmc_require(start<payload+extent&&payload+extent-start-1>=88,"PMC reversal: table bounds");
 ++start;PmcReversalTable result{};
 for(size_t set=0;set<4;++set)for(size_t slot=0;slot<11;++slot){
  int id=pmc_s16(p,start+2*(set*11+slot));
  pmc_require(set<2?id==-1:(id>=0&&size_t(id)<m.size()&&!m[id].responseRole),"PMC reversal: invalid table ID");
  result[set][slot]=id;
 }
 return result;
}
struct PmcContextRules {
 std::array<uint32_t,11> masks{};
 std::array<std::array<uint8_t,11>,21> route{};
 bool prototype=false;
 bool controllerOverlayVerified=false, controllerPadVerified=false;
 bool loadingRoutesVerified=false, targetCycleVerified=false, runLatchVerified=false, runningPathVerified=false, reversalOverlayVerified=false, reversalExeVerified=false;
 bool holdPathVerified=false, escapePathVerified=false, ropePathVerified=false;
 bool abilityOverlayVerified=false, abilityExeVerified=false, abilityFluffVerified=false, interruptVerified=false, pinTransitionVerified=false;
 std::optional<PmcReversalTable> reversalTable;
 std::array<int8_t,20> reversalColumns{};
 std::array<uint8_t,11> fallback1{}, fallback2{};
 bool controllerVerified() const {return controllerOverlayVerified&&controllerPadVerified;}
};
inline PmcContextRules inspectPmcContextRules(std::span<const uint8_t> game,bool prototype){
 const size_t base=prototype?0x800b4260:0x800b08e0;
 const size_t table=prototype?0x800dbec8:0x800d863c;
 auto word=[&](size_t addr){pmc_require(addr>=base&&addr-base+4<=game.size(),"PMC context overlay address");return pmc_u32(game,addr-base);};
 pmc_require(table-base+44+231<=game.size(),"PMC context table truncated");
 // LUI and signed ADDIU resolve the table in initialized overlay data.
 pmc_require(word(prototype?0x800c2394:0x800bf5c0)==0x3c02800e&&
  word(prototype?0x800c2398:0x800bf5c4)==(prototype?0x2444bec8u:0x2444863cu)&&
  word(prototype?0x800c2424:0x800bf64c)==(prototype?0x2447bef4u:0x24478668u)&&
  word(prototype?0x800c2448:0x800bf670)==0x90430000&&
  word(prototype?0x800bf7d8:0x800bc838)==0x94720028&&
  word(prototype?0x800bf530:0x800bc580)==0x2462fffe&&
  word(prototype?0x800bf564:0x800bc5bc)==0x24060280&&
  word(prototype?0x800bf5a8:0x800bc61c)==(prototype?0x240601e0u:0x24060140u)&&
  word(prototype?0x800bf6d8:0x800bf354)==0x30420010,
  "PMC context overlay anchors not matched");
 PmcContextRules out;out.prototype=prototype;
 const size_t ab=prototype?0x800bec68:0x800bbba8;
 out.abilityOverlayVerified=word(ab+0x14)==0x9082000a&&word(ab+0x2c)==0x9082000b&&
  word(ab+0x44)==0x9487000c&&word(ab+0x84)==0x90630010&&word(ab+0x88)==0x90820010&&
  word(ab+0x9c)==0x00620018&&word(ab+0xb4)==0xa50500e6;
 const size_t hit=prototype?0x800c01e8:0x800bd304;
 out.interruptVerified=word(hit)==0x908200aa&&word(hit+0xc)==0x24020013&&word(hit+0x28)==0xa2220099&&
  word(hit+0x30)==0xa46200cc&&word(hit+0x44)==0xa04000f2&&
  word(prototype?0x800c0238:0x800bd354)==0xa04000f2;
 const size_t split=prototype?0x800c0168:0x800bd260, kick=prototype?0x800ca2d0:0x800c7e94;
 out.pinTransitionVerified=word(split+8)==0x908300b2&&word(split+0x14)==0x24050040&&
  word(split+0x18)==0x2405003f&&word(split+0x1c)==0x24060001&&
  word(kick)==0x8e04018c&&word(kick+0xc)==0x24020044&&word(kick+0x34)==0x908200a3&&
  word(kick+0x44)==0x2405003a&&word(kick+0x50)==0x24070003;

 for(size_t i=0;i<out.masks.size();++i)out.masks[i]=word(table+4*i);
 for(size_t r=0;r<out.route.size();++r)for(size_t c=0;c<out.masks.size();++c)
  out.route[r][c]=game[table-base+44+11*r+c];
 // Match the state-dispatch and selector anchors separately from the older routing table.
 const size_t jump=prototype?0x800b447c:0x800b0b38;
 out.controllerOverlayVerified=
  word(jump+4*21)==(prototype?0x800cb9b8u:0x800c981cu)&&
  word(jump+4*22)==word(jump+4*21)&&word(jump+4*23)==word(jump+4*21)&&
  word(jump+4*26)==(prototype?0x800cbce0u:0x800c9b2cu)&&
  word(jump+4*30)==(prototype?0x800c9654u:0x800c7048u)&&
  word(jump+4*37)==(prototype?0x800cb45cu:0x800c915cu)&&
  word(jump+4*38)==(prototype?0x800cb754u:0x800c9514u)&&
  word(jump+4*50)==(prototype?0x800cadfcu:0x800c8ae4u)&&
  word(jump+4*68)==(prototype?0x800cb144u:0x800c8e40u)&&
  word(jump+4*70)==(prototype?0x800cb32cu:0x800c9000u)&&
  word(prototype?0x800be8d0:0x800bb810)==0x30820040&&
  word(prototype?0x800be8e4:0x800bb824)==0x30820020&&
  word(prototype?0x800be944:0x800bb884)==0x2405001a&&
  word(prototype?0x800c1ee8:0x800bf0b8)==0x92040058&&
  word(prototype?0x800c1ef4:0x800bf0c4)==0x24020005&&
  word(prototype?0x800c1efc:0x800bf0cc)==0x24020006&&
  word(prototype?0x800c2508:0x800bf750)==0x2402001e;
 // Separate revision-specific hold, escape and geometry anchors.
 auto match=[&](size_t retail,size_t july,uint32_t rv,uint32_t pv){return word(prototype?july:retail)==(prototype?pv:rv);};
 out.holdPathVerified=
  match(0x800bd630,0x800c0538,0x8062000a,0x8062000a)&&
  match(0x800bd640,0x800c0548,0x8062000b,0x8062000b)&&
  match(0x800bd658,0x800c0560,0x24050013,0x24050013)&&
  match(0x800bd680,0x800c0588,0x24050014,0x24050014)&&
  word(jump+4*19)==(prototype?0x800cbea8u:0x800c9d14u)&&
  word(jump+4*20)==(prototype?0x800cbeb8u:0x800c9d24u)&&
  match(0x800ca08c,0x800cc204,0x2c42000a,0x2c42000a)&&
  match(0x800ca0ac,0x800cc224,0xa20200f2,0xa20200f2);
 out.escapePathVerified=
  match(0x800bd8bc,0x800c07c4,0x8ca20194,0x8ca20190)&&
  match(0x800bd8cc,0x800c07d4,0x306200f0,0x306200f0)&&
  match(0x800bd920,0x800c0828,0x8ca20100,0x8ca20100)&&
  match(0x800bd934,0x800c083c,0xaca30100,0xaca30100)&&
  match(0x800bd938,0x800c0840,0x2442fffe,0x2442fffe)&&
  match(0x800bd960,0x800c0868,0x2442fffe,0x2442fffe)&&
  match(0x800bd988,0x800c0890,0xaca00100,0xaca00100)&&
  match(0x800c52bc,0x800c7ae4,0x0c02f625,0x0c0301e7)&&
  match(0x800c51e4,0x800c79e4,0x24420078,0x24420078)&&
  match(0x800c5310,0x800c7b38,0x344260b7,0x344260b7)&&
  match(0x800c53cc,0x800c7bf4,0x28420041,0x28420046)&&
  match(0x800ca068,0x800cc1e0,0x0c02f625,0x0c0301e7);
 out.ropePathVerified=
  match(0x800c9f48,0x800cc0cc,0x0c03158d,0x0c031f97)&&
  match(0x800c5638,0x800c7e60,0x9042c480,0x9042fe90)&&
  match(0x800c5780,0x800c7f98,0x24050090,0x24050008)&&
  match(0x800c5788,0x800c7fa0,0x0c02f699,0x0c03025b)&&
  match(0x800c57a4,0x800c7fec,0xa20000f2,0xa20000f2);
 const size_t fallback=prototype?0x800dbfdc:0x800d8750;
 pmc_require(fallback-base+23<=game.size(),"PMC fallback table truncated");
 constexpr std::array<uint8_t,11> first{4,1,1,2,4,4,5,7,7,8,10},second{4,1,1,1,4,4,4,7,7,7,10};
 for(size_t i=0;i<11;++i){out.fallback1[i]=game[fallback-base+i];out.fallback2[i]=game[fallback-base+12+i];}
 out.loadingRoutesVerified=out.fallback1==first&&out.fallback2==second&&
  word(prototype?0x800c245c:0x800bf684)==(prototype?0x2442bfdcu:0x24428750u)&&
  word(prototype?0x800c2494:0x800bf6cc)==(prototype?0x2442bfe8u:0x2442875cu)&&
  word(prototype?0x800c2448:0x800bf670)==0x90430000&&
  word(prototype?0x800c248c:0x800bf6bc)==0xa62300e8&&
  word(prototype?0x800c24c4:0x800bf6bc)==0xa62300e8;
 out.targetCycleVerified=
  word(prototype?0x800c1344:0x800be48c)==0x30420400&&
  word(prototype?0x800c1360:0x800be4a8)==0xa062000e&&
  word(prototype?0x800c1430:0x800be578)==0xae02017c&&
  word(prototype?0x800c1440:0x800be588)==0xae030184&&
  word(prototype?0x800c1444:0x800be58c)==0xa060000e;
 out.runLatchVerified=
  word(prototype?0x800c20b4:0x800bf2b4)==0x30420200&&
  word(prototype?0x800c20e0:0x800bf2e0)==0xa062000d&&
  word(prototype?0x800c20e8:0x800bf2e8)==0x24020006&&
  word(prototype?0x800c20f4:0x800bf2f4)==0xa040000d;
 out.runningPathVerified=
  word(jump+4*6)==(prototype?0x800c900cu:0x800c69b8u)&&
  word(jump+4*73)==(prototype?0x800cc258u:0x800ca0e0u)&&
  word(prototype?0x800c78ac:0x800c50ac)==0x32220200&&
  word(prototype?0x800c78b4:0x800c50b4)==0x322200f0&&
  word(prototype?0x800c78c8:0x800c50c8)==0x30420200&&
  word(prototype?0x800c78e4:0x800c50e4)==0xa2020083&&
  word(prototype?0x800c78e8:0x800c50e8)==(prototype?0x0c03099du:0x0c02fe36u)&&
  word(prototype?0x800c1db4:0x800bef78)==0x00431024&&
  word(prototype?0x800c1dd0:0x800bef94)==0x24020003&&
  word(prototype?0x800c75dc:0x800c4ddc)==(prototype?0x24050053u:0x24050059u)&&
  word(prototype?0x800cc270:0x800ca10c)==(prototype?0x24050051u:0x24050057u)&&
  word(prototype?0x800cc278:0x800ca114)==(prototype?0x0c0314fbu:0x0c030a84u)&&
  word(prototype?0x800cc31c:0x800ca1dc)==0x24050006&&
  word(prototype?0x800bac0c:0x800b7874)==0x24050049&&
  out.route[3]==std::array<uint8_t,11>{1,13,13,1,13,13,1,13,13,1,1};
 const size_t revMap=prototype?0x800dbeb0:0x800d8624;
 constexpr std::array<int8_t,20> knownRev{-1,2,0,1,-1,6,5,-1,3,-1,-1,7,-1,-1,-1,8,-1,-1,-1,-1};
 for(size_t i=0;i<20;++i)out.reversalColumns[i]=int8_t(game[revMap-base+i]);
 out.reversalOverlayVerified=out.reversalColumns==knownRev&&
  word(prototype?0x800be1e8:0x800bb074)==0x90440023&&
  word(prototype?0x800be20c:0x800bb098)==0x84620000&&
  word(prototype?0x800be24c:0x800bb0d8)==(prototype?0x0c0314fbu:0x0c030a84u)&&
  word(prototype?0x800be48c:0x800bb390)==0x325200f0&&
  word(prototype?0x800be4a8:0x800bb3ac)==0x307400f0&&
  word(prototype?0x800be518:0x800bb41c)==0x12540003u&&
  word(prototype?0x800b9afc:0x800b6704)==(prototype?0xa0620023u:0xa0530023u)&&
  word(prototype?0x800b9ae8:0x800b66f0)==0x28420004;
 return out;
}
inline bool pmcVerifyReversalExecutable(std::span<const uint8_t> exe,bool proto){
 if(exe.size()<2048||std::string_view(reinterpret_cast<const char*>(exe.data()),8)!="PS-X EXE")return false;
 if(pmc_u32(exe,0x18)!=0x80010000||pmc_u32(exe,0x1c)>exe.size()-2048)return false;
 auto word=[&](size_t a){return a>=0x80010000&&a-0x80010000+4<=pmc_u32(exe,0x1c)?pmc_u32(exe,2048+a-0x80010000):0u;};
 auto matches=[&](size_t offset,std::string_view name){return exe.size()>offset+name.size()&&std::string_view(reinterpret_cast<const char*>(exe.data()+offset),name.size())==name&&exe[offset+name.size()]==0;};
 return matches(0x850,"rev3_pw.pmc")&&matches(0x85c,"rev1_pw.pmc")&&
  word(proto?0x80015184:0x80014028)==0x24020004&&
  word(proto?0x80015198:0x8001403c)==0x24840050&&
  word(proto?0x800151a0:0x80014044)==0x2484005c&&
  word(proto?0x800151a4:0x80014048)==(proto?0x0c015c28u:0x0c015028u)&&
  word(proto?0x80022468:0x800211a8)==(proto?0x2463aad8u:0x24637cf8u)&&
  word(proto?0x8002246c:0x800211ac)==0x24420001&&
  word(proto?0x80022480:0x800211c0)==0x24820050&&
  word(proto?0x80022504:0x80021244)==0x88880003;
}
inline constexpr std::array<const char*,9> pmcAbilityNames{"Strength","Impact","Speed","Quickness","Mat Ability","Aerial","Submission","Brawling","Dirtiness"};
inline bool pmcVerifyAbilityExecutable(std::span<const uint8_t> exe,bool proto){
 if(exe.size()<2048||std::string_view(reinterpret_cast<const char*>(exe.data()),8)!="PS-X EXE"||pmc_u32(exe,0x18)!=0x80010000||pmc_u32(exe,0x1c)>exe.size()-2048)return false;
 auto w=[&](size_t a){return a>=0x80010000&&a-0x80010000+4<=pmc_u32(exe,0x1c)?pmc_u32(exe,2048+a-0x80010000):0u;};
 const size_t init=proto?0x80024754:0x800234f0, map=proto?0x80024134:0x80022eb4, budget=proto?0x80027b68:0x80024100;
 constexpr std::array<size_t,9> stores{0x10,0x20,0x30,0x44,0x58,0x68,0x78,0x8c,0xa0};
 for(size_t i=0;i<stores.size();++i)if(w(map+stores[i])!=(0xa2220010u+i))return false;
 return w(init)==0x24020037&&w(init+8)==0xa2020037&&w(budget+8)==0x8c6200b8&&
  w(budget+0x40)==0x8c6300d8&&w(budget+0x5c)==0x00821023;
}
inline bool pmcVerifyAbilityFluff(std::span<const uint8_t> p,bool proto){
 const size_t base=proto?0x800b4260:0x800b08e0, table=proto?0x800e5e8c:0x800e7608;
 constexpr std::array<size_t,9> order{0,1,2,3,5,4,6,7,8};
 if(p.size()<table-base+9*48)return false;
 for(size_t row=0;row<9;++row){
  size_t q=table-base+row*48, id=order[row];auto ptr=pmc_u32(p,q+16);
  if(pmc_u16(p,q+14)!=46+id||ptr<base||ptr-base>=p.size())return false;
  auto name=std::string(pmcAbilityNames[id]);for(auto& c:name)if(c>='a'&&c<='z')c-=32;
  if(name.size()>=p.size()-(ptr-base)||!std::equal(name.begin(),name.end(),p.begin()+ptr-base)||p[ptr-base+name.size()]!=0)return false;
 }
 return true;
}
inline int pmcAbilityIndex(int raw,int fallback){return raw>=128&&raw<=255?fallback:raw;}
inline bool pmcVerifyDefaultController(std::span<const uint8_t> exe,bool proto){
 if(exe.size()<2048||std::string_view(reinterpret_cast<const char*>(exe.data()),8)!="PS-X EXE")return false;
 const auto load=pmc_u32(exe,0x18),extent=pmc_u32(exe,0x1c);
 if(load!=0x80010000||extent>exe.size()-2048)return false;
 auto word=[&](size_t a){return a>=load&&a-load+4<=extent?pmc_u32(exe,2048+a-load):0u;};
 constexpr std::array<unsigned,13> slots{9,7,8,6,1,0,2,4,5,3,10,12,13};
 constexpr std::array<unsigned,13> masks{0x200,0x800,0x100,0x400,0x2000,0x1000,4,8,1,2,0x40,0x80,0x10};
 const size_t start=proto?0x800163b4:0x80014e04,query=proto?0x8003f154:0x8003b834;
 for(size_t i=0;i<slots.size();++i){size_t a=start+32*i;
  if(word(a)!=(0x0c000000u|((query>>2)&0x3ffffff))||word(i==0&&!proto?a-12:a+4)!=(i==5?0x00002821u:0x24050000u|slots[i])||word(a+24)!=(0x34420000u|masks[i]))return false;
 }
 if(word(start+32*13+4)!=0x2405000bu||word(start+32*13+24)!=0x34420020u)return false;
 const size_t map=proto?0x80092738:0x8008e338;
 constexpr std::array<unsigned,16> raw{1,8,16,32,64,128,256,512,1024,2048,4096,8192,16384,32768,0,0};
 for(size_t i=0;i<raw.size();++i)if(word(map+4*i)!=raw[i])return false;
 return true;
}
inline constexpr std::array<const char*,11> pmcDefaultActionNames{"Square","Triangle","Triangle + effective direction 0x04","Triangle + effective direction 0x08","Circle","Circle + effective direction 0x04","Circle + effective direction 0x08","X","X + effective direction 0x04","X + effective direction 0x08","R2"};
inline const char* pmcControllerContextName(size_t c){
 switch(c){case 0:return "context 0 (default standing table)";case 1:return "context 1 (equipped-finisher/grapple table)";case 3:return "context 3 (running face-attack path)";case 5:return "context 5 (opponent prone / SPLAT_F)";case 6:return "context 6 (opponent supine / SPLAT_B)";case 8:return "context 8 (opponent against turnbuckle)";case 13:return "context 13 (opponent state 51 / elevated corner)";default:return "context semantics unresolved";}
}
// Resolves only the initialized table and two fallback passes, not earlier or later gameplay gates.
struct PmcLoadingRoute {size_t column;unsigned state;};
inline std::optional<PmcLoadingRoute> pmcLoadingRoute(const PmcContextRules& r,size_t ctx,size_t input){
 if(!r.controllerVerified()||!r.loadingRoutesVerified||ctx>=r.route.size()||input>=11)return {};
 for(size_t c:{input,size_t(r.fallback1[input]),size_t(r.fallback2[input])})
  if(c<11&&r.route[ctx][c]!=1)return PmcLoadingRoute{c,r.route[ctx][c]};
 return {};
}
inline const char* pmcLoadingMoveName(size_t ctx,size_t input){
 if(input>=10)return nullptr;
 constexpr const char* standing[]{"Initiate grapple","Special punch/kick 1","Special punch/kick 2","Special punch/kick 2","Quick punch","Power punch","Power punch","Quick kick","Power kick","Power kick"};
 constexpr const char* grapple[]{"Finisher (separate gate)","Grapple move 1","Grapple move 2","Grapple move 3","Grapple move 4","Grapple move 5","Grapple move 6","Grapple move 7","Grapple move 8","Grapple move 9"};
 constexpr const char* ground[]{"Pick up opponent","Ground move 1","Ground move 2","Ground move 2","Roll opponent over","Roll opponent over","Roll opponent over","Ground move 3","Ground move 4","Ground move 4"};
 constexpr const char* corner[]{"Lift to turnbuckle","Corner attack 1","Corner attack 1","Corner attack 1","Corner attack 2","Corner attack 2","Corner attack 2","Corner attack 3","Corner attack 3","Corner attack 3"};
 switch(ctx){case 0:return standing[input];case 1:return grapple[input];case 5:case 6:return ground[input];case 8:return corner[input];default:return nullptr;}
}
inline constexpr size_t pmcContextRows=14, pmcMoveColumns=10;
inline constexpr size_t pmcContextMoveOffset(size_t context,size_t action){return 0x28+22*context+2*action;}
struct PmcRosterRole {
 int finisher=-1;
 std::array<int,2> taunts{-1,-1};
 unsigned titleKey{};
 size_t rosterIndex{};
 // Aligned raw halfwords in the observed contextual slot region.
 // Their individual input/context semantics are not yet established.
 std::vector<std::pair<size_t,int>> contextualFields;
 // GAME.OVR taunt selector scans 14 halfwords at +0x3c + 22*i.
 std::array<int,14> contextualTaunts=[] {std::array<int,14> a{};a.fill(-1);return a;}();
 // GAME.OVR fallback: +0x28 + 22*actor.context + 2*actor.actionIndex.
 // Index names / complete selection rules remain context-dependent.
 std::array<std::array<int,pmcMoveColumns>,pmcContextRows> contextualMoves=[] {
  std::array<std::array<int,pmcMoveColumns>,pmcContextRows> a{};for(auto& row:a)row.fill(-1);return a;
 }();
 int finisherContext=-1;
 int reversalSet=-1;
 std::array<int,9> abilities{-1,-1,-1,-1,-1,-1,-1,-1,-1};

};
inline std::optional<int> pmcAbilityTotal(const PmcRosterRole& r){
 int n=0;for(auto a:r.abilities){if(a<0||a>255)return {};n+=a;}return n;
}
inline std::optional<int> pmcAbilityBase(const PmcRosterRole& r,const PmcMetadata& m){
 int a=pmcAbilityIndex(m.transitionA,4),b=pmcAbilityIndex(m.transitionB,0);
 if(a<0||a>=9||b<0||b>=9||m.abilityMultiplier<0||m.abilityMultiplier>65535||!pmcAbilityTotal(r))return {};
 return int(int16_t((r.abilities[a]+r.abilities[b])*int(int16_t(m.abilityMultiplier))));
}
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
  PmcRosterRole r;r.finisher=pmc_s16(p,q+0x1ec);r.taunts={pmc_s16(p,q+0x1e8),pmc_s16(p,q+0x1ea)};r.titleKey=pmc_u16(p,q+0x1f2);r.rosterIndex=i;r.finisherContext=p[q+0x1ee];r.reversalSet=p[q+0x23];
  for(size_t j=0;j<9;++j)r.abilities[j]=p[q+0x10+j];
  for(size_t ctx=0;ctx<pmcContextRows;++ctx)for(size_t action=0;action<pmcMoveColumns;++action)
   r.contextualMoves[ctx][action]=pmc_s16(p,q+pmcContextMoveOffset(ctx,action));
  for(size_t off=0x98;off<=0x112;off+=2)r.contextualFields.emplace_back(off,pmc_s16(p,q+off));
  for(size_t slot=0;slot<r.contextualTaunts.size();++slot)r.contextualTaunts[slot]=pmc_s16(p,q+0x3c+22*slot);
  out.emplace(code+"_pw",std::move(r));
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
// stats.psx uses 112 LE offsets, interleaved hometown / advertised finisher.
using PmcRosterTitles=std::map<std::string,std::string>;
inline PmcRosterTitles inspectPmcRosterTitles(std::span<const uint8_t> p,const PmcRosterRoles& roles){
 constexpr size_t count=112,header=4+count*4;
 pmc_require(p.size()>=header&&pmc_u32(p,0)==count&&pmc_u32(p,4)==header,"PMC stats: invalid retail header");
 // Verified USA roster/PCH order; do not join reordered or partial character tables.
 constexpr std::array<std::string_view,56> codes{"mg","aw","aa","bb","bw","bl","bd","be","bt","bh","mb","cg","cb","cj","ch","dm","dp","di","dd","eg","eb","em","go","hh","ho","jh","jg","ka","kz","kk","kn","bk","ko","lp","lx","ll","lj","ns","pi","ps","mm","ra","rm","rf","rs","sa","sh","sn","ss","sg","so","sm","sy","ws","st","wr"};
 pmc_require(roles.size()==codes.size(),"PMC stats: missing retail roster");
 PmcRosterTitles out;
 for(size_t i=0;i<count;++i){
  size_t start=pmc_u32(p,4+i*4),end=i+1<count?pmc_u32(p,8+i*4):p.size();
  pmc_require(start>=header&&start<end&&end<=p.size()&&end-start<=128&&p[end-1]==0,"PMC stats: invalid string range");
  pmc_require(end-start>1&&std::all_of(p.begin()+start,p.begin()+end-1,[](uint8_t c){return c>=32&&c<127;}),"PMC stats: invalid text");
  if(i%2==1){
   auto bank=std::string(codes[i/2])+"_pw";auto it=roles.find(bank);
   pmc_require(it!=roles.end()&&it->second.rosterIndex==i/2,"PMC stats: roster order mismatch");
   out.emplace(bank,std::string(p.begin()+start,p.begin()+end-1));
  }
 }
 return out;
}
inline std::string pmcRosterFinisherTitle(const std::string& bank,const PmcEntry& e,const PmcRosterRoles& roles,const PmcRosterTitles& titles){
 auto key=pmcBankStem(bank);auto it=roles.find(key);
 if(!e.valid||!e.hasId||it==roles.end()||it->second.finisher!=int(e.id))return {};
 auto title=titles.find(key);return title==titles.end()?std::string{}:title->second;
}
inline std::string pmcTitleComparison(const std::string& roster,const std::string& caw){
 if(roster.empty()||caw.empty())return "Title comparison unavailable";
 return roster==caw?"Titles match":"Titles differ (literal text)";
}
enum class PmcMoveType {All, Submission, Sleeper, Other, Unknown, Grapple, Punch, Kick, Strike, Running, GroundAttack, GroundGrapple, Aerial, Corner, Climb, Rope, Apron, Whip, Reversal, Weapon, Environment, CornerStrike, CornerGrapple, TopRopeAttack, TopRopeGrapple, RingEntryExit, NativeProne, NativeSupine, NativeCorner, NativeGrapple, NativeWeapon, NativeWhip, NativeStanding, NativeDocumentedFace, NativeRunning, NativeReversal, NativeHoldEntry, NativePin, NativePinTransition};
inline constexpr std::array<const char*,39> pmcMoveTypeNames{"All move types","Submission holds","Sleeper holds","Other known moves","Unclassified type","Grapples (WIP)","Punches (WIP)","Kicks (WIP)","Strikes (WIP)","Running moves (WIP)","Ground attacks (WIP)","Ground grapples (WIP)","Aerial moves (WIP)","Turnbuckle / corner (WIP)","Climbing (WIP)","Rope moves (WIP)","Apron interactions (WIP)","Irish whips (WIP)","Reversals / counters (WIP)","Weapon moves (WIP)","Environment / ring (WIP)","Corner strikes (WIP)","Corner grapples (WIP)","Top-rope attacks (WIP)","Top-rope grapples (WIP)","Ring entry / exit (WIP)","Native controls: prone grounded","Native controls: supine grounded","Native controls: corner","Native controls: context 1 / grapple","Native controls: weapon","Native controls: Irish whip","Native controls: standing face strikes","Native controls: documented face routes","Native controls: running and rebound","Native reversal-table records","Native linked-hold entry (attacker)","Native pin variants","Native pin escape / interruption clips"};
// Verified retail ID/label/class/response combinations; type names are
// interpretations of the animation family, not names for whole native classes.
inline PmcMoveType classifyPmcMoveType(const std::string& bank,const PmcEntry& e,const PmcMetadataTable& metadata){
 if(!e.valid||!e.hasId||pmcBankStem(bank)=="fluff"||e.id>=metadata.size())return PmcMoveType::Unknown;
 struct Family {unsigned attacker,victim;int cls;std::string_view a,b;PmcMoveType type;};
 constexpr auto sub=PmcMoveType::Submission,slp=PmcMoveType::Sleeper,other=PmcMoveType::Other;
 constexpr std::array<Family,13> families{{
  {323,322,9,"boscrab","boscrab",sub},{329,328,9,"cripfac","cripfac",sub},
  {335,336,9,"legloki","legloki",sub},{349,348,10,"boscrab","boscrab",sub},
  {361,362,10,"leglokf","leglokf",sub},{363,364,10,"leglokc","leglokc",sub},
  {365,366,10,"liontam","liontam",sub},{368,369,10,"legloks","legloks",sub},
  {418,419,14,"armbarb","armbarb",sub},{470,469,8,"slphold","slphold",slp},
  {499,500,6,"sleepr","sleepr_",slp},{450,449,8,"ddtinv","ddtinv_",other},
  {223,224,1,"mltdwn","mltdwn_",other}
 }};
 auto label=obj_lower(e.label);
 for(const auto& f:families){
  auto attacker=pmcNativeRuleId(f.attacker,metadata),victim=pmcNativeRuleId(f.victim,metadata);
  if(!attacker||!victim||*attacker>=metadata.size()||*victim>=metadata.size())continue;
  const auto& a=metadata[*attacker];const auto& b=metadata[*victim];
  if(a.actionClass!=f.cls||b.actionClass!=f.cls||a.responseRole||!b.responseRole||a.responses[0]!=int(*victim))continue;
  if((e.id==*attacker&&label==f.a)||(e.id==*victim&&label==f.b))return f.type;
 }
 return PmcMoveType::Unknown;
}
inline bool pmcMatchesMoveType(PmcMoveType type,PmcMoveType filter){
 return filter==PmcMoveType::All||filter==type||(filter==PmcMoveType::Submission&&type==PmcMoveType::Sleeper);
}
// Overlapping semantic tags; original verified submission classifier stays intact.
static_assert(pmcMoveTypeNames.size()<=64);
inline constexpr uint64_t pmcTypeBit(PmcMoveType t){return uint64_t(1)<<unsigned(t);}
inline uint32_t pmcMoveTypeMask(const std::string& bank,const PmcEntry& e,const PmcMetadataTable& m){
 auto primary=classifyPmcMoveType(bank,e,m);
 uint32_t mask=primary==PmcMoveType::Unknown?0:pmcTypeBit(primary);
 if(primary==PmcMoveType::Sleeper)mask|=pmcTypeBit(PmcMoveType::Submission);
 if(!e.valid||!e.hasId||e.id>=m.size()||pmcBankStem(bank)=="fluff")return pmcTypeBit(PmcMoveType::Unknown);
 struct Rule {unsigned id;std::string_view label;int cls;uint32_t tags;};
 static constexpr Rule rules[]={
#include "pmc_move_families.inc"
 };
 auto label=obj_lower(e.label);auto cls=m[e.id].actionClass;
 for(const auto& r:rules)if(pmcNativeRuleId(r.id,m)==e.id&&r.label==label&&r.cls==cls){
  auto tags=r.tags;
  if(cls==15&&pmcBankStem(bank)!="wpn_pw")tags&=~pmcTypeBit(PmcMoveType::Weapon);
  mask|=tags;
 }
 return mask?mask:pmcTypeBit(PmcMoveType::Unknown);
}
// Evidence-backed control joins, independent of the label-based move-family tags.
// Exact bank namespace, original metadata, and both executable/overlay anchors required.
struct PmcControlLink {unsigned retailId;std::string_view label;uint64_t tags;const char* detail;};
inline const PmcControlLink* pmcSharedControlLink(const std::string& bank,const PmcEntry& e,const PmcMetadataTable& m,const PmcContextRules* rules){
 if(!rules||!rules->controllerVerified()||m.size()!=(rules->prototype?564u:570u)||!e.valid||!e.hasId||e.id>=m.size())return nullptr;
 constexpr auto prone=pmcTypeBit(PmcMoveType::NativeProne),supine=pmcTypeBit(PmcMoveType::NativeSupine),corner=pmcTypeBit(PmcMoveType::NativeCorner),whip=pmcTypeBit(PmcMoveType::NativeWhip),weapon=pmcTypeBit(PmcMoveType::NativeWeapon);
 static constexpr PmcControlLink base[]{
  {55,"iriwhip",whip,"R1 state 30 attacker 57: PCH default response 55"},
  {57,"iriwhip",whip,"R1 conditional state 30: attacker"},
  {59,"laytosi",corner,"Square context 8 -> state 38: corner lift response"},
  {60,"laytosi",corner,"Square context 8 -> state 38: corner lift attacker"},
  {65,"pinhnch",supine,"L1 conditional state 68: pin variant"},
  {66,"pinlat",supine,"L1 conditional state 68: pin variant"},
  {84,"rolla",prone|supine,"Circle contexts 5/6 -> state 70: roll attacker"},
  {85,"rlovra",supine,"Circle state 70: response when victim state 59"},
  {86,"rlovrb",prone,"Circle state 70: response when victim state 58"},
  {107,"liftb_d",prone,"Square state 37: lift response, victim state 58"},
  {108,"liftb",prone,"Square state 37: lift attacker, victim state 58"},
  {109,"lifta_d",supine,"Square state 37: lift response, victim state 59"},
  {110,"lifta",supine,"Square state 37: lift attacker, victim state 59"}
 };
 static constexpr PmcControlLink weapons[]{
  {149,"batswng",weapon,"Circle -> state 22: one-handed side swing"},
  {150,"batdrop",weapon,"Square -> state 26: drop (ordinary branch)"},
  {155,"batheda",weapon,"Triangle -> state 21: one-handed overhead attack"},
  {156,"batstab",weapon,"X -> state 23: one-handed stab (conditional)"},
  {157,"chrswng",weapon,"Circle -> state 22: two-handed side swing"},
  {158,"chrdrop",weapon,"Square -> state 26: drop (ordinary branch)"},
  {163,"chrheda",weapon,"Triangle -> state 21: two-handed overhead attack"},
  {164,"chrstab",weapon,"X -> state 23: two-handed stab (conditional)"}
 };
 auto stem=pmcBankStem(bank);auto label=obj_lower(e.label);
 auto find=[&](const auto& list)->const PmcControlLink*{
  for(const auto& link:list)if(pmcNativeRuleId(link.retailId,m)==e.id&&link.label==label)return &link;
  return nullptr;
 };
 if(stem=="base_pw"&&m[e.id].actionClass==0){
  static constexpr PmcControlLink running[]{
   {87,"rprn",pmcTypeBit(PmcMoveType::NativeRunning),"Conditional state 73: rope/boundary rebound clip"},
   {89,"run_orp",pmcTypeBit(PmcMoveType::NativeRunning),"State 6: running helper clip request"}
  };
  if(rules->runningPathVerified)if(auto l=find(running))return l;
  return find(base);
 }
 if(stem=="wpn_pw"&&m[e.id].actionClass==15)return find(weapons);
 return nullptr;
}
inline bool pmcReversalVerified(const PmcContextRules* rules){
 return rules&&rules->controllerVerified()&&rules->reversalOverlayVerified&&rules->reversalExeVerified&&rules->reversalTable.has_value();
}
// Only qualified reversal banks, exact mounted PCH table IDs and role metadata.
// A table match in REV2 is archive evidence, not a claim of native loading.
inline std::vector<std::pair<size_t,size_t>> pmcReversalMatches(const std::string& bank,const PmcEntry& e,const PmcMetadataTable& m,const PmcContextRules* rules){
 std::vector<std::pair<size_t,size_t>> result;
 if(!pmcReversalVerified(rules)||m.size()!=(rules->prototype?564u:570u)||!e.valid||!e.hasId||e.id>=m.size()||pmcBankAssociation(bank)!="reversal bank (name)")return result;
 for(size_t set=2;set<4;++set)for(size_t slot=0;slot<11;++slot){
  const int id=(*rules->reversalTable)[set][slot];
  if(id<0||size_t(id)>=m.size()||m[id].responseRole)continue;
  if((!m[e.id].responseRole&&id==int(e.id))||(m[e.id].responseRole&&m[id].responses[0]==int(e.id)&&m[id].actionClass==m[e.id].actionClass))
   result.emplace_back(set,slot);
 }
 return result;
}
inline uint64_t pmcControlMask(const std::string& bank,const PmcEntry& e,const PmcMetadataTable& m,const PmcRosterRoles& roles,const PmcContextRules* rules){
 if(rules&&rules->controllerVerified()&&rules->pinTransitionVerified&&m.size()==(rules->prototype?564u:570u)&&e.valid&&e.hasId&&e.id<m.size()&&pmcBankStem(bank)=="base_pw"&&m[e.id].actionClass==0&&((e.id==58&&obj_lower(e.label)=="kikmajo")||((e.id==63||e.id==64)&&obj_lower(e.label)=="pinsplt")))return pmcTypeBit(PmcMoveType::NativePinTransition);
 if(auto l=pmcSharedControlLink(bank,e,m,rules)){
  auto tags=l->tags;
  if(rules->escapePathVerified&&pmcBankStem(bank)=="base_pw"&&(l->retailId==65||l->retailId==66))tags|=pmcTypeBit(PmcMoveType::NativePin);
  return tags;
 }
 if(!pmcReversalMatches(bank,e,m,rules).empty())return pmcTypeBit(PmcMoveType::NativeReversal);
 if(!rules||!rules->controllerVerified()||m.size()!=(rules->prototype?564u:570u)||!e.valid||!e.hasId||e.id>=m.size()||m[e.id].responseRole||pmcBankAssociation(bank)!="retail wrestler bank")return 0;
 auto it=roles.find(pmcBankStem(bank));if(it==roles.end())return 0;
 uint64_t tags=0;
 if(rules->holdPathVerified&&(m[e.id].transitionA==6||m[e.id].transitionB==6))tags|=pmcTypeBit(PmcMoveType::NativeHoldEntry);
 for(auto [ctx,tag]:std::array<std::pair<size_t,PmcMoveType>,5>{{{1,PmcMoveType::NativeGrapple},{5,PmcMoveType::NativeProne},{6,PmcMoveType::NativeSupine},{8,PmcMoveType::NativeCorner},{13,PmcMoveType::NativeCorner}}}){
  const auto& row=it->second.contextualMoves[ctx];
  if(std::find(row.begin(),row.end(),int(e.id))!=row.end())tags|=pmcTypeBit(tag);
 }
 // Additional narrow filters: only table-resolved state 13, not raw assigned slots.
 if(rules->loadingRoutesVerified)for(size_t ctx:{0u,1u,5u,6u,8u})for(size_t input=1;input<10;++input){
  auto route=pmcLoadingRoute(*rules,ctx,input);
  if(route&&route->state==13&&route->column<10&&it->second.contextualMoves[ctx][route->column]==int(e.id)){
   tags|=pmcTypeBit(PmcMoveType::NativeDocumentedFace);
   if(ctx==0)tags|=pmcTypeBit(PmcMoveType::NativeStanding);
  }
 }
 if(rules->runningPathVerified&&m[e.id].actionClass==5)
  for(size_t input=1;input<10;++input){
   auto route=pmcLoadingRoute(*rules,3,input);
   if(route&&route->state==13&&route->column<10&&it->second.contextualMoves[3][route->column]==int(e.id))
    tags|=pmcTypeBit(PmcMoveType::NativeRunning);
  }
 // Finisher context is an explicit native field, not the ordinary row.
 if(it->second.finisher==int(e.id)&&it->second.finisherContext==1)tags|=pmcTypeBit(PmcMoveType::NativeGrapple);
 return tags;
}
inline std::string pmcMoveTypeLabel(uint64_t mask){
 std::string result;
 for(size_t i=1;i<pmcMoveTypeNames.size();++i)if(mask&pmcTypeBit(PmcMoveType(i))){
  if(!result.empty())result+=", ";
  result+=pmcMoveTypeNames[i];
 }
 return result;
}
// Strict comparison: default response, same bank, unique ID on both sides,
// opponent-role flag. Durations are independent; no spatial alignment claim.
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
 int separation=std::max(1,(hi-lo)*3/2),left=-separation/2,right=separation+left;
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
 if(auto t=classifyPmcMoveType(bank,e,metadata);t==PmcMoveType::Submission||t==PmcMoveType::Sleeper||t==PmcMoveType::Other)return {PmcCategory::Move,"native response + PMC move-family candidate"};
 // New semantic labels remain candidates; do not override assigned roles or native response flags.
 const auto types=pmcMoveTypeMask(bank,e,metadata);
 if(e.id<metadata.size()&&metadata[e.id].actionClass>0&&metadata[e.id].actionClass!=17&&(types&(pmcTypeBit(PmcMoveType::Grapple)|pmcTypeBit(PmcMoveType::Strike)|pmcTypeBit(PmcMoveType::GroundAttack)|pmcTypeBit(PmcMoveType::Aerial)|pmcTypeBit(PmcMoveType::GroundGrapple))))
  return {PmcCategory::Move,"ID/label/class candidate"};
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
// Participant evidence describes metadata, not a proven gameplay actor count.
enum class PmcParticipants { All, NoPartner, DefaultPartner, ConditionalPartner, Response, Unknown };
inline constexpr std::array<const char*,6> pmcParticipantNames{
 "All participants","No recorded partner","Default opponent","Conditional opponent","Opponent response","Unknown"};
inline PmcParticipants classifyPmcParticipants(const std::string& bank,const PmcEntry& e,const PmcMetadataTable& m){
 if(!e.valid)return PmcParticipants::Unknown;
 if(pmcBankStem(bank)=="fluff")return e.hasId&&((e.id==0&&obj_lower(e.label)=="feidle1")||(e.id==1&&obj_lower(e.label)=="feidle2"))?PmcParticipants::NoPartner:PmcParticipants::Unknown;
 if(!e.hasId||e.id>=m.size()||m[e.id].actionClass<0)return PmcParticipants::Unknown;
 const auto& row=m[e.id];
 if(row.responseRole)return PmcParticipants::Response;
 auto valid=[&](int id){return id>=0&&size_t(id)<m.size()&&unsigned(id)!=e.id;};
 if(valid(row.responses[0]))return PmcParticipants::DefaultPartner;
 if(std::any_of(row.responses.begin()+1,row.responses.end(),valid))return PmcParticipants::ConditionalPartner;
 return PmcParticipants::NoPartner;
}
inline std::vector<size_t> pmcFilteredEntries(const std::string& bank,const PmcDirectory& d,PmcCategory c,const PmcMetadataTable& metadata={},const PmcRosterRoles& roles={},PmcMoveType type=PmcMoveType::All,PmcParticipants participants=PmcParticipants::All,const PmcContextRules* rules=nullptr){
 std::vector<size_t> rows;
 for(size_t i=0;i<d.entries.size();++i)if((c==PmcCategory::All||classifyPmc(bank,d.entries[i],metadata,roles).category==c)&&(type==PmcMoveType::All||((pmcMoveTypeMask(bank,d.entries[i],metadata)|pmcControlMask(bank,d.entries[i],metadata,roles,rules))&pmcTypeBit(type)))&&(participants==PmcParticipants::All||classifyPmcParticipants(bank,d.entries[i],metadata)==participants))rows.push_back(i);
 return rows;
}
}
