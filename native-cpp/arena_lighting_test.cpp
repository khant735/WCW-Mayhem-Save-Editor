#include "p3o_gpu_scene.hpp"
#include "p3o_display.hpp"
#include "resource_tree.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
static void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static bool black(const wcw::Image& i){return std::all_of(i.pixels.begin(),i.pixels.end(),[](const auto& p){return p[0]==0&&p[1]==0&&p[2]==0&&p[3]==255;});}
static void editorTests(const mayhem::ObjModel& m,const mayhem::ArenaLightRig& rig,uint32_t hash){
 using namespace mayhem;
 ArenaLightSettings s;s.defaultScene=false;s.emissive=false;s.ambient=0;
 for(auto& f:rig.fixtures){auto p=fixtureSettings(s,f);p.enabled=false;s.fixtures[f.id]=p;}
 auto off=animateArenaLights(m,rig,s,0);
 auto image=renderObjP3O(off,{},ObjView::Solid,{},TextureFilter::Nearest,false,0,{},nullptr,320,240);
 require(black(image),"Fixture-only all-off is not black");
 auto gpu=makeGpuP3OScene(off,{},ObjView::Solid);
 require(gpu.darkBackground&&std::all_of(gpu.vertices.begin(),gpu.vertices.end(),[](auto v){return v.shade==lightTint({0,0,0});}),"GPU black clear/gain failed");
 s.blackout=true;s.ambient=10000;s.exposure=10000;s.emissive=true;s.emission=10000;s.bloom=10000;
 for(auto& f:rig.fixtures)s.fixtures[f.id].enabled=true;
 for(auto mode:{ObjView::Solid,ObjView::Textured,ObjView::Wire}){
  auto b=animateArenaLights(m,rig,s,1e9,mode==ObjView::Wire);
  auto pixels=renderObjP3O(b,{},mode,{},TextureFilter::Nearest,false,0,{},nullptr,320,240);
  require(black(pixels)&&b.previewBloom==0,"Blackout not exact");
  auto g=makeGpuP3OScene(b,{},mode);require(g.darkBackground&&g.bloom==0,"GPU blackout clear/postprocessing failed");
  if(mode==ObjView::Wire)require(g.vertices.empty(),"Wire blackout emitted lines");
 }
 s.blackout=false;s.ambient=0;s.emissive=false;s.exposure=100;s.bloom=10000;
 auto& f=rig.fixtures.front();auto& p=s.fixtures[f.id];p.mode=0;p.yaw=180;p.pitch=15;p.roll=0;
 p.colour=4;p.r=255;p.g=0;p.b=0;p.speed=p.rgbSpeed=p.intensity=p.haze=10000;p.beamLength=12000;p.beamWidth=160;
 auto first=animateArenaLights(m,rig,s,0),later=animateArenaLights(m,rig,s,10000000);
 for(size_t i=f.head;i<f.head+6;++i)for(unsigned j=0;j<m.faces[i].count;++j)require(first.vertices[first.faces[i].index[j]]==later.vertices[later.faces[i].index[j]],"Static head drifted");
 p.roll=90;auto rotated=animateArenaLights(m,rig,s,0);bool moved=false;for(size_t i=f.head;i<f.head+6;++i)for(unsigned j=0;j<m.faces[i].count;++j)moved|=first.vertices[first.faces[i].index[j]]!=rotated.vertices[rotated.faces[i].index[j]];require(moved,"Roll did not rotate head");
 require(m.faces[f.base].index==rotated.faces[f.base].index,"Base moved");
 auto extreme=makeGpuP3OScene(rotated,{},ObjView::Solid);require(extreme.bloom==100&&std::all_of(extreme.vertices.begin(),extreme.vertices.end(),[](auto v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&std::isfinite(v.shade);}),"Extreme settings invalid");
 require(unpackTint(lightTint({100,0,1})).x>80,"High gain clipped too early");
 std::ostringstream o;writeLightingPreset(o,s,rig,hash);std::istringstream in(o.str());auto loaded=readLightingPreset(in,rig,hash);require(loaded.fixtures.at(f.id).roll==90&&loaded.fixtures.at(f.id).intensity==10000&&loaded.bloom==10000,"Preset round-trip failed");
 bool rejected=false;try{std::istringstream bad(o.str());readLightingPreset(bad,rig,hash^1);}catch(...){rejected=true;}require(rejected,"Wrong asset preset accepted");
 std::istringstream malformed(o.str()+"unexpected");rejected=false;try{readLightingPreset(malformed,rig,hash);}catch(...){rejected=true;}require(rejected,"Malformed preset accepted");
 wcw::Image sample{9,9,std::vector<wcw::Pixel>(81,{0,0,0,255})};previewBloom(sample,100);require(black(sample),"Bloom lit black image");sample.pixels[40]={255,0,0,255};previewBloom(sample,1);require(sample.pixels[37][0]>0&&sample.pixels[37][1]==0,"Bloom halo not visible");
 // Emissive screen control is independent of fixture lighting and ambient.
 auto screen=m;screen.materials={"Anim_jumbo_unc"};screen.faces[0].material=0;screen.faces[0].textured=true;
 s={};s.enabled=false;s.defaultScene=false;s.emissive=true;s.ambient=0;auto emission=animateArenaLights(screen,rig,s,0);
 require(unpackTint(emission.previewLightShade[0]).x==1,"Screen emission missing");
 s.emissive=false;require(unpackTint(animateArenaLights(screen,rig,s,0).previewLightShade[0]).x==0,"Screen emission did not turn off");
 std::cout<<"PASS: exact zero RGB in software (solid/textured/wire); GPU black clear and zero gain; static roll; 10000% extremes; preset roundtrip and rejection; independent emission and bloom.\n";
}
int main(int argc,char** argv){
 using namespace mayhem;
 if(argc==1){
  ObjModel m;for(int i=0;i<8;++i)m.vertices.push_back({int16_t((i&1)?20:-20),int16_t((i&2)?40:0),int16_t((i&4)?20:-20)});
  for(int i=0;i<8;++i)m.vertices.push_back({int16_t((i&1)?10:-10),int16_t((i&2)?100:40),int16_t((i&4)?10:-10)});
  for(unsigned n=0;n<12;++n){ObjFace f{};f.count=4;unsigned j=n<6?0:8;f.index={j,j+1,j+3,j+2};m.faces.push_back(f);}
  std::istringstream desc("WCW_LIGHT_RIG_V1 12 123 1\nfixture 0 6 0 40 500 0 930 370 96\n");
  auto rig=readArenaLightRig(desc,m,123);ArenaLightSettings settings;
  auto a=animateArenaLights(m,rig,settings,0),b=animateArenaLights(m,rig,settings,1);
  assert(a.vertices.size()>m.vertices.size()&&a.faces.size()==24&&a.previewReference==m.vertices);
  assert(a.faces[0].index==m.faces[0].index&&a.vertices[a.faces[6].index[0]]!=b.vertices[b.faces[6].index[0]]);
  auto scene=makeGpuP3OScene(a,{},ObjView::Solid);assert(!scene.vertices.empty());
  assert(a.previewLightShade.back()<-1.5f&&unpackTint(lightTint({1,1,1})).x==1);
  settings.enabled=false;assert(animateArenaLights(m,rig,settings,0).vertices==m.vertices);
  editorTests(m,rig,123);
  std::cout<<"PASS: synthetic light rig, animation, GPU scene and disabled baseline\n";return 0;
 }
 if(argc!=3&&argc!=4)return 2;
 std::ifstream in(argv[1],std::ios::binary);std::vector<uint8_t> b((std::istreambuf_iterator<char>(in)),{});
 auto m=decodeObjP3O(b);std::ifstream side(argv[2]);auto rig=readArenaLightRig(side,m,lightHash(b));assert(rig.fixtures.size()==10);
 ArenaLightSettings opt;auto a=animateArenaLights(m,rig,opt,0),c=animateArenaLights(m,rig,opt,1.5);
 assert(a.faces.size()==m.faces.size()+120&&a.previewReference==m.vertices&&a.vertices.size()>m.vertices.size());
 assert(std::equal(m.vertices.begin(),m.vertices.end(),a.vertices.begin()));
 for(auto& f:rig.fixtures){assert(a.faces[f.base].index==m.faces[f.base].index);bool moved=false;for(size_t k=f.head;k<f.head+6;++k)for(unsigned j=0;j<a.faces[k].count;++j)moved|=a.vertices[a.faces[k].index[j]]!=c.vertices[c.faces[k].index[j]];assert(moved);}
 assert(a.previewLightShade.back()<-1.5f);assert(a.previewLightShade.front()>1.5f);
 auto scene=makeGpuP3OScene(a,{},ObjView::Solid);
 assert(std::any_of(scene.vertices.begin(),scene.vertices.end(),[](auto v){return v.shade<-1.5f;}));
 assert(std::any_of(scene.vertices.begin(),scene.vertices.end(),[](auto v){return v.shade>1.5f;}));
 auto image=renderObjP3O(a,{},ObjView::Solid,{},TextureFilter::Nearest,false,0,{},nullptr,512,512);
 assert(image.pixels.size()==512*512);opt.beams=false;assert(animateArenaLights(m,rig,opt,0).faces.size()==m.faces.size());opt.enabled=false;auto off=animateArenaLights(m,rig,opt,0);assert(off.vertices==m.vertices&&off.previewLightShade.empty());
 std::ifstream wrong(argv[2]);bool rejected=false;try{readArenaLightRig(wrong,m,lightHash(b)^1);}catch(...){rejected=true;}assert(rejected);
 editorTests(m,rig,lightHash(b));
 if(argc==4){
  std::ifstream pt(argv[3],std::ios::binary);wcw::Bytes bytes((std::istreambuf_iterator<char>(pt)),{});wcw::TraversalBudget budget;
  auto tree=wcw::resource_tree("arena.ptl",bytes,budget);std::vector<wcw::Image> textures;for(auto& n:tree.children)textures.push_back(wcw::decode_tim(n.original));
  require(!textures.empty(),"PTL has no textures");
  ArenaLightSettings env;env.blackout=true;env.bloom=10000;env.exposure=10000;
  auto dark=animateArenaLights(m,rig,env,0);auto shot=renderObjP3O(dark,{},ObjView::Textured,textures,TextureFilter::Nearest,false,0,{},nullptr,512,512);
  require(black(shot),"Real PTL blackout contains nonblack pixels");
  env.blackout=false;env.defaultScene=false;env.emissive=false;env.exposure=100;env.bloom=0;env.enabled=false;
  auto off=animateArenaLights(m,rig,env,0);shot=renderObjP3O(off,{},ObjView::Textured,textures,TextureFilter::Nearest,false,0,{},nullptr,512,512);
  require(black(shot),"Real PTL fixture-only zero-light image contains nonblack pixels");
  env.enabled=true;env.beams=false;auto lit=animateArenaLights(m,rig,env,0);shot=renderObjP3O(lit,{},ObjView::Textured,textures,TextureFilter::Nearest,false,0,{},nullptr,512,512);
  require(!black(shot),"Fixture-only illumination did not light actual textured surfaces");
  std::cout<<"PASS: actual V16 PTL-textured blackout and all-off exactly black; fixture-only lights illuminate surfaces.\n";
 }
 auto then=std::chrono::steady_clock::now();opt.enabled=true;opt.beams=true;size_t verts=0;
 for(int i=0;i<60;++i){auto model=animateArenaLights(m,rig,opt,i/30.);verts+=makeGpuP3OScene(model,{},ObjView::Solid).vertices.size();}
 auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-then).count()/60;
 std::cout<<"PASS: "<<rig.fixtures.size()<<" fixtures; stationary bases, animated heads, UV/source preserved, camera fit, beam and tint GPU vertices, CPU render, disable/reject; CPU prep "<<ms<<" ms/frame ("<<verts/60<<" emitted vertices/frame). No GPU frame rate measured.\n";
}
