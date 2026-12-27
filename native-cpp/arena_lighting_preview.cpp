#include "p3o_render.hpp"
#include "resource_tree.hpp"
#include "png_core.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
 using namespace mayhem;
 if(argc!=5){std::cerr<<"model.p3o model.ptl model.lights output.png\n";return 2;}
 auto read=[](const char* n){std::ifstream f(n,std::ios::binary);return wcw::Bytes(std::istreambuf_iterator<char>(f),{});};
 auto b=read(argv[1]);auto m=decodeObjP3O(b);std::ifstream side(argv[3]);auto rig=readArenaLightRig(side,m,lightHash(b));auto bytes=read(argv[2]);wcw::TraversalBudget budget;auto pt=wcw::resource_tree("textures.ptl",bytes,budget);std::vector<wcw::Image> textures;for(auto& n:pt.children)textures.push_back(wcw::decode_tim(n.original));
 ArenaLightSettings s;s.intensity=100;s.haze=80;
 auto a=animateArenaLights(m,rig,s,1.5);P3OCamera cam;cam.yaw=25;cam.pitch=18;cam.zoom=1.25;
 auto img=renderObjP3O(a,cam,ObjView::Textured,textures,TextureFilter::Nearest,false,0,{},nullptr,1400,1000);
 auto png=wcw::encode_png(img);std::ofstream f(argv[4],std::ios::binary);f.write(reinterpret_cast<char*>(png.data()),png.size());
}
