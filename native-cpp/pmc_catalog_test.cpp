#include "pmc_catalog.hpp"
#include <iostream>
using namespace mayhem;
static void check(bool b){if(!b)throw std::runtime_error("PMC catalogue regression");}
static void put(std::vector<uint8_t>& b,size_t p,uint32_t v,unsigned n=4){for(unsigned i=0;i<n;++i)b.at(p+i)=uint8_t(v>>(i*8));}
int main(){try{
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
 check(pmcBankAssociation("BA_pw.pmc")==pmcBankAssociation("LM_pw.pmc"));
 check(pmcBankAssociation("BB_pw.pmc")=="retail wrestler bank");
 // Synthetic native layout: one character, a four-byte string block,
 // two metadata entries followed by padding and two NUL-terminated names.
 size_t block=12+508,table=block+12,base=table+2*28+4;
 std::vector<uint8_t> p(base+32);
 put(p,0,0x5248434b);put(p,4,1);put(p,8,508);put(p,block,4);put(p,block+8,2);
 put(p,table,0);put(p,table+4,12);put(p,table+14,1,2);
 for(unsigned i:{16u,18u,20u,26u})put(p,table+i,0xffff,2);
 put(p,table+28,12);put(p,table+32,0xffffffff);
 std::string n="Test move";std::copy(n.begin(),n.end(),p.begin()+base);
 n="Other";std::copy(n.begin(),n.end(),p.begin()+base+12);
 auto meta=inspectPmcMetadata(p);check(meta.size()==2&&meta[0].first=="Test move"&&meta[0].second=="Other"&&meta[0].responses[0]==1&&meta[0].responses[1]==-1);
 check(meta[1].second.empty());
 std::vector<uint8_t> stats(480);put(stats,0,112);put(stats,4,452);put(stats,8,452);
 n="Test Move";std::copy(n.begin(),n.end(),stats.begin()+452);
 auto signatures=inspectPmcSignatures(stats);check(signatures.contains("testmove"));
 check(classifyPmc("BB_pw.pmc",d.entries[2],meta,signatures).category==PmcCategory::Signature);
 auto marked=meta;marked[0].first="Finisher: test";check(classifyPmc("BB_pw.pmc",d.entries[2],marked).category==PmcCategory::Finisher);
 check(classifyPmc("BB_pw.pmc",d.entries[0],marked).category==PmcCategory::Move);
 auto original=p;check(inspectPmcMetadata(p)[0].first=="Test move"&&p==original);
 put(p,block,0xffffffff);bool rejected=false;try{inspectPmcMetadata(p);}catch(...){rejected=true;}check(rejected);
 std::cout<<"PMC catalogue tests passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
