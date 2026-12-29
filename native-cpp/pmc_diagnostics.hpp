#pragma once
// Read-only diagnostics for the existing viewer. No animation data is emitted
// or altered; IDs, metadata and timing summaries are kept distinct.
#include "pmc_catalog.hpp"
#include <sstream>
#include <iomanip>
namespace mayhem {
inline std::vector<size_t> pmcDiagnosticRows(const PmcDirectory& d,unsigned id){
 std::vector<size_t> rows;
 for(size_t i=0;i<d.entries.size();++i){
  const auto& e=d.entries[i];
  if(e.valid&&e.hasId&&e.id==id)rows.push_back(i);
 }
 return rows;
}
// Native selector scans a cyclic 14-slot table and skips missing loaded IDs.
// Directory availability is a local inspection proxy, NOT the game's loaded table.
inline std::optional<size_t> pmcTauntSlot(const PmcRosterRole& role,size_t start,const PmcDirectory& d){
 if(start>=role.contextualTaunts.size())return {};
 for(size_t i=0;i<role.contextualTaunts.size();++i){
  size_t slot=(start+i)%role.contextualTaunts.size();int id=role.contextualTaunts[slot];
  if(id>=0&&!pmcDiagnosticRows(d,unsigned(id)).empty())return slot;
 }
 return {};
}
inline std::string pmcTauntSourceReport(const PmcRosterRole& role,const PmcDirectory* d){
 std::ostringstream out;
 auto display=[&](int id){
  if(id<0){out<<"unassigned";return;}
  out<<"ID "<<id;
  if(d){auto rows=pmcDiagnosticRows(*d,unsigned(id));out<<" | "<<rows.size()<<" selected-bank row(s)";
   for(auto row:rows)out<<" #"<<row+1<<" ["<<d->entries[row].label<<"]";}
 };
 out<<"Equipped taunt +0x1E8: ";display(role.taunts[0]);out<<"\nEquipped taunt +0x1EA: ";display(role.taunts[1]);out<<"\n";
 out<<"Contextual taunt slots (native order; context names unverified):\n";
 for(size_t i=0;i<role.contextualTaunts.size();++i){
  out<<"  "<<i<<" (+0x"<<std::hex<<0x3c+22*i<<std::dec<<"): ";display(role.contextualTaunts[i]);out<<"\n";
 }
 if(d){auto slot=pmcTauntSlot(role,0,*d);out<<"Cyclic scan from slot 0 using selected bank only: "<<(slot?std::to_string(*slot):"no match")<<"; not native loaded-table state.\n";}
 return out.str();
}
inline std::string pmcDiagnosticReport(const std::string& bank,const std::string& expectedBank,
 const PmcDirectory& d,std::optional<size_t> row,const PmcProfile& profile,
 const PmcMetadataTable& allMetadata,const PmcRosterRoles& roles,
 const PmcTitles& titles,const PmcRosterTitles& rosterTitles,
 const PmcClip* clip,const PmcClip* pair,unsigned tick,unsigned sceneDuration,bool rootEnabled,const PmcContextRules* contextRules=nullptr){
 std::ostringstream out;
 out<<"Revision profile: "<<(profile.prototype?"July prototype":"USA retail/default")
    <<" | executable anchors: "<<(profile.fromExecutable?"matched":"not established")
    <<" | scale: "<<profile.scale<<(profile.scaleFromExecutable?" (executable)":" (fallback/default)")<<"\n";
 out<<"Selected bank: "<<(bank.empty()?"none":bank)<<"\n";
 const bool external=bank.starts_with("external:");
 const auto stem=pmcBankStem(bank);
 const bool gameplay=!external&&pmcPrototypeGameplayBank(bank);
 const bool expected=!expectedBank.empty()&&pmcBankStem(expectedBank)==stem;
 const bool contextVerified=contextRules&&contextRules->prototype==profile.prototype&&profile.fromExecutable;
 const bool controlsVerified=contextVerified&&contextRules->controllerVerified();
 out<<"Bank classification: "<<(external?"external; no native metadata assumption":pmcBankAssociation(bank))<<"\n";
 out<<"Model-associated bank: "<<(expectedBank.empty()?"unavailable":expectedBank)<<"\n";
 if(!external&&!expectedBank.empty()&&!expected)out<<"NOTICE: selected bank differs from model association.\n";
 out<<"Directory rows: "<<d.entries.size()<<" | layout "<<d.layout<<"\n";
 auto describe=[&](unsigned id){
  auto matches=pmcDiagnosticRows(d,id);
  out<<matches.size()<<" valid row(s)";
  for(size_t i:matches)out<<" #"<<i+1<<" ["<<d.entries[i].label<<"]";
 };
 if(!external&&!expectedBank.empty()){
  auto it=roles.find(pmcBankStem(expectedBank));
  if(it!=roles.end()){
   out<<"PCH roster index: "<<it->second.rosterIndex<<" | equipped finisher ID: "<<it->second.finisher
      <<" | CAW title key: "<<it->second.titleKey<<"\n";
   if(controlsVerified&&pmcReversalVerified(contextRules)){
    out<<"PCH reversal set (+0x23): "<<it->second.reversalSet<<" | native 4-participant path forces set 3 (original saved in actor +0xB2)\n";
   }
   if(contextVerified&&contextRules->abilityExeVerified&&contextRules->abilityFluffVerified)if(auto total=pmcAbilityTotal(it->second)){
    out<<"PCH abilities (+0x10..18): ";for(size_t j=0;j<9;++j)out<<(j?", ":"")<<pmcAbilityNames[j]<<" "<<it->second.abilities[j];
    out<<" | total "<<*total<<". New CAW budget: 55 (saved budget - sum); built-in roster is not capped at 55.\n";
   }
   auto rt=rosterTitles.find(it->first);auto ct=titles.find(it->second.titleKey);
   out<<"Advertised roster title: "<<(rt==rosterTitles.end()?"unavailable":rt->second)<<"\n";
   out<<"CAW title: "<<(ct==titles.end()?"unavailable":ct->second)<<"\n";
   if(gameplay)out<<pmcTauntSourceReport(it->second,&d);
   if(expected&&gameplay&&it->second.finisherContext>=0)
    out<<"Equipped finisher required native context (+0x1EE): "<<it->second.finisherContext
       <<" | original revisions: default Square and signed actor +0xDA >= 91 (not a full eligibility test).\n";
   if(expected&&it->second.finisher>=0){out<<"Equipped finisher lookup: ";describe(unsigned(it->second.finisher));out<<"\n";}
  }else out<<"PCH roster assignment unavailable.\n";
 }
 if(!row||*row>=d.entries.size()){out<<"Record: none selected (bind pose).\n";return out.str();}
 const auto& e=d.entries[*row];
 out<<"Record: #"<<*row+1<<" | label: "<<(e.label.empty()?"(none)":e.label)
    <<" | footer ID: "<<(e.hasId?std::to_string(e.id):"none")<<"\n";
 out<<"Byte range: 0x"<<std::hex<<e.offset<<"..0x"<<e.end<<" | relative footer: 0x"<<e.footer<<std::dec<<"\n";
 if(!e.valid){out<<"Invalid record: "<<e.error<<"\n";return out.str();}
 if(e.hasId){out<<"Selected ID lookup: ";describe(e.id);out<<"\n";
  if(expected&&gameplay)if(auto it=roles.find(stem);it!=roles.end()&&!it->second.contextualFields.empty()){
   out<<"PCH raw contextual halfword matches (0x98..0x112, meanings unverified):";
   bool any=false;for(const auto& [off,value]:it->second.contextualFields)if(value==int(e.id)){out<<" +0x"<<std::hex<<off<<std::dec;any=true;}
   if(!any)out<<" none";out<<"\n";
   out<<"Native context/action table matches (row,column; actual dispatch may be conditional):";
   bool slotMatch=false;
   for(size_t ctx=0;ctx<pmcContextRows;++ctx)for(size_t action=0;action<pmcMoveColumns;++action)
    if(it->second.contextualMoves[ctx][action]==int(e.id)){
     out<<" ("<<ctx<<","<<action<<") +0x"<<std::hex<<pmcContextMoveOffset(ctx,action);
     if(contextVerified)out<<" [mask 0x"<<contextRules->masks[action]<<", route 0x"<<unsigned(contextRules->route[ctx][action])<<"]";
     out<<std::dec;
     if(controlsVerified)out<<" ["<<pmcControllerContextName(ctx)<<"; "<<pmcDefaultActionNames[action]<<" effective mask, not guaranteed input]";
     slotMatch=true;
    }
   if(!slotMatch)out<<" none";out<<"\n";
   if(controlsVerified&&contextRules->loadingRoutesVerified){
    out<<"Loading-screen face routes (documented label; static table path only):";
    bool matched=false;
    for(size_t ctx:{0u,1u,5u,6u,8u})for(size_t input=1;input<10;++input){
     auto route=pmcLoadingRoute(*contextRules,ctx,input);
     if(route&&route->state==13&&route->column<10&&it->second.contextualMoves[ctx][route->column]==int(e.id)){
      out<<"\n  "<<pmcControllerContextName(ctx)<<": "<<pmcDefaultActionNames[input]<<" -> "<<pmcLoadingMoveName(ctx,input)
       <<" | column "<<input<<" -> "<<route->column<<(input!=route->column?" (fallback)":" (direct)")<<" | state 13";matched=true;
     }
    }
    if(!matched)out<<" none";out<<"\n";
   }

  }
 }
 static const PmcMetadataTable empty;
 const auto& metadata=gameplay?pmcMetadataForBank(bank,allMetadata,profile.prototype):empty;
 if(e.hasId&&e.id<metadata.size()){
  const auto& m=metadata[e.id];
  if(controlsVerified){
   if(auto link=pmcSharedControlLink(bank,e,metadata,contextRules))out<<"Native controller pathway (static): "<<link->detail<<". Conditions and runtime alignment not simulated.\n";
   if(pmcReversalVerified(contextRules)){
    out<<"Reversal input (static): exact accepted input mask, then nonzero face bits must match attacker stored +0x100 face bits on ordinary human path; skill, chance, timing and contact gates apply. Not a guaranteed counter.\n";
    if(!m.responseRole&&m.actionClass>=0&&size_t(m.actionClass)<contextRules->reversalColumns.size()){
     int col=contextRules->reversalColumns[m.actionClass];
     out<<"Incoming action class nominal reversal column: "<<col<<" (negative = no nominal route; weapon, state and random branches may override)\n";
    }
    auto joins=pmcReversalMatches(bank,e,metadata,contextRules);
    if(!joins.empty()){
     out<<"Reversal table matches (set, column; PCH "<<(m.responseRole?"default response":"attacker")<<"):";
     for(auto [set,col]:joins)out<<" ("<<set<<","<<col<<")";
     out<<"\n";
     out<<"Bank loader: "<<(stem=="rev1_pw"?"ordinary non-four-participant path":stem=="rev3_pw"?"four-participant path":"archive table match; no explicit REV2 loader established")<<"\n";
    }
   }
   auto tags=pmcControlMask(bank,e,metadata,roles,contextRules);
   if(tags)out<<"Native contextual filter tags: "<<pmcMoveTypeLabel(tags)<<"\n";
   if(contextRules->holdPathVerified&&(tags&pmcTypeBit(PmcMoveType::NativeHoldEntry)))
    out<<"Native linked-hold entry: PCH +10 or +11 == 6 can request attacker state 19 and victim state 20 after contact gates. Not a guaranteed loop or submission name.\n";
   if(contextRules->escapePathVerified&&(tags&(pmcTypeBit(PmcMoveType::NativeHoldEntry)|pmcTypeBit(PmcMoveType::NativePin))))
    out<<"Native escape: release all face buttons between presses; one fresh Square/Circle/Triangle/X event subtracts 2 from both linked +0xC0 countdowns after ordinary victim decrement. In hold state 20, ten accepted events decrement the linked +0xF2 hold counter. Not playback ticks.\n";
   if(contextRules->escapePathVerified&&(tags&pmcTypeBit(PmcMoveType::NativePin)))
    out<<"Native pin states 68/69: exhausted escape countdown requests state 41; count uses +0xCA / 45, third-count branch checks attacker +0xDA >= "<<(profile.prototype?70:65)<<" with referee, health and rule gates. Not a wall-clock timer.\n";
   if(contextRules->ropePathVerified&&(tags&pmcTypeBit(PmcMoveType::NativeHoldEntry)))
    out<<"Native hold rope geometry: revision margin "<<(profile.prototype?8:144)<<" in game units; linked actors move together. Rule/location/hold gates apply; no world geometry simulated.\n";
   if(contextRules->interruptVerified&&(tags&pmcTypeBit(PmcMoveType::NativeHoldEntry)))
    out<<"Conditional third-party hit: target +0xAA != 0 or state 19 clears both linked +0xF2 counters and sets target +0xCC = -1. July also clears partner +0xBE bit 0x2000; not a universal interruption rule.\n";
   if(tags&pmcTypeBit(PmcMoveType::NativePinTransition))
    out<<(e.id==58?"Native state 41: KIKMAJO 58 if linked actor remains state 68 with +0xA3 nonzero; missing/non-68 link requests state 59.":"Native interrupted state 68 requests state 63 and PINSPLT 63 if +0xB2 == 2, otherwise 64.")<<" Conditional clip request only; contact and timing not simulated.\n";
   if(contextRules->targetCycleVerified)out<<"L2: target pointer cycles on a new press (both revisions); prototype CHANGE ATTACKER / retail CHANGE OPPONENT. Eligibility conditions apply; not a PMC clip.\n";
   if(contextRules->runLatchVerified)out<<"R1: conditional run-start request state 6 on new press; release clears latch. Rope rebound / attack runtime timing not simulated.\n";
   if(contextRules->runningPathVerified){
    out<<"Running hand-off (static): release R1, then face-button mask 0xf0; actor flag 0x200 clear and state != 14. Context 3 requires running flag 0x80, no 0x20, eligible location and opponent +0xAE = 0. Other gates apply.\n";
    if(tags&pmcTypeBit(PmcMoveType::NativeRunning))if(auto it=roles.find(stem);it!=roles.end())
     for(size_t input=1;input<10;++input){
      auto route=pmcLoadingRoute(*contextRules,3,input);
      if(route&&route->state==13&&it->second.contextualMoves[3][route->column]==int(e.id))
       out<<"  Running context 3: "<<pmcDefaultActionNames[input]<<" -> column "<<route->column<<(input!=route->column?" (fallback)":" (direct)")<<" | state 13\n";
     }
   }
   out<<"Default controller masks verified (both revisions); L1 0x100, R1 0x200, L2 0x400 are separate from the 11-column table.\n";
  }
  out<<"PCH native action class: "<<m.actionClass<<" | response-role flag: "<<m.responseRole<<"\n";
  if(m.transitionA>=0)out<<"PCH raw selector bytes +10/+11: "<<m.transitionA<<"/"<<m.transitionB<<"\n";
  if(contextVerified&&contextRules->abilityOverlayVerified&&contextRules->abilityExeVerified&&contextRules->abilityFluffVerified&&expected&&gameplay&&!m.responseRole)if(auto it=roles.find(stem);it!=roles.end()){
   int a=pmcAbilityIndex(m.transitionA,4),b=pmcAbilityIndex(m.transitionB,0);
   if(auto value=pmcAbilityBase(it->second,m))out<<"Native initial +0xE6 calculation: ("<<pmcAbilityNames[a]<<" + "<<pmcAbilityNames[b]<<") x "<<int(int16_t(m.abilityMultiplier))<<" = "<<*value<<" (metadata multiplier; caller override and later modifiers possible; not final damage).\n";
  }
  if(contextVerified&&(m.actionClass==5||m.actionClass==12)){
   out<<"Native eligibility branch (not a complete evaluator): opponent state +0x68 = 2 or 3 requires matching actor state.\n";
   out<<"Native contact component limits (+0x0C/+0x0E): "<<(m.actionClass==12?640:(profile.prototype?480:320))
      <<" inclusive; "<<(m.actionClass==12?(profile.prototype?"July distance branch":"retail also calls a separate predicate"):"additional state/flag tests apply")
      <<". Not viewer/world units; ring/backstage names unverified.\n";
  }
  if(contextVerified&&stem=="base_pw"&&(e.id==1||e.id==3||e.id==5||e.id==15||e.id==20||e.id==24))
   out<<"Shared apron selector candidate: native context "<<(e.id==1||e.id==3||e.id==24?17:12)
      <<" can return this ID (not an automatic playback trigger).\n";
  constexpr std::array<int,5> fields{14,16,18,20,26};
  for(size_t i=0;i<fields.size();++i){
   out<<"Response candidate +"<<fields[i]<<": ";
   if(m.responses[i]<0)out<<"unavailable / filtered";
   else{auto id=unsigned(m.responses[i]);out<<id<<" | ";describe(id);
    if(id<metadata.size()){
     const auto& target=metadata[id];out<<" | target class: "<<target.actionClass<<" | target response-role flag: "<<target.responseRole;
     if(!target.responseRole)out<<" (not a flagged victim; contextual relation unverified)";
    }
   }
   out<<"\n";
  }
  auto pairedRow=pmcPairedRow(d,*row,metadata);
  out<<"Strict same-bank response lookup: "<<(pairedRow?"row #"+std::to_string(*pairedRow+1):"not uniquely verified")<<"\n";
 }else out<<"Native response metadata unavailable for this record/namespace.\n";
 if(clip){
  out<<"Decoded clip: "<<clip->duration<<" ticks | "<<clip->ticks.size()<<" keyframes | mode "<<clip->mode<<"\n";
  out<<"Viewer clock: 30 ticks/s | scene tick "<<tick<<" of "<<sceneDuration
     <<" | clip length "<<std::fixed<<std::setprecision(3)<<clip->duration/30.0<<" s\n";
  out<<"Decoded rotation keys: "<<clip->keys.size()<<" | root keys: "<<clip->rootKeys.size()
     <<" | root travel preview "<<(rootEnabled?"on":"off")<<"\n";
  if(rootEnabled){
   const auto local=pmcHoldTick(tick,clip->duration);
   const auto raw=samplePmcRoot(*clip,local),scaled=samplePmcRootDefault(*clip,local);
   out<<"Relative root raw XYZ: "<<raw[0]<<","<<raw[1]<<","<<raw[2]<<" | default-scaled Q12 XYZ: "<<scaled[0]<<","<<scaled[1]<<","<<scaled[2]<<" (not actor world position)\n";
  }
  if(clip->hasId!=e.hasId||(clip->hasId&&clip->id!=e.id))out<<"WARNING: decoded clip ID differs from selected record.\n";
  if(pair){
   out<<"Loaded compare response: ID "<<pair->id<<" | "<<pair->duration<<" ticks | "<<(pair->duration==clip->duration?"equal duration":"unequal duration")<<"\n";
   auto total=pmcPairDuration(clip->duration,pair->duration);
   out<<"Pair preview span: "<<total<<" ticks | sample ticks "<<pmcHoldTick(tick,clip->duration)<<"/"<<pmcHoldTick(tick,pair->duration)
      <<" | end holds "<<total-clip->duration<<"/"<<total-pair->duration<<" ticks (no time stretch)\n";
   out<<"Pair clock starts together for inspection only; native trigger/contact offset not established.\n";
  }
  else out<<"Loaded compare response: none (this does not rule out a native response).\n";
 }else out<<"Decoded clip: unavailable.\n";
 out<<"Diagnostic only: record labels are not move identities; same ID/duration does not prove contact, state transitions or chaining.\n";
 return out.str();
}
}
