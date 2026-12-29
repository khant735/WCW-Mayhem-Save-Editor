#include "pmc_motion.hpp"
#include "p3o_render.hpp"
#include "p3o_gpu_scene.hpp"
#include <iostream>
using namespace mayhem;
static void put(wcw::Bytes& b,size_t p,unsigned v,unsigned n=2){for(unsigned i=0;i<n;++i)b.at(p+i)=uint8_t(v>>(8*i));}
static void need(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
template<class F>static void fails(F f){try{f();}catch(const std::runtime_error&){return;}throw std::runtime_error("Bad input accepted");}
static wcw::Bytes bank(unsigned kind=0,unsigned mode=0){
 size_t offset=kind?8:16,root=348,footer=360;
 wcw::Bytes b(offset+footer+(kind?4:8));
 put(b,0,1);b[2]=uint8_t(kind);put(b,4,unsigned(offset),4);
 if(!kind){b[8]='T';b[9]='E';b[10]='S';b[11]='T';}
 put(b,offset,0x105);put(b,offset+2,unsigned(footer));
 size_t d=offset+6+16*8;put(b,d+6,344);put(b,d+8,3);put(b,d+10,5);put(b,d+12,5);
 put(b,offset+332,unsigned(root));b[offset+342]=uint8_t(mode);
 unsigned packed=1u|(3u<<5)|(6u<<10)|(7u<<15);
 put(b,offset+344,packed,3);
 put(b,offset+root+2,50);put(b,offset+root+6,20);put(b,offset+root+8,60);put(b,offset+root+10,unsigned(-30));
 size_t t=offset+footer;
 if(!kind){put(b,t,12);put(b,t+2,unsigned(b.size()-offset));t+=4;}
 b[t]=11;b[t+1]=2;b[t+2]=0;b[t+3]=10;
 return b;
}
int main(){try{
 for(auto kind:{0u,1u})for(auto mode:kind?std::array<unsigned,3>{0,1,2}:std::array<unsigned,3>{0,254,255}){
  auto b=bank(kind,mode),original=b;auto dir=inspectPmc(b);need(dir.layout==kind&&dir.entries.size()==1&&dir.entries[0].valid,"directory");
  auto clip=decodePmcClip(b,dir.entries[0]);need(clip.hasId==!kind&&(!clip.hasId||clip.id==12)&&clip.duration==11&&clip.ticks==std::vector<unsigned>{0,10},"timeline");
  // Explicit expected results from native branch-delay-slot control flow.
  unsigned shift=mode==254?10:mode==255?11:mode==2?14:mode==1?13:12;
  need(clip.keys[0][8][0]==(46603u>>shift)&&clip.keys[1][8][1]==((7*46603u)>>shift),"bit-packed angle delta");
  // Negative base must be scaled before the unsigned packed delta is added.
  auto negative=b;put(negative,dir.entries[0].offset+6+16*8,unsigned(-4096));
  auto signedClip=decodePmcClip(negative,dir.entries[0]);
  need(signedClip.keys[0][8][0]==-336+int(46603u>>shift),"signed base plus unsigned delta");

  need(samplePmc(clip,5)[8][0]==std::floor((clip.keys[0][8][0]+clip.keys[1][8][0])*.5),"interpolation");
  need(samplePmcRoot(clip,5)==std::array<double,3>{10,5,-15},"root key interpolation");
  if(!kind)need(dir.entries[0].label=="TEST","record label");
  auto p=PmcProfile{};std::swap(p.channel[8],p.channel[9]);
  need(decodePmcClip(b,dir.entries[0],p).keys[0][9][0]==clip.keys[0][8][0],"channel permutation");
  auto invalid=p;invalid.channel[8]=invalid.channel[9];fails([&]{decodePmcClip(b,dir.entries[0],invalid);});
  auto broken=b;broken.back()=0;fails([&]{decodePmcClip(broken,dir.entries[0]);});
  broken=b;put(broken,dir.entries[0].offset+6+8*16+10,25);fails([&]{decodePmcClip(broken,dir.entries[0]);});
  broken=b;put(broken,dir.entries[0].offset+6+8*16+6,360);fails([&]{decodePmcClip(broken,dir.entries[0]);});
  broken=b;put(broken,4,1,4);need(!inspectPmc(broken).entries[0].valid,"bad offset rejected");
  need(b==original,"bank remains unchanged");
 }
 fails([]{inspectPmc(wcw::Bytes(3));});
 // Mirror after interpolation: averaging -1 and 0 floors to -1,
 // then mirrored Y/Z are +1, not zero. Halfword negation wraps.
 PmcClip mir;mir.duration=3;mir.ticks={0,2};mir.keys.resize(2);
 mir.keys[0][12]={7,-1,-32768};mir.keys[1][12]={9,0,-32768};
 PmcProfile mp;mp.mirrorFromExecutable=true;std::swap(mp.mirrorChannel[2],mp.mirrorChannel[12]);
 need(samplePmcPose(mir,1,mp,true)[2]==std::array<double,3>{8,1,-32768},"native mirror after interpolation");
 need(samplePmcPose(mir,0,mp,true)[2]==std::array<double,3>{7,1,-32768},"native exact mirror");
 need(samplePmcPose(mir,1,mp,false)==samplePmc(mir,1),"ordinary pose unchanged");
 fails([&]{samplePmcPose(mir,1,PmcProfile{},true);});
 auto badMirror=mp;badMirror.mirrorChannel[1]=2;fails([&]{samplePmcPose(mir,1,badMirror,true);});
 // Fake executable profile: independently constructed bytes, not a game file.
 wcw::Bytes exe(2048+0x80000);const std::string magic="PS-X EXE";
 std::copy(magic.begin(),magic.end(),exe.begin());put(exe,0x18,0x80010000,4);put(exe,0x1c,0x80000,4);
 auto addr=[](size_t a){return size_t(2048)+a-0x80010000;};
 put(exe,addr(0x8004584c),0x92630156,4);put(exe,addr(0x80055bd4),0x24460006,4);
 for(unsigned j=0;j<20;++j)exe[addr(0x8008f3a0)+j]=uint8_t(19-j);
 put(exe,addr(0x8008b344),336,4);
 auto profile=pmcProfileFromExe(exe);
 need(profile.fromExecutable&&profile.scaleFromExecutable&&profile.channel[0]==19&&profile.scale==336,"executable profile");
 need(!profile.mirrorFromExecutable&&!profile.rootPlacementFromExecutable,"unverified mirror and root placement disabled");
 put(exe,addr(0x800554cc),0x92830051,4);
 put(exe,addr(0x800554e8),0x2442f3b4,4);
 put(exe,addr(0x80055698),0x00021023,4);
 put(exe,addr(0x80055ae4),0x00031023,4);
 for(unsigned j=0;j<20;++j)exe[addr(0x8008f3b4)+j]=uint8_t(19-j);
 std::swap(exe[addr(0x8008f3b4)+2],exe[addr(0x8008f3b4)+12]);
 need(pmcProfileFromExe(exe).mirrorFromExecutable,"verified mirror map");
 exe[addr(0x8008f3a0)]=18;fails([&]{pmcProfileFromExe(exe);});
 exe[addr(0x8008f3a0)]=19;exe[addr(0x80055bd4)]^=1;fails([&]{pmcProfileFromExe(exe);});
 // Synthetic July address/operand fixtures, no executable or game bytes embedded.
 wcw::Bytes proto(2048+0x90000);std::copy(magic.begin(),magic.end(),proto.begin());
 put(proto,0x18,0x80010000,4);put(proto,0x1c,0x90000,4);
 auto words=[&](size_t a,std::initializer_list<uint32_t> v){for(auto w:v){put(proto,addr(a),w,4);a+=4;}};
 words(0x80048bf4,{0x92630156,0x240200ff,0x1062000a,0x2412ffff});
 words(0x80048c34,{0x24020001,0x12020004,0x3c028009,0x8c42f764,0x08012315,0xae82fe14,0x2402016c});
 words(0x8005824c,{0x3c028009,0x245e37a0,0x02402021,0x00002821});
 words(0x800582b0,{0x10400002,0x3c028009,0x245e37b4});
 words(0x800584e8,{0x3c028009,0x245e37a0,0x0000b021});
 words(0x80058580,{0x24090001,0x12290004,0x3c028009,0x8c42f764,0x08016168,0xaec2fe14,0x2402016c});
 words(0x8005874c,{0x24020001,0x12220004,0x3c028009,0x8c42f764,0x080161db,0x3c09800a,0x2402016c});
 words(0x80058b74,{0x24460006,0x94c4000a,0x94d8000c,0x94d9000e,0x00981021});
 words(0x80058ba0,{0x240300ff,0x10430005,0x240f000b,0x240300fe,0x14430002,0x240f000c,0x240f000a});
 words(0x80058bd8,{0x24030000,0x3463b60b,0x00430018});
 words(0x80058c8c,{0x30c80007,0x24090008,0x01284823,0x000610c2});
 words(0x800571a0,{0x2c420234});
 words(0x800573b4,{0x2c420234});
 for(unsigned j=0;j<20;++j){proto[addr(0x800937a0)+j]=uint8_t(j);proto[addr(0x800937b4)+j]=uint8_t(19-j);}
 put(proto,addr(0x8008f764),336,4);
 auto pp=pmcProfileFromPrototypeExe(proto);
 need(pp.prototype&&pp.fromExecutable&&pp.scaleFromExecutable&&pp.mirrorFromExecutable&&pp.scale==336&&pp.channel[0]==0&&pp.mirrorChannel[0]==19,"July native lookup");
 proto[addr(0x800937b4)]=18;fails([&]{pmcProfileFromPrototypeExe(proto);});proto[addr(0x800937b4)]=19;
 proto[addr(0x80058580)]^=1;fails([&]{pmcProfileFromPrototypeExe(proto);});proto[addr(0x80058580)]^=1;
 proto[addr(0x800571a0)]^=1;fails([&]{pmcProfileFromPrototypeExe(proto);});proto[addr(0x800571a0)]^=1;
 auto fallback=pmcPrototypePreviewProfile();
 need(fallback.prototype&&!fallback.fromExecutable&&fallback.scale==336&&fallback.channel[19]==19,"prototype preview fallback");
 PmcEntry special;special.hasId=true;special.id=376;special.label="TOEHOLD";
 need(!pmcSpecialScale(special,pp)&&pmcSpecialScale(special,PmcProfile{}),"July has no retail move-ID override");
 special.id=370;need(!pmcSpecialScale(special,pp)&&!pmcSpecialScale(special,fallback),"July no shifted move-ID override");
 // Numbered compact mode 1 follows the native decoder default shift 12.
 auto compact=bank(0,1);compact[2]=1;auto cd=inspectPmc(compact);
 need(cd.entries[0].valid&&cd.entries[0].compact&&cd.entries[0].hasId,"numbered compact mode 1");
 need(decodePmcClip(compact,cd.entries[0],pp).keys[0][8][0]==(46603u>>12),"numbered compact shift");
 auto legacy=bank(0,0);auto ld=inspectPmc(legacy);put(legacy,ld.entries[0].offset+ld.entries[0].footer,573);
 need(!inspectPmc(legacy).entries[0].valid&&inspectPmc(legacy,574).entries[0].valid,"legacy namespace explicit");
 need(decodePmcClip(legacy,inspectPmc(legacy,574).entries[0],pp).id==573,"legacy ID kept");
 // Compact directory with a numbered footer must not be confused with anim01.
 auto numbered=bank();numbered[2]=1;
 need(inspectPmc(numbered).entries[0].hasId,"numbered compact footer");
 auto wrap=decodePmcClip(bank(),inspectPmc(bank()).entries[0]);wrap.keys[0][8][0]=-6;wrap.keys[1][8][0]=6;
 need(samplePmc(wrap,5)[8][0]==0,"signed angular interpolation");
 wrap.keys[0][8][0]=-2040;wrap.keys[1][8][0]=2040;
 need(samplePmc(wrap,5)[8][0]==2048,"native opposite-sign wrap");
 wrap.keys[0][8][0]=-3500;wrap.keys[1][8][0]=-500;
 need(samplePmc(wrap,5)[8][0]==-2000,"same-sign negative linear fallback");
 wrap.keys[0][8][0]=-500;wrap.keys[1][8][0]=-3500;
 need(samplePmc(wrap,5)[8][0]==-2000,"reverse same-sign negative linear fallback");
 wrap.keys[0][8][0]=500;wrap.keys[1][8][0]=3500;
 need(samplePmc(wrap,5)[8][0]==2000,"same-sign positive linear fallback");
 wrap.keys[0][8][0]=-10;wrap.keys[1][8][0]=5;
 need(samplePmc(wrap,5)[8][0]==-3,"native signed floor");
 need(pmcPlaybackTick(0,999,175)==29&&pmcPlaybackTick(0,1000,175)==30&&pmcPlaybackTick(174,34,175)==0,"30 Hz playback");
 // Default root-key scaling precedes interpolation and relative offset.
 PmcClip travel;travel.ticks={0,4};travel.rootKeys={{10,-10,20},{30,30,-20}};travel.duration=5;
 need(samplePmcRootAbsolute(travel,0)==PoseVec{8,-10,17},"native absolute start");
 need(samplePmcRootAbsolute(travel,2)==PoseVec{17,8,-1},"native absolute interpolation");
 need(samplePmcRootAbsolute(travel,2,true)==PoseVec{-17,8,-1},"native sampled root X mirror");
 need(samplePmcRootDefault(travel,0)==PoseVec{0,0,0},"scaled root start");
 need(samplePmcRootDefault(travel,2)==PoseVec{9,18,-18},"native scaled endpoints and signed interpolation");
 need(samplePmcRootDefault(travel,4)==PoseVec{18,37,-35},"scaled root end");
 need(samplePmcRootDefault(travel,99)==samplePmcRootDefault(travel,4),"scaled root final hold");
 need(samplePmcRoot(travel,2)==PoseVec{10,20,-20},"raw root diagnostic unchanged");
 PmcDirectory fe;PmcEntry first;first.valid=first.hasId=true;first.label="FEIDLE1";first.id=0;auto second=first;second.label="FEIDLE2";second.id=1;
 fe.entries={second,first};
 need(pmcRosterIdleRow(fe,false)==1&&pmcRosterIdleRow(fe,true)==0,"revision default by label and ID");
 need(pmcRosterIdleIdRow(fe,0)==1&&pmcRosterIdleIdRow(fe,1)==0&&!pmcRosterIdleIdRow(fe,2),"FE local ID selection");
 for(unsigned t=0;t<1020;++t){
  const auto actual=pmcPrototypeIdleSample(t,165,175);
  auto local=t%340;
  need(actual.id==(local<165?1u:0u)&&actual.tick==(local<165?local:local-165),"FE cycle timing");
 }
 fails([]{pmcPrototypeIdleSample(0,0,175);});
 need(!pmcVerifiedPrototypeIdleCycle({}),"no overlay, no auto sequence");
 fe.entries[0].valid=false;need(!pmcRosterIdleRow(fe,true),"missing idle fallback");
 need(pmcRotation({0,0,0},false)==PoseMat{{{4096,0,0},{0,4096,0},{0,0,4096}}},"Q12 identity");
 need(pmcRotation({1024,1024,0},false)==pmcRotation({1024,1024,0},true),"zero Z order equivalence");
 need(pmcRotation({123,-456,789},false)==PoseMat{{{1105,-3939,-197},{2932,955,-2695},{2637,587,3078}}},"native GPF matrix fixture");
 need(pmcRotation({123,-456,789},true)==PoseMat{{{1105,-3376,-2041},{3833,1419,-271},{930,-1837,3540}}},"native root matrix fixture");
 need(pmcRotation({1024,1024,1024},false)!=pmcRotation({1024,1024,1024},true),"root XZY distinct from XYZ");
 ObjModel raw;raw.vertices.resize(19);for(size_t i=0;i<19;++i)raw.groups.push_back({i,1});
 wcw::Bytes joints(404);put(joints,0,20,4);
 const std::array<int,20> parents{11,-1,4,9,19,3,2,6,1,1,8,19,14,18,19,13,12,16,1,10};
 for(unsigned i=0;i<20;++i){put(joints,4+20*i,10);put(joints,4+20*i+8,2);put(joints,4+20*i+16,unsigned(parents[i]),4);}
 auto bind=raw;applyWrestlerPose(bind,joints,0);
 auto zero=posePmcModel(raw,joints,0,{});
 need(zero.vertices==bind.vertices,"PMC identity reproduces V6 bind pose");
 PmcAngles angle{};angle[8][2]=1024;
 auto posed=posePmcModel(raw,joints,0,angle);
 need(posed.vertices[8]==std::array<int16_t,3>{10,2,0},"child anchor rotates");
 need(posed.vertices[10]==std::array<int16_t,3>{10,14,0},"child rotation propagates");
 need(posed.vertices[9]==bind.vertices[9],"unrelated sibling unchanged");
 need(raw.vertices[8]==std::array<int16_t,3>{},"raw model unchanged");
 auto translated=posePmcModel(raw,joints,0,angle,{10,5,-15});
 need(translated.vertices[8]==std::array<int16_t,3>{20,7,-15},"root displacement");
 // Motion must not cause the camera to zoom or recenter on a changed limb.
 P3OLayout staticLayout,posedLayout;
 staticLayout.vertices=bind.vertices;posedLayout.vertices=posed.vertices;
 auto staticView=projectP3O(staticLayout,{},P3OView::Points);
 auto motionView=projectP3O(posedLayout,{},P3OView::Points,bind.vertices);
 need(staticView[9].x==motionView[9].x&&staticView[9].y==motionView[9].y,"stable camera fit");
 auto bad=joints;put(bad,4+20*8+16,8,4);fails([&]{posePmcModel(raw,bad,0,angle);});
 auto invalidAngle=angle;invalidAngle[1][0]=std::numeric_limits<double>::quiet_NaN();fails([&]{posePmcModel(raw,joints,0,invalidAngle);});
 std::cout<<"PMC directory, compressed angles, interpolation and V6-compatible FK passed (synthetic fixtures)\n";
 return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
