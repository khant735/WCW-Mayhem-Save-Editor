#include "pmc_weapon.hpp"
#include <iostream>
using namespace mayhem;
static void check(bool b){if(!b)throw std::runtime_error("PMO check failed");}
template<class F>static void fails(F fn){bool failed=false;try{fn();}catch(const std::exception&){failed=true;}check(failed);}
int main(){try{
 // Two synthetic descriptors, 2 keys each; first B, second C.
 std::vector<uint8_t> b(4,0);b[0]=1;b[1]=0x4e;b[2]=2;
 auto row=[&](std::string name,unsigned id,unsigned offset){
  b.insert(b.end(),name.begin(),name.end());b.push_back(0);while(b.size()%4)b.push_back(0);
  b.insert(b.end(),{3,0,uint8_t(id),0,uint8_t(offset),0,0,0});
 };
 row("TEST_B",147,0);row("CHAIR_C",148,12);
 auto key=[&](unsigned x){for(int a=0;a<3;++a){b.push_back(uint8_t(x));b.push_back(uint8_t(x>>8));}};
 key(32768);key(49152);key(32768);key(16384);
 auto rows=inspectPmo(b);check(rows.size()==2&&rows[1].end==b.size());
 PmcEntry actor;actor.valid=actor.hasId=true;actor.id=147;actor.label="TEST";
 check(matchingPmo(rows,"wpn_pw.pmc",actor)==&rows[0]&&!matchingPmo(rows,"base_pw.pmc",actor));
 PmcClip timeline;timeline.hasId=true;timeline.id=147;timeline.duration=5;timeline.ticks={0,4};timeline.keys.resize(2);
 auto c=decodePmo(b,rows[0],timeline);check(samplePmo(c,2)==PoseVec{512,512,512});
 check(pmoAngle(0)==-2048&&pmoAngle(65535)==2048&&pmoAngle(32768)==0);
 c.keys={{2000,0,0},{-2000,0,0}};check(samplePmo(c,2)[0]==2048);
 c.keys={{0,0,0},{0,1024,0}};
 ObjModel prop;prop.vertices={{100,0,0},{0,100,0},{0,0,100}};prop.groups={{0,3}};ObjFace face;face.count=3;face.index={0,1,2,0};face.material=0;face.alternateMaterial=2;prop.faces={face};
 auto posed=posePmoModel(prop,c,4);check(posed.vertices[0]==std::array<int16_t,3>{0,0,-100}&&posed.previewReference==prop.vertices);
 std::array<PoseVec,20> joints{};joints[7]={-3,10,10};joints[17]={0,20,20};check(pmoAttachment(joints,false)==PoseVec{-2,-11,15}&&pmoAttachment(joints,true,3)==PoseVec{-2,44,15});
 auto merged=appendPmoModel(prop,posed,4,1);check(merged.vertices.size()==6&&merged.faces[1].index[0]==3&&merged.faces[1].material==4&&merged.faces[1].alternateMaterial==65536);
 auto bad=b;bad.pop_back();fails([&]{inspectPmo(bad);});bad=b;bad[1]=0;fails([&]{inspectPmo(bad);});
 timeline.ticks.push_back(5);timeline.keys.resize(3);fails([&]{decodePmo(b,rows[0],timeline);});
 check(pmoModelFamily("bat2.p3o")=='B'&&pmoModelFamily("table.p3o")==0);
 std::cout<<"PMO directory, timeline, rotation, wrap, attachment, indices and bounds passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
