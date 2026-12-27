#include "p3o_gpu_scene.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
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
  std::cout<<"PASS: synthetic light rig, animation, GPU scene and disabled baseline\n";return 0;
 }
 if(argc!=3)return 2;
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
 auto then=std::chrono::steady_clock::now();opt.enabled=true;opt.beams=true;size_t verts=0;
 for(int i=0;i<60;++i){auto model=animateArenaLights(m,rig,opt,i/30.);verts+=makeGpuP3OScene(model,{},ObjView::Solid).vertices.size();}
 auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-then).count()/60;
 std::cout<<"PASS: "<<rig.fixtures.size()<<" fixtures; stationary bases, animated heads, UV/source preserved, camera fit, beam and tint GPU vertices, CPU render, disable/reject; CPU prep "<<ms<<" ms/frame ("<<verts/60<<" emitted vertices/frame). No GPU frame rate measured.\n";
}
