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
 // Synthetic native PCH, including roster move roles and opponent flag.
 size_t block=12+508,table=block+12,base=table+2*28+4;
 std::vector<uint8_t> p(base+32);
 put(p,0,0x5248434b);put(p,4,1);put(p,8,508);put(p,block,4);put(p,block+8,2);
 put(p,12+0x1e8,524,2);put(p,12+0x1ea,0xffff,2);
 put(p,12+0x1ec,379,2);put(p,12+0x1f2,43,2);p[12+0x1f8]='B';p[12+0x1f9]='B';
 put(p,table+14,1,2);
 for(unsigned i:{16u,18u,20u,26u})put(p,table+i,0xffff,2);
 p[table+28+25]=1;
 auto meta=inspectPmcMetadata(p);check(meta.size()==2&&meta[0].responses[0]==1&&meta[0].responses[1]==-1&&meta[1].responseRole);
 auto roles=inspectPmcRosterRoles(p);check(roles.at("bb_pw").titleKey==43&&roles.at("bb_pw").finisher==379);
 check(classifyPmc("BB_pw.pmc",d.entries[0],meta,roles).category==PmcCategory::Finisher);
 check(classifyPmc("XX_pw.pmc",d.entries[0],meta,roles).category==PmcCategory::Move);
 check(classifyPmc("fluff.pmc",d.entries[2],meta,roles).category==PmcCategory::Idle);
 check(pmcFilteredEntries("BB_pw.pmc",d,PmcCategory::Finisher,meta,roles)==std::vector<size_t>{0});
 PmcTitles titles{{43,"Test title"}};check(pmcFinisherTitle("BB_pw",d.entries[0],roles,titles)=="Test title");
 check(pmcFinisherTitle("XX_pw",d.entries[0],roles,titles).empty());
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
