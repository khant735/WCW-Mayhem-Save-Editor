#include "pmc_catalog.hpp"
#include <iostream>
using namespace mayhem;
static void check(bool b){if(!b)throw std::runtime_error("PMC catalogue regression");}
static void put(std::vector<uint8_t>& b,size_t p,uint32_t v,unsigned n=4){for(unsigned i=0;i<n;++i)b.at(p+i)=uint8_t(v>>(i*8));}
int main(){try{
 bool invalidOverlay=false;try{(void)inspectPmcContextRules(std::vector<uint8_t>(64),false);}catch(const std::exception&){invalidOverlay=true;}check(invalidOverlay);
 PmcDirectory d;
 auto add=[&](unsigned id,std::string label,bool valid=true,bool numbered=true){
  PmcEntry e;e.id=id;e.label=label;e.valid=valid;e.hasId=numbered;d.entries.push_back(e);
 };
 add(379,"DBLXHND");add(286,"FRHDHIT");add(0,"AAAAAAA");add(0,"GPLBRKA");
 add(50,"IDLE_A");add(524,"GETSUM");add(0,"",true,false);add(10,"TAUNT",false);
 check(pmcFilteredEntries("BB_pw.pmc",d,PmcCategory::All).size()==8);
 check(pmcFilteredEntries("BB_pw.pmc",d,PmcCategory::Move)==std::vector<size_t>{0});
 check(pmcFilteredEntries("BB_pw.pmc",d,PmcCategory::Reaction)==std::vector<size_t>{1});
 check(pmcFilteredEntries("BB_pw.pmc",d,PmcCategory::General)==(std::vector<size_t>{2,3}));
 check(pmcFilteredEntries("BB_pw.pmc",d,PmcCategory::Taunt)==std::vector<size_t>{5});
 check(pmcFilteredEntries("BB_pw.pmc",d,PmcCategory::Unknown)==(std::vector<size_t>{6,7}));
 check(pmcFilteredEntries("fluff.pmc",d,PmcCategory::Idle).size()==7);
 check(pmcFilteredEntries("BB_pw.pmc",d,PmcCategory::Finisher).empty());
 check(pmcBankAssociation("BA_pw.pmc")==pmcBankAssociation("LM_pw.pmc")&&pmcBankAssociation("SR_pw.pmc")==pmcBankAssociation("LM_pw.pmc"));
 check(pmcBankAssociation("BB_pw.pmc")=="retail wrestler bank");
 check(pmcModelBank("BB_psx.p3o")=="bb_pw.pmc");
 check(pmcModelBank("BG_psx.p3o")=="go_pw.pmc");
 check(pmcModelBank("SR_psx.p3o")=="sy_pw.pmc");
 check(pmcModelBank("ST_psx.p3o")=="st_pw.pmc"&&pmcModelBank("WS_psx.p3o")=="ws_pw.pmc");
 check(pmcModelBank("BA_psx.p3o").empty()&&pmcModelBank("LM_psx.p3o").empty());
 check(pmcModelBank("WF_psx.p3o").empty()&&pmcModelBank("BB_psx.ptl").empty());
 check(pmcModelBank("XX_psx.p3o",{{"xx_psx.p3o","rm_pw.pmc"}})=="rm_pw.pmc");
 check(pmcModelBank("BB_psx.p3o",{{"bb_psx.p3o",""}}).empty());
 // Synthetic native PCH, including roster move roles and opponent flag.
 size_t block=12+508,table=block+12,base=table+2*28+4;
 std::vector<uint8_t> p(base+32);
 put(p,0,0x5248434b);put(p,4,1);put(p,8,508);put(p,block,4);put(p,block+8,2);
 put(p,12+0x3c,524,2);put(p,12+0x3c+22*13,0xffff,2);
 put(p,12+0x1e8,524,2);put(p,12+0x1ea,0xffff,2);
 put(p,12+0xc4,321,2);put(p,12+0xf0,321,2);
 put(p,12+0x1ec,379,2);p[12+0x1ee]=1;put(p,12+0x1f2,43,2);p[12+0x1f8]='B';p[12+0x1f9]='B';
 put(p,table+14,1,2);
 for(unsigned i:{16u,18u,20u,26u})put(p,table+i,0xffff,2);
 p[table+28+25]=1;
 auto meta=inspectPmcMetadata(p);check(meta.size()==2&&meta[0].responses[0]==1&&meta[0].responses[1]==-1&&meta[1].responseRole);
 auto roles=inspectPmcRosterRoles(p);check(roles.at("bb_pw").titleKey==43&&roles.at("bb_pw").finisher==379);
 check(roles.at("bb_pw").finisherContext==1&&roles.at("bb_pw").contextualMoves[7][1]==321&&roles.at("bb_pw").contextualMoves[9][1]==321);
 check(pmcContextMoveOffset(7,1)==0xc4&&pmcContextMoveOffset(9,1)==0xf0&&pmcContextMoveOffset(13,9)==0x158);
 check(roles.at("bb_pw").contextualTaunts[0]==524&&roles.at("bb_pw").contextualTaunts[13]==-1);
 check(roles.at("bb_pw").contextualFields.size()==62&&roles.at("bb_pw").contextualFields.at((0xc4-0x98)/2)==std::make_pair(size_t(0xc4),321)&&roles.at("bb_pw").contextualFields.at((0xf0-0x98)/2)==std::make_pair(size_t(0xf0),321));
 check(classifyPmc("BB_pw.pmc",d.entries[0],meta,roles).category==PmcCategory::Finisher);
 check(classifyPmc("XX_pw.pmc",d.entries[0],meta,roles).category==PmcCategory::Move);
 check(classifyPmc("fluff.pmc",d.entries[2],meta,roles).category==PmcCategory::Idle);
 check(pmcFilteredEntries("BB_pw.pmc",d,PmcCategory::Finisher,meta,roles)==std::vector<size_t>{0});
 PmcTitles titles{{43,"Test title"}};check(pmcFinisherTitle("BB_pw",d.entries[0],roles,titles)=="Test title");
 check(pmcFinisherTitle("XX_pw",d.entries[0],roles,titles).empty());
 // Source-independent synthetic roster order and bounded string table.
 PmcRosterRoles statsRoles;
 constexpr std::array<const char*,56> codes{"mg","aw","aa","bb","bw","bl","bd","be","bt","bh","mb","cg","cb","cj","ch","dm","dp","di","dd","eg","eb","em","go","hh","ho","jh","jg","ka","kz","kk","kn","bk","ko","lp","lx","ll","lj","ns","pi","ps","mm","ra","rm","rf","rs","sa","sh","sn","ss","sg","so","sm","sy","ws","st","wr"};
 std::vector<uint8_t> stats(452);put(stats,0,112);
 for(unsigned i=0;i<112;++i){
  put(stats,4+i*4,unsigned(stats.size()));
  std::string value=i%2?"Roster "+std::to_string(i/2):"Town";
  stats.insert(stats.end(),value.begin(),value.end());stats.push_back(0);
  if(i%2){PmcRosterRole role;role.rosterIndex=i/2;role.finisher=379;statsRoles.emplace(std::string(codes[i/2])+"_pw",role);}
 }
 auto rt=inspectPmcRosterTitles(stats,statsRoles);
 check(rt.size()==56&&rt.at("st_pw")=="Roster 54"&&rt.at("bb_pw")=="Roster 3");
 check(pmcRosterFinisherTitle("BB_pw.pmc",d.entries[0],statsRoles,rt)=="Roster 3");
 check(pmcRosterFinisherTitle("BB_pw.pmc",d.entries[1],statsRoles,rt).empty());
 check(pmcTitleComparison("same","same")=="Titles match"&&pmcTitleComparison("A","B")=="Titles differ (literal text)");
 check(pmcTitleComparison("A","")=="Title comparison unavailable");
 auto malformed=stats;put(malformed,8,451);bool badStats=false;try{inspectPmcRosterTitles(malformed,statsRoles);}catch(...){badStats=true;}check(badStats);
 statsRoles["st_pw"].rosterIndex=53;badStats=false;try{inspectPmcRosterTitles(stats,statsRoles);}catch(...){badStats=true;}check(badStats);
 PmcMetadataTable holdMeta(570);
 auto family=[&](int attacker,int victim,int cls){holdMeta[attacker].actionClass=holdMeta[victim].actionClass=cls;holdMeta[attacker].responses[0]=victim;holdMeta[victim].responseRole=true;};
 family(368,369,10);family(470,469,8);family(450,449,8);
 PmcDirectory holds;
 auto hold=[&](unsigned id,std::string label){PmcEntry e;e.valid=e.hasId=true;e.id=id;e.label=label;holds.entries.push_back(e);};
 hold(368,"LEGLOKS");hold(369,"LEGLOKS");hold(470,"SLPHOLD");hold(469,"SLPHOLD");hold(450,"DDTINV");hold(450,"FAKE");
 PmcRosterRoles holdRoles{{"st_pw",{368,{-1,-1},39,54}}};
 check(classifyPmc("st_pw",holds.entries[0],holdMeta,holdRoles).category==PmcCategory::Finisher);
 check(pmcFilteredEntries("st_pw",holds,PmcCategory::Finisher,holdMeta,holdRoles,PmcMoveType::Submission)==std::vector<size_t>{0});
 check(pmcFilteredEntries("st_pw",holds,PmcCategory::Reaction,holdMeta,holdRoles,PmcMoveType::Submission)==(std::vector<size_t>{1,3}));
 check(pmcFilteredEntries("st_pw",holds,PmcCategory::All,holdMeta,holdRoles,PmcMoveType::Sleeper)==(std::vector<size_t>{2,3}));
 check(pmcFilteredEntries("st_pw",holds,PmcCategory::All,holdMeta,holdRoles,PmcMoveType::Submission)==(std::vector<size_t>{0,1,2,3}));
 check(classifyPmcMoveType("st_pw",holds.entries[4],holdMeta)==PmcMoveType::Other);
 check(classifyPmcMoveType("st_pw",holds.entries[5],holdMeta)==PmcMoveType::Unknown);
 check(classifyPmcMoveType("fluff",holds.entries[0],holdMeta)==PmcMoveType::Unknown);
 // Prototype PCH IDs stay native while retail move-family rules translate.
 PmcMetadataTable protoMeta(564);
 protoMeta[362].actionClass=protoMeta[363].actionClass=10;
 protoMeta[362].responses[0]=363;protoMeta[363].responseRole=true;
 auto protoHold=holds.entries[0];protoHold.id=362;
 check(classifyPmcMoveType("st_pw",protoHold,protoMeta)==PmcMoveType::Submission);
 check(pmcMoveTypeMask("st_pw",protoHold,protoMeta)&pmcTypeBit(PmcMoveType::Submission));
 check(pmcNativeRuleId(67,protoMeta)==67&&!pmcNativeRuleId(68,protoMeta)&&!pmcNativeRuleId(73,protoMeta)&&pmcNativeRuleId(74,protoMeta)==68);
 check(pmcNativeRuleId(379,protoMeta)==373&&pmcNativeRuleId(379,holdMeta)==379);
 auto protoVictim=holds.entries[1];protoVictim.id=363;PmcDirectory protoDir;protoDir.entries={protoHold,protoVictim};
 check(pmcPairedRow(protoDir,0,protoMeta)==1);
 check(classifyPmcParticipants("st_pw",protoHold,protoMeta)==PmcParticipants::DefaultPartner);
 check(pmcMetadataForBank("ST_pw.pmc",protoMeta,true).size()==564);
 for(auto name:{"BA_pw.pmc","LM_pw.pmc","SR_pw.pmc","fluff.pmc","anim01.pmc"})check(pmcMetadataForBank(name,protoMeta,true).empty());
 check(pmcMetadataForBank("BA_pw.pmc",holdMeta,false).empty());
 check(pmcMetadataForBank("animfe.pmc",holdMeta,false).empty());
 check(pmcMetadataForBank("BB_pw.pmc",holdMeta,false).size()==570);
 check(pmcMetadataForBank("ST_pw.pmc",holdMeta,true).empty());
 // All three filters intersect; a same-ID alternate label cannot acquire a semantic tag.
 check(pmcFilteredEntries("st_pw",holds,PmcCategory::Finisher,holdMeta,holdRoles,PmcMoveType::Submission,PmcParticipants::DefaultPartner)==std::vector<size_t>{0});
 check(pmcFilteredEntries("st_pw",holds,PmcCategory::Finisher,holdMeta,holdRoles,PmcMoveType::Submission,PmcParticipants::Response).empty());
 check(pmcFilteredEntries("st_pw",holds,PmcCategory::Reaction,holdMeta,holdRoles,PmcMoveType::Sleeper,PmcParticipants::Response)==std::vector<size_t>{3});
 check(classifyPmcParticipants("st_pw",holds.entries[0],holdMeta)==PmcParticipants::DefaultPartner);
 check(classifyPmcParticipants("st_pw",holds.entries[1],holdMeta)==PmcParticipants::Response);
 PmcDirectory expanded;
 auto entry=[&](unsigned id,const char* name,int cls){PmcEntry e;e.valid=e.hasId=true;e.id=id;e.label=name;expanded.entries.push_back(e);holdMeta[id].actionClass=cls;};
 entry(395,"CLTHRUN",5);entry(480,"BAKDROP",6);entry(32,"CLMBUCK",0);
 entry(7,"APRCLIM",17);entry(55,"IRIWHIP",0);entry(557,"RUNSPOT",18);
 entry(319,"TBKMOON",12);entry(149,"BATSWNG",15);entry(385,"QCKPNCH",2);
 entry(89,"RUN_ORP",0);entry(80,"ENT2ROP",0);entry(413,"PUNREVA",14);
 entry(330,"ELBODRP",9);entry(513,"SUPRPLE",11);entry(395,"FAKE",5);
 auto has=[&](size_t row,PmcMoveType type,const std::string& bank="base_pw"){return bool(pmcMoveTypeMask(bank,expanded.entries[row],holdMeta)&pmcTypeBit(type));};
 check(has(0,PmcMoveType::Running)&&has(0,PmcMoveType::Strike)&&!has(0,PmcMoveType::Rope));
 check(has(1,PmcMoveType::Grapple)&&!has(1,PmcMoveType::Rope));
 check(has(2,PmcMoveType::Climb)&&has(2,PmcMoveType::Corner)&&has(2,PmcMoveType::Environment));
 check(has(3,PmcMoveType::Apron)&&has(3,PmcMoveType::Climb)&&has(4,PmcMoveType::Whip));
 check(has(5,PmcMoveType::Unknown)&&classifyPmc("base_pw",expanded.entries[5],holdMeta).category==PmcCategory::Taunt);
 check(has(6,PmcMoveType::TopRopeAttack)&&has(6,PmcMoveType::Aerial)&&has(6,PmcMoveType::Corner));
 check(has(7,PmcMoveType::Weapon,"wpn_pw")&&!has(7,PmcMoveType::Weapon));
 check(has(8,PmcMoveType::Punch)&&has(8,PmcMoveType::Strike));
 check(has(9,PmcMoveType::Running)&&has(9,PmcMoveType::Rope));
 check(has(10,PmcMoveType::RingEntryExit)&&has(11,PmcMoveType::Reversal)&&has(12,PmcMoveType::GroundAttack));
 check(has(13,PmcMoveType::TopRopeGrapple)&&has(13,PmcMoveType::Grapple));
 check(has(14,PmcMoveType::Unknown)&&has(0,PmcMoveType::Unknown,"fluff"));
 holdMeta[395].actionClass=18;check(has(0,PmcMoveType::Unknown));holdMeta[395].actionClass=5;
 check(classifyPmcParticipants("base_pw",expanded.entries[5],holdMeta)==PmcParticipants::NoPartner);
 holdMeta[395].responses[1]=32;check(classifyPmcParticipants("base_pw",expanded.entries[0],holdMeta)==PmcParticipants::ConditionalPartner);
 holdMeta[395].responses[0]=480;check(classifyPmcParticipants("base_pw",expanded.entries[0],holdMeta)==PmcParticipants::DefaultPartner);
 check(classifyPmcParticipants("base_pw",d.entries[6],holdMeta)==PmcParticipants::Unknown);
 PmcEntry idle;idle.valid=idle.hasId=true;idle.id=0;idle.label="FEIDLE1";
 check(classifyPmcParticipants("fluff",idle,holdMeta)==PmcParticipants::NoPartner);
 idle.label="FAKE";check(classifyPmcParticipants("fluff",idle,holdMeta)==PmcParticipants::Unknown);
 check(pmcFilteredEntries("base_pw",expanded,PmcCategory::Taunt,holdMeta,{},PmcMoveType::All,PmcParticipants::NoPartner)==std::vector<size_t>{5});
 holdMeta[369].responseRole=false;check(classifyPmcMoveType("st_pw",holds.entries[0],holdMeta)==PmcMoveType::Unknown);
 constexpr size_t ovbase=0x800b08e0,ot=0x382f8;
 std::vector<uint8_t> overlay(ot+52*12+32);
 put(overlay,0x800c94c0-ovbase,0x24488bd8);put(overlay,0x800c9570-ovbase,0x8445003c);put(overlay,0x800c9574-ovbase,0x84620008);
 for(unsigned i=0;i<52;++i){put(overlay,ot+i*12+4,ovbase+ot+52*12);put(overlay,ot+i*12+8,i);}
 std::string n="Test title";std::copy(n.begin(),n.end(),overlay.begin()+ot+52*12);
 check(inspectPmcFinisherTitles(overlay).size()==52);
 check(inspectPmcFinisherTitles(overlay).at(43)==n);
 overlay[0x800c9570-ovbase]=0;bool badOverlay=false;try{inspectPmcFinisherTitles(overlay);}catch(...){badOverlay=true;}check(badOverlay);
 PmcDirectory pair;PmcEntry a,b;a.valid=b.valid=a.hasId=b.hasId=true;a.id=0;b.id=1;pair.entries={a,b};
 check(pmcPairedRow(pair,0,meta)==1);check(!pmcPairedRow(pair,1,meta));pair.entries.push_back(b);check(!pmcPairedRow(pair,0,meta));
 ObjModel mesh;mesh.vertices={{-10,0,0},{10,0,0},{0,10,0}};mesh.groups={{0,3}};ObjFace f;f.count=3;f.index={0,1,2,0};mesh.faces={f};
 auto joined=pmcComparePoses(mesh,mesh,mesh);check(joined.vertices.size()==6&&joined.groups[1].first==3&&joined.faces[1].index[2]==5&&joined.faces[1].group==1&&joined.previewReference.size()==6);
 check(joined.vertices[0][0]==-25&&joined.vertices[3][0]==5&&joined.previewReference==joined.vertices);
 auto original=p;check(inspectPmcMetadata(p)[1].responseRole&&p==original);
 put(p,block,0xffffffff);bool rejected=false;try{inspectPmcMetadata(p);}catch(...){rejected=true;}check(rejected);
 std::cout<<"PMC catalogue tests passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
