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

  need(samplePmc(clip,5)[8][0]==(clip.keys[0][8][0]+clip.keys[1][8][0])*.5,"interpolation");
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
 // Fake executable profile: independently constructed bytes, not a game file.
 wcw::Bytes exe(2048+0x80000);const std::string magic="PS-X EXE";
 std::copy(magic.begin(),magic.end(),exe.begin());put(exe,0x18,0x80010000,4);put(exe,0x1c,0x80000,4);
 auto addr=[](size_t a){return size_t(2048)+a-0x80010000;};
 put(exe,addr(0x8004584c),0x92630156,4);put(exe,addr(0x80055bd4),0x24460006,4);
 for(unsigned j=0;j<20;++j)exe[addr(0x8008f3a0)+j]=uint8_t(19-j);
 put(exe,addr(0x8008b344),336,4);
 auto profile=pmcProfileFromExe(exe);
 need(profile.fromExecutable&&profile.scaleFromExecutable&&profile.channel[0]==19&&profile.scale==336,"executable profile");
 exe[addr(0x8008f3a0)]=18;fails([&]{pmcProfileFromExe(exe);});
 exe[addr(0x8008f3a0)]=19;exe[addr(0x80055bd4)]^=1;fails([&]{pmcProfileFromExe(exe);});
 // Relocated prototype lookup fixtures (synthetic MIPS words and data).
 wcw::Bytes proto(2048+4096);std::copy(magic.begin(),magic.end(),proto.begin());
 put(proto,0x18,0x80014000,4);put(proto,0x1c,4096,4);
 auto words=[&](size_t off,std::initializer_list<uint32_t> v){for(auto w:v){put(proto,2048+off,w,4);off+=4;}};
 words(0x100,{0x24460006,0x94c4000a,0x94d8000c,0x94d9000e,0,0,0,0,0,0x90a20156,0,0x240300ff,0x10430005,0x240f000b,0x240300fe,0x14430002,0x240f000c,0x240f000a});
 words(0x200,{0x3c028001,0x24424700,0x02402021,0x00002821,0xafa200a4});
 words(0x300,{0x24020001,0x12020004,0x3c028001,0x8c424740,0x08000000,0,0x2402016c});
 for(unsigned j=0;j<20;++j)proto[2048+0x700+j]=uint8_t(19-j);
 put(proto,2048+0x740,340,4);
 auto pp=pmcProfileFromPrototypeExe(proto);
 need(pp.prototype&&pp.fromExecutable&&pp.scaleFromExecutable&&pp.scale==340&&pp.channel[0]==19,"relocated lookup");
 auto conflicting=proto;words(0x400,{0x3c028001,0x24424710,0x02402021,0x00002821,0xafa200a4});
 fails([&]{pmcProfileFromPrototypeExe(proto);});proto=conflicting;
 proto[2048+0x700]=18;fails([&]{pmcProfileFromPrototypeExe(proto);});proto=conflicting;
 proto[2048+0x100]^=1;fails([&]{pmcProfileFromPrototypeExe(proto);});
 auto fallback=pmcPrototypePreviewProfile();
 need(fallback.prototype&&!fallback.fromExecutable&&fallback.scale==336&&fallback.channel[19]==19,"prototype preview fallback");
 PmcEntry special;special.hasId=true;special.id=370;special.label="TOEHOLD";
 need(pmcSpecialScale(special,fallback)&&!pmcSpecialScale(special,PmcProfile{}),"prototype special scale ID");
 special.label="QCKPNCH";need(!pmcSpecialScale(special,fallback),"unassociated label");
 special.id=376;need(!pmcSpecialScale(special,fallback)&&pmcSpecialScale(special,PmcProfile{}),"retail special scale unchanged");
 // Compact directory with a numbered footer must not be confused with anim01.
 auto numbered=bank();numbered[2]=1;
 need(inspectPmc(numbered).entries[0].hasId,"numbered compact footer");
 auto wrap=decodePmcClip(bank(),inspectPmc(bank()).entries[0]);wrap.keys[0][8][0]=4090;wrap.keys[1][8][0]=6;
 need(samplePmc(wrap,5)[8][0]==4096,"shortest angular interpolation");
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
