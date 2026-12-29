#include "pmc_diagnostics.hpp"
#include <iostream>
using namespace mayhem;
void check(bool value){if(!value)throw std::runtime_error("PMC diagnostic regression");}
int main(){try{
 PmcDirectory d; PmcEntry e;e.valid=e.hasId=true;e.id=10;e.label="TEST";e.offset=64;e.end=512;e.footer=344;
 d.entries.push_back(e);e.id=11;e.label="RESP";d.entries.push_back(e);
 PmcRosterRoles roles{{"hh_pw",{10,{-1,-1},3,23}}};PmcTitles titles{{3,"Advertised move"}};
 PmcRosterTitles rt{{"hh_pw","Roster move"}};
 PmcMetadataTable metadata(570);metadata[10].actionClass=4;metadata[10].responses[0]=11;metadata[11].responseRole=true;metadata[11].actionClass=4;roles["hh_pw"].contextualFields={{0x98,10},{0x9a,10},{0xa0,-1}};
 roles["hh_pw"].contextualMoves[5][2]=10;roles["hh_pw"].finisherContext=1;
 roles["hh_pw"].contextualTaunts[1]=11;roles["hh_pw"].contextualTaunts[13]=10;
 check(pmcTauntSlot(roles["hh_pw"],0,d)==1&&pmcTauntSlot(roles["hh_pw"],2,d)==13&&pmcTauntSlot(roles["hh_pw"],13,d)==13);
 check(!pmcTauntSlot(PmcRosterRole{},0,d)&&!pmcTauntSlot(roles["hh_pw"],14,d));
 PmcProfile p; PmcContextRules rules;rules.masks[2]=0x44;rules.route[5][2]=0x0d; PmcClip clip;clip.hasId=true;clip.id=10;clip.duration=90;clip.ticks={0,89};clip.keys.resize(2);clip.rootKeys.resize(2);
 auto report=[&](std::string b,std::string expected,std::optional<size_t> row){return pmcDiagnosticReport(b,expected,d,row,p,metadata,roles,titles,rt,&clip,nullptr,30,90,false,&rules);};
 auto r=report("HH_pw.pmc","hh_pw.pmc",0);
 check(r.find("equipped finisher ID: 10")!=std::string::npos&&r.find("Advertised roster title: Roster move")!=std::string::npos);
 check(r.find("Contextual taunt slots")!=std::string::npos&&r.find("ID 11 | 1 selected-bank row(s)")!=std::string::npos);
 check(r.find("Response candidate +14: 11")!=std::string::npos&&r.find("row #2")!=std::string::npos);
 check(r.find("clip length 3.000 s")!=std::string::npos);
 check(r.find("target class: 4 | target response-role flag: 1")!=std::string::npos);
 check(r.find("+0x98 +0x9a")!=std::string::npos);
 check(r.find("(5,2) +0x9a")!=std::string::npos&&r.find("required native context (+0x1EE): 1")!=std::string::npos);
 p.fromExecutable=true;metadata[10].actionClass=5;
 check(report("HH_pw.pmc","hh_pw.pmc",0).find("320 inclusive")!=std::string::npos&&report("HH_pw.pmc","hh_pw.pmc",0).find("mask 0x44, route 0xd")!=std::string::npos);
 rules.controllerOverlayVerified=true;rules.controllerPadVerified=true;
 auto cr=report("HH_pw.pmc","hh_pw.pmc",0);
 check(cr.find("opponent prone / SPLAT_F")!=std::string::npos&&cr.find("Triangle + effective direction 0x04")!=std::string::npos&&cr.find("Native controls: prone grounded")!=std::string::npos);
 rules.loadingRoutesVerified=true;rules.targetCycleVerified=true;rules.runLatchVerified=true;
 rules.fallback1={4,1,1,2,4,4,5,7,7,8,10};rules.fallback2={4,1,1,1,4,4,4,7,7,7,10};
 for(auto& row:rules.route)row.fill(1);rules.route[5][2]=13;
 auto loading=report("HH_pw.pmc","hh_pw.pmc",0);
 check(loading.find("column 3 -> 2 (fallback)")!=std::string::npos&&loading.find("L2: target pointer cycles")!=std::string::npos&&loading.find("run-start request state 6")!=std::string::npos);
 rules.runningPathVerified=true;rules.route[3][2]=13;roles["hh_pw"].contextualMoves[3][2]=10;
 auto running=report("HH_pw.pmc","hh_pw.pmc",0);
 check(running.find("release R1, then face-button")!=std::string::npos&&running.find("Running context 3:")!=std::string::npos&&running.find("Native controls: running and rebound")!=std::string::npos);
 rules.runningPathVerified=false;
 check(report("HH_pw.pmc","hh_pw.pmc",0).find("Running context 3:")==std::string::npos);
 rules.controllerPadVerified=false;check(report("HH_pw.pmc","hh_pw.pmc",0).find("opponent prone / SPLAT_F")==std::string::npos);
 rules.controllerPadVerified=true;
  p.prototype=true;rules.prototype=true;metadata.resize(564);
 check(report("HH_pw.pmc","hh_pw.pmc",0).find("480 inclusive")!=std::string::npos);
 p.prototype=false;rules.prototype=false;metadata.resize(570);metadata[10].actionClass=12;
 check(report("HH_pw.pmc","hh_pw.pmc",0).find("640 inclusive; retail also calls")!=std::string::npos);
 p.fromExecutable=false;metadata[10].actionClass=4;
 metadata[11].responseRole=false;metadata[11].actionClass=12;
 auto unflagged=report("HH_pw.pmc","hh_pw.pmc",0);
 check(unflagged.find("target class: 12 | target response-role flag: 0")!=std::string::npos&&unflagged.find("not a flagged victim")!=std::string::npos&&unflagged.find("not uniquely verified")!=std::string::npos);
 metadata[11].responseRole=true;
 PmcClip pair=clip;pair.id=11;pair.duration=65;pair.ticks={0,64};
 auto timing=pmcDiagnosticReport("HH_pw.pmc","hh_pw.pmc",d,0,p,metadata,roles,titles,rt,&clip,&pair,89,90,false);
 check(timing.find("unequal duration")!=std::string::npos&&timing.find("sample ticks 89/64")!=std::string::npos&&timing.find("end holds 0/25")!=std::string::npos);

 check(report("base_pw.pmc","hh_pw.pmc",0).find("differs from model")!=std::string::npos);
 check(report("external:hh_pw.pmc","",0).find("Native response metadata unavailable")!=std::string::npos);
 for(auto b:{"fluff.pmc","BA_pw.pmc","LM_pw.pmc","SR_pw.pmc","anim01.pmc","animfe.pmc"})check(report(b,"",0).find("Native response metadata unavailable")!=std::string::npos);
 d.entries.push_back(d.entries[1]);check(report("hh_pw.pmc","hh_pw.pmc",0).find("not uniquely verified")!=std::string::npos);
 check(report("hh_pw.pmc","hh_pw.pmc",std::nullopt).find("bind pose")!=std::string::npos);
 p.prototype=true;check(report("hh_pw.pmc","hh_pw.pmc",0).find("Native response metadata unavailable")!=std::string::npos);
 metadata.resize(564);check(report("hh_pw.pmc","hh_pw.pmc",0).find("Response candidate +14: 11")!=std::string::npos);
 check(pmcPlaybackTick(0,1000,90)==30&&pmcPlaybackTick(0,3000,90)==0);
 clip.id=12;check(report("hh_pw.pmc","hh_pw.pmc",0).find("WARNING")!=std::string::npos);
 std::cout<<"PMC diagnostics verified on synthetic fixtures\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
